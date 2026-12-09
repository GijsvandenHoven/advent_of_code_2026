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
};

struct MarkedNode : Node {
    int visit_value = 0;

    explicit MarkedNode(const Node& n) : Node(n) {}
    [[nodiscard]] auto neighbors_that_are_new() const {
        return neighbors<MarkedNode>() | std::views::filter([](MarkedNode* m){ return m->visit_value == 0; });
    }
};

struct CoordinateNode : Node {
    int x = 0;
    int y = 0;

    explicit CoordinateNode(const Node& n) : Node(n) {}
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
    
    void get_corners(std::array<const Node*, 4>& corners) const {
        auto try_add = [&corners, i = 0](const Node* n) mutable {
            if (i >= 4) throw std::logic_error("More than 4 corners.");
            corners[i] = n;
            ++i;
        };
        std::ranges::for_each(graph, [&](auto& kvp) {
            if (kvp.second.cons == 2) {
                try_add(&kvp.second);
            }
        });
    }

    void produce_spiral(const Node& start, std::vector<const Node*>& sequence) const {
        auto copy_g = Node::clone_graph_as_augment<MarkedNode>(graph);
        auto* current = &copy_g.find(start.id)->second;

        sequence.emplace_back(&start);
        int visit_counter = 1;

        auto score = [](const MarkedNode* n) {
            int score = 0;
            for (auto* nn : n->neighbors<MarkedNode>()) {
                score += nn->visit_value;
            }
            return score;
        };

        while (! std::ranges::empty(current->neighbors_that_are_new())) {
            current->visit_value = visit_counter++;
            int best_score = 4 * visit_counter;
            int best_dist = 4;
            auto* candidate = current;
            for (MarkedNode* n : current->neighbors_that_are_new()) {
                auto dist = std::ranges::distance(n->neighbors_that_are_new());
                if (dist < best_dist) {
                    candidate = n;
                    best_dist = static_cast<int>(dist);
                    best_score = score(n);
                } else if (dist == best_dist) { // tiebreaker, favor 'older' nodes with a lower score. This makes a spiral instead of snake-like pattern.
                    int this_score = score(n);
                    if (this_score < best_score) {
                        candidate = n;
                        best_score = this_score;
                    }
                }
            }

            current = candidate;
            
            sequence.emplace_back(& graph.find(current->id)->second);
        }
    }

    void v1() const override {
        // 1. get the corners by picking those with only 2 connections
        // 2. Use a BFS-like visit-once system with tiebreak tricks to produce an inward spiral from a corner
        // 3. The end of the spiral must be the center.
        std::array<const Node*, 4> corners {};
        get_corners(corners);

        std::vector<const Node*> spiral;
        produce_spiral(*corners[0], spiral);
        
        reportSolution(spiral.back()->id);
    }

    void v2() const override {
        // try: start with relative coordinates. A random corner is 0,0.
        // Fill in everything as such. Apply a constant offset to match one of the points. Do the other two points match Y/N ?
        // If it does not match: Flipping horizontally and/or vertically can be tried. By having 3 points given, only one orientation shall match.
        // How to apply a flip (V or H) to the coords:
        // Project the relative coords in the negative direction of the flipped axis/axes. Apply the constant offset to one point. Do the other two match Y/N ?

        // How to fill in coords themselves: inward spiral pattern I think will work. Pick a corner. It's 0,0. mark it.
        // Select a node. Of all the connections for this, that are 'in', only choose this selection if that number is < 2. If the num is 1, it's a corner.
        // [Added later] you MUST use tiebreak mechanisms for this number, otherwise a snake-like pattern would also be accepted by the algorithm. Use the recency of the pick's neighbours: older neighbors is better.
        // When a corner is hit: rotate the vector in this order: [1,0; 0,1; -1,0; 0,-1].
        // Once a full rotation is done, because of the in/out marking on nodes,
        // the starting point is not considered 'in' anymore, and the edge node only has 1 'in' connection after all, making a corner and beginning a spiral pattern.
        // Once a node is hit with '0', we must have hit the center.
        std::array<const Node*, 4> corners {};
        get_corners(corners);

        std::vector<const Node*> spiral;
        produce_spiral(*corners[0], spiral);

        Graph<CoordinateNode> relative_coordinate_system = Node::clone_graph_as_augment<CoordinateNode>(graph);
        
        const int edge_len = static_cast<int>(std::sqrt(spiral.size()));
        int spiral_edge_len = edge_len;
        std::array<std::pair<int,int>, 4> vectors = {{ {1,0}, {0, 1}, {-1,0}, {0,-1} }};
        int vec_index = 0;
        auto next_vec = [&]() { vec_index = (vec_index + 1) % static_cast<int>(vectors.size()); };

        int index = 1;
        auto apply_vec = [&]() {
            // apply the vector to the previous, that's the new one.
            auto& prev = relative_coordinate_system.find(spiral[index-1]->id)->second;
            auto& curr = relative_coordinate_system.find(spiral[index]->id)->second;
            curr.x = prev.x + vectors.at(vec_index).first;
            curr.y = prev.y + vectors.at(vec_index).second;
            ++index;
        };

        // first and longest edge.
        auto first = relative_coordinate_system.find(spiral[0]->id)->second;
        first.x = 0;
        first.y = 0; // could be skipped, initializes to 0,0. but risky.
        for (int step = 0; step < spiral_edge_len - 1; ++step) {
            apply_vec();
        }
        next_vec();
        spiral_edge_len -= 1;
        
        while (spiral_edge_len > 0) {
            for (int step = 0; step < spiral_edge_len; ++step) {
                apply_vec();
            }
            next_vec();
            for (int step = 0; step < spiral_edge_len; ++step) {
                apply_vec();
            }
            next_vec();
            spiral_edge_len -= 1;
        }

        // Below code used in conjunction with despair.txt to find the answer. Meat computer.
        
        // auto h_flipped = Node::clone_graph_as_augment<CoordinateNode>(graph);
        // for (auto& kvp : h_flipped) {
        //     auto& ref = relative_coordinate_system.find(kvp.first)->second;
        //     kvp.second.x = std::abs(ref.x - (edge_len-1));
        //     kvp.second.y = ref.y;
        // }
        //
        // auto v_flipped = Node::clone_graph_as_augment<CoordinateNode>(graph);
        // for (auto& kvp : v_flipped) {
        //     auto& ref = relative_coordinate_system.find(kvp.first)->second;
        //     kvp.second.x = ref.x;
        //     kvp.second.y = std::abs(ref.y - (edge_len-1));;
        // }
        //
        auto cw_rot = Node::clone_graph_as_augment<CoordinateNode>(graph);
        for (auto& kvp : cw_rot) {
            auto& ref = relative_coordinate_system.find(kvp.first)->second;
            kvp.second.x = ref.y;
            kvp.second.y = std::abs(ref.x - (edge_len-1));;
        }
        
        // for (auto& n : spiral) {
        //     auto& entry = cw_rot.find(n->id)->second;
        //     std::cout << entry.id << ": " << entry.x << ", " << entry.y << "\n";
        // }

        auto& this_year = cw_rot.find(2026)->second;
        reportSolution(std::to_string(this_year.x + 20) + "," + std::to_string(this_year.y + 26));
    }

    void parseBenchReset() override {
        graph.clear();
    }

    private:
    Graph<Node> graph;
};

} // namespace

#undef DAY