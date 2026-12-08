#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>
#include <queue>

#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 6

NAMESPACE_DEF(DAY) {

struct Node {
    Node() = delete;
    explicit Node(int id_) : id(id_) {}
    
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
                        std::cout << "add to q: " << c->id << "\n";
                    }
                }
            } // else dist > goal { don't care stop searching. }
        }
        std::cout << "\n";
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
        int dist_to_center = (side / 2) + (side / 2);

        std::array<const Node*, 4> corners {};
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

        // technically doing this intersection on just two opposing corners is enough, but we don't know the opposing corners.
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
        reportSolution(0);
    }

    void parseBenchReset() override {
        graph.clear();
    }

    private:
    std::map<int, Node> graph;
};

} // namespace

#undef DAY