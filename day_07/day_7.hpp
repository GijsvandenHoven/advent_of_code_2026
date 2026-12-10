#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>
#include <utility>

#include "day_7.hpp"
#include "day_7.hpp"
#include "day_7.hpp"
#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 7

NAMESPACE_DEF(DAY) {

struct XYVect { int x; int y; };
struct Graph;
struct Edge;
struct Betweener;
    
struct Node {
    const std::string id;
    std::vector<Edge> connections;
    std::vector<Betweener> between_connections; // I just don't feel like making it object-oriented on 'edge' :)
};

struct Edge {
    const Node* to;
    const XYVect cost;
};

struct Betweener {
    const Node* left;
    const Node* right;
    const Node* center;
};

struct Graph : std::map<std::string, Node*> {
    ~Graph() {
        for (auto p : *this | std::views::values) {
            delete p;
        }
    }

    Node* try_add(const std::string& id) {
        if (! this->contains(id)) {
            auto* node = new Node(id);
            this->emplace(id, node);
        }

        return this->at(id);
    }

    /**
     * From k1 to k2, write an edge with cost 'distance'. From k2 to k1, write an edge with cost '-distance'.
     */
    static void bi_connect(Node* k1, Node* k2, XYVect distance) {
        k1->connections.emplace_back(k2, distance);
        k2->connections.emplace_back(k1, XYVect{ -distance.x, -distance.y });
    }

    void add_abs_dir_to_graph(const std::string& key, XYVect numbers) {
        auto node = try_add(key);
        bi_connect(this->at("ANCHOR"), node, numbers);
    }
    
    void add_rel_dir_to_graph(const std::string& key, XYVect numbers, const std::string& to) {
        auto left = try_add(key);
        auto right = try_add(to);
        bi_connect(right, left, numbers); // Intentionally swapped. From 'right' to 'left' is done by adding the numbers: left is {numbers} from right.
    }

    void add_between_dir_to_graph(const std::string& key, const std::string& t1, const std::string& t2) {
        auto left = try_add(t1);
        auto right = try_add(t2);
        auto center = try_add(key);

        // everybody gets a copy!
        Betweener b{ left, right, center };
        left->between_connections.emplace_back(b);
        right->between_connections.emplace_back(b);
        center->between_connections.emplace_back(b);
    }
    
};

static int indent = 0; // :)

struct IDTR {};
inline std::ostream& operator<<(std::ostream& os, const IDTR& _)
{
    for (int i = 0; i < indent; ++i) { os << "\t"; }
    return os;
}

inline std::ostream& operator<<(std::ostream& os, const Edge& e) {
    os << "Edge { " << e.to->id << " : " << e.cost.x << ", " << e.cost.y << " }";
    return os;
}

inline std::ostream& operator<<(std::ostream& os, const Betweener& e) {
    os << "Between { " << e.left->id << " -- " << e.center->id << " -- " << e.right->id << " }"; 
    return os;
}
    
inline std::ostream& operator<<(std::ostream& os, const Node& n) {
    os << "Node {\n";
    ++indent;
    os << IDTR{} << "id: " << n.id << "\n";
    os << IDTR{} << "cons:\n";
    ++indent;
    for (auto& e : n.connections) { os << IDTR{} << e << "\n"; }
    for (auto& e : n.between_connections) { os << IDTR{} << e << "\n"; }
    --indent;
    --indent;
    os << IDTR{} << "}";
    return os;
}
    
inline std::ostream& operator<<(std::ostream& os, const Graph& g) {
    os << "Graph {\n";
    ++indent;
    std::ranges::for_each(g, [&os](auto& kvp) {
        os << IDTR{} << kvp.first << ": " << *kvp.second << "\n";
    });
    --indent;
    os << IDTR{} << "}";
    return os;
}
    
CLASS_DEF(DAY) {
    public:
    DEFAULT_CTOR_DEF(DAY)
    
    void parse(std::ifstream &input) override {
        auto anchor = new Node("ANCHOR");
        graph.emplace("ANCHOR", anchor);
        
        std::string line;
        while (std::getline(input, line)) {
            std::istringstream ss(line);
            std::vector<std::string> tokens;
            std::string token;
            while (std::getline(ss, token, ' ')) {
                tokens.emplace_back(token);
            }

            auto toXY = [](std::string& s) {
                std::istringstream ss(s);
                int x; int y;
                ss >> x; ss.get(); ss >> y;
                return XYVect {x,y};
            };
            const auto& key = tokens[0];
            const auto& delim = tokens[2]; // [1] is always 'is'.
            std::string numbers;
            std::string t1;
            std::string t2;
            if (delim == "between") {
                t1 = tokens[3];
                t2 = tokens[5];
                graph.add_between_dir_to_graph(key, t1, t2);
            } else if (delim == "at") {
                numbers = tokens[3];
                graph.add_abs_dir_to_graph(key, toXY(numbers));
            } else {
                numbers = tokens[2];
                t1 = tokens[4];
                graph.add_rel_dir_to_graph(key, toXY(numbers), t1);
            }
        }
    }

    /**
     * A betweener can be solved if two out of three entries are known. If all three are known, obviously we have to do nothing.
     * Returns the node that was 'solved', or nullptr otherwise.
     */
    static const Node* try_solve_betweener(const Betweener& b, std::map<const Node*, XYVect>& known) {
        uint8_t leftOK = known.contains(b.left) << 2;
        uint8_t centerOK = known.contains(b.center) << 1;
        uint8_t rightOK = known.contains(b.right) << 0;

        switch (leftOK | centerOK | rightOK) {
            case 0b111: return nullptr;
            case 0b011: {
                std::cout << "left unknown case\n";
                XYVect delta_right_to_center = { known.at(b.center).x - known.at(b.right).x, known.at(b.center).y - known.at(b.right).y };
                known[b.left] = XYVect { known.at(b.center).x + delta_right_to_center.x, known.at(b.center).y + delta_right_to_center.y };
                return b.left;
            }
            case 0b101: {
                std::cout << "center unknown case\n";
                XYVect sum = { known.at(b.left).x + known.at(b.right).x, known.at(b.left).y + known.at(b.right).y };
                if (sum.x % 2 == 1 || sum.y % 2 == 1) throw std::logic_error("lossy integer division.");
                known[b.center] = XYVect { sum.x / 2, sum.y / 2 };
                return b.center;
            }
            case 0b110: {
                std::cout << "right unknown case\n";
                XYVect delta_left_to_center = { known.at(b.center).x - known.at(b.left).x, known.at(b.center).y - known.at(b.left).y };
                known[b.right] = XYVect { known.at(b.center).x + delta_left_to_center.x, known.at(b.center).y + delta_left_to_center.y };
                return b.right;
            } 
            default: return nullptr;
        }
    }

    void BFS(std::map<const Node*, XYVect>& coords) const {
        std::queue<const Node*> frontier;
        
        frontier.emplace(graph.at("ANCHOR"));
        coords.emplace(graph.at("ANCHOR"), XYVect{0,0});
        while (! frontier.empty()) {
            std::set<const Node*> wave_2_candidates;
            // wave 1: fill in with BFS as many relative coords as possible.
            while (! frontier.empty()) {
                const Node* current = frontier.front();
                wave_2_candidates.emplace(current); // !!! don't forget! That was a scary bug!! Otherwise, only solved things are considered for wave 2. So betweeners added to the frontier are then just... not considered!
                XYVect current_coords = coords.at(current);
                frontier.pop();

                for (auto& e : current->connections) {
                    if (! coords.contains(e.to)) {
                        XYVect result = { current_coords.x + e.cost.x, current_coords.y + e.cost.y };
                        coords[e.to] = result;
                        frontier.emplace(e.to);
                        // std::cout << "solved relative: " << e.to->id << "\n";
                        wave_2_candidates.emplace(e.to);
                    }
                }
            }

            // wave 2: Find unsolved betweener connections that might be solvable now.
            for (auto* n : wave_2_candidates) {
                for (auto& betweener : n->between_connections) {
                    if (auto* solution = try_solve_betweener(betweener, coords)) {
                        // std::cout << "solved betweener: " << solution->id << "\n";
                        frontier.emplace(solution);
                    }
                }
            }
        }
    }

    void v1() const override {
        std::map<const Node*, XYVect> coords;
        BFS(coords);

        XYVect answer = coords.at(graph.at("SHOVEL"));
        std::string ans = std::to_string(answer.x) + "," + std::to_string(answer.y);

        std::cout << coords.size() << "\n";
        reportSolution(ans);
    }

    void v2() const override {
        std::map<const Node*, XYVect> coords;
        BFS(coords);

        // Is the remainder _really_ unsolvable?
        for (auto [n, xy] : coords) {
            std::cout << n->id << "\n";
        }
        
        reportSolution(0);
    }

    void parseBenchReset() override {
        graph.clear();
    }

    private:
    Graph graph;
};

} // namespace

#undef DAY