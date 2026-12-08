#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>
#include <queue>
#include <ranges>

#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 6

NAMESPACE_DEF(DAY) {

template <typename T> using Graph = std::map<int, T>;
    
struct Node {
    virtual ~Node() = default;
    Node() = delete;
    explicit Node(int id_) : id(id_){}
    Node(const Node& other) = default;
    
    std::array<Node*, 4> others { nullptr, nullptr, nullptr, nullptr };
    int cons = 0;
    int id = 0;

    void bi_add(Node* other) { // assumes bidirectional connections are only mentioned once. otherwise... big trouble :) no checking for 'already present' implemented.
        if (cons >= 4) throw std::logic_error("Node " + std::to_string(id) + " is full.");
        if (other->cons >= 4) throw std::logic_error("Node " + std::to_string(other->id) + " is full");

        others[cons] = other;
        cons++;

        other->others[other->cons] = this;
        other->cons++;
    }

    template <typename T> static Graph<T> clone_graph_as_augment(const Graph<Node>& input) {
        Graph<T> output;
        std::ranges::for_each(input, [&](auto& kvp) {
            output.emplace(kvp.first, T(kvp.second));
        });
        std::ranges::for_each(output, [&](auto& kvp) {
            for (int i = 0; i < kvp.second.cons; ++i) {
                auto* pointer_to_old_connection = kvp.second.others[i];
                kvp.second.others[i] = &output.find(pointer_to_old_connection->id)->second;
            }
        });

        return output;
    }

    template <typename T = Node> [[nodiscard]] auto neighbors() const {
        return std::views::counted(others.begin(), cons) | std::views::transform([](Node* n) {
            T* p = dynamic_cast<T*>(n);
            if (!p) throw std::logic_error("Nonsense cast.");
            return p;
        });
    }

    void print_cons() const {
        std::cout << "cons { ";
        for (const auto* n : neighbors()) {
            std::cout << n->id << ", ";
        }
        std::cout << "}\n";
    }
};

struct MarkedNode : Node {
    bool in = true;

    explicit MarkedNode(const Node& n) : Node(n) {}
    [[nodiscard]] auto neighbors_that_are_in() const {
        return neighbors<MarkedNode>() | std::views::filter([](MarkedNode* m){ return m->in; });
    }
};
    
CLASS_DEF(DAY) {
    public:
    DEFAULT_CTOR_DEF(DAY)

    Node* insert_or_get_node(int id) {
        auto iter = graph.find(id);

        if (iter == graph.end()) {
            return & graph.emplace(id, Node(id)).first->second;
        } else {
            return & iter->second;
        }
    }
    
    void add_line_to_graph(const std::string& line) {
        std::istringstream reader(line);
        int left;
        reader >> left;
        reader.clear();
        reader.get(); // pesky hyphen.
        
        Node* nl = insert_or_get_node(left);
        while (! reader.eof()) {
            int digit;
            reader >> digit;
            reader.clear();
            reader.get(); // pesky comma.
            
            nl->bi_add(insert_or_get_node(digit));
        }
    }
    
    void parse(std::ifstream &input) override {
        std::string line;
        while (std::getline(input, line)) {
            add_line_to_graph(line);
        }
    }

    static void BFS(const Node* start, int dist_goal, std::set<const Node*>& results) {
        std::queue<std::pair<int, const Node*>> q; // kinda lazy to use the 8 byte pointer instead of the 4 byte ID.
        std::set<const Node*> seen;
        q.emplace(0, start);
        seen.emplace(start);
        std::cout << "given BFS on " << start->id << ", the following is on the dist edge:\n";
        while (! q.empty()) {
            auto [dist, current] = q.front();
            q.pop();
            
            if (dist == dist_goal) {
                std::cout << current->id << ", ";
                results.emplace(current);
            } else if (dist < dist_goal) {
                for (auto& c : current->others) { // also lazy: range-based for and dealing with null instead of an iterator impl. hiding this risky detail.
                    if (c && ! seen.contains(c)) {
                        q.emplace(dist + 1, c);
                        seen.emplace(c);
                        // std::cout << "add to q: " << c->id << "\n";
                    }
                }
            } // else dist > goal { don't care stop searching. }
        }
        std::cout << "\n";
    }

    void get_corners(std::array<const Node*, 4>& corners) const {
        auto try_add = [&corners, i = 0](const Node* n) mutable {
            if (i >= 4) throw std::logic_error("More than 4 corners.");
            corners[i] = n;
            ++i;
            std::cout << "corner is " << n->id << "\n";
        };
        std::ranges::for_each(graph, [&](auto& kvp) {
            if (kvp.second.cons == 2) {
                try_add(&kvp.second);
            }
        });
    }

    void produce_spiral(const Node& start, std::vector<const Node*>& sequence) const {
        graph.find(8)->second.print_cons();
        
        auto copy_g = Node::clone_graph_as_augment<MarkedNode>(graph);
        auto* current = &copy_g.find(start.id)->second;

        sequence.emplace_back(&start);
        std::cout << "start at " << start.id << "\n";

        std::array<int, 3> visit_memory { -1, -1, -1 };
        auto contains = [&visit_memory](int i) { return std::ranges::any_of(visit_memory, [i](auto&v) { return v == i; }); };
        auto add = [&visit_memory, i = 0ULL](int v) mutable { visit_memory[i] = v; i = (i+1)%visit_memory.size(); };

        while (! std::ranges::empty(current->neighbors_that_are_in())) {
            current->in = false;
            int best_score = 10;
            for (MarkedNode* n : current->neighbors_that_are_in()) {
                auto dist = std::ranges::distance(n->neighbors_that_are_in());
                if (dist < best_score) {
                    current = n;
                    std::cout << "\tnew best at " << dist << " by " << current->id << "\n";
                    best_score = static_cast<int>(dist);
                } else if (dist == best_score) {
                    std::cout << "\tTIE ALERT between " << current->id << " and " << n->id << "\n";
                    // use recent memory of visited ids to break the tie. Otherwise, doing a snake-like pattern instead of a spiral is possible.
                    int pick_badness = 0;
                    for (auto* nn : current->neighbors()) { // todo: use counter instead of bool to simplify. no visit mem needed.
                        if (contains(nn->id)) {
                            pick_badness += 1;
                        }
                    }
                    int other_badness = 0;
                    for (auto* nn : n->neighbors()) {
                        if (contains(nn->id)) {
                            other_badness += 1;
                        }
                    }
                    if (other_badness < pick_badness) {
                        current = n;
                    }
                }
            }

            std::cout << "next in seq: " << current->id << "\n";
            add(current->id);
            sequence.emplace_back(& graph.find(current->id)->second);
        }
    }

    void v1() const override {
        // 0. know square grid size from the largest number.
        // 1. find corners
        // 2. BFS the node that is (x) away from all corners.
        double r = std::sqrt(graph.size());
        int side = static_cast<int>(r);
        if (r != side) {
            throw std::logic_error("Not square.");
        }

        std::array<const Node*, 4> corners {};
        get_corners(corners);

        std::vector<const Node*> spiral;
        produce_spiral(*corners[0], spiral);

        for (auto& v : spiral) {
            std::cout << v->id << ", ";
        }
        std::cout << "\n and btw last item is\n" << spiral.back()->id << "\n";

        // technically doing this intersection on just two opposing corners is enough, but we don't know the opposing corners.
        const int dist_to_center = (side / 2) + (side / 2);
        std::array<std::set<const Node*>, 4> candidates;
        for (int i = 0; i < corners.size(); ++i) {
            std::set<const Node*> hits;
            BFS(corners[i], dist_to_center, hits);

            candidates[i] = std::move(hits);
        }

        std::set<const Node*> answer = candidates[0];
        for (int i = 1; i < candidates.size(); ++i) {
            candidates[i].merge(answer); // answer will be the set intersection of the two. The intersection of all candidates is the center.
        }

        if (answer.size() != 1) {
            throw std::logic_error("More than one center found.");
        }
        
        reportSolution((*answer.begin())->id);
    }

    void v2() const override {
        // try: start with relative coordinates. A random corner is 0,0.
        // Fill in everything as such. Apply a constant offset to match one of the points. Do the other two points match Y/N ?
        // If it does not match: Flipping horizontally and/or vertically can be tried. By having 3 points given, only one orientation shall match.
        // How to apply a flip (V or H) to the coords:
        // Project the relative coords in the negative direction of the flipped axis/axes. Apply the constant offset to one point. Do the other two match Y/N ?

        // How to fill in coords themselves: inward spiral pattern I think will work. Pick a corner. It's 0,0. mark it 'out'.
        // Select a node. Of all the connections for this, that are 'in', only choose this selection if that number is < 2. If the num is 1, it's a corner.
        // When a corner is hit: rotate the vector in this order: [1,0; 0,1; -1,0; 0,-1].
        // Once a full rotation is done, because of the in/out marking on nodes,
        // the starting point is not considered 'in' anymore, and the edge node only has 1 'in' connection after all, making a corner and beginning a spiral pattern.
        // Once a node is hit with '0', we must have hit the center.
        reportSolution(0);
    }

    void parseBenchReset() override {
        graph.clear();
    }

    private:
    Graph<Node> graph;
};

} // namespace

#undef DAY