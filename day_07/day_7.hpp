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

    static uint8_t betweener_bitmask(const Betweener& b, std::map<const Node*, XYVect>& known) {
        uint8_t leftOK = known.contains(b.left) << 2;
        uint8_t centerOK = known.contains(b.center) << 1;
        uint8_t rightOK = known.contains(b.right) << 0;

        return leftOK | centerOK | rightOK;
    }

    /**
     * A betweener can be solved if two out of three entries are known. If all three are known, obviously we have to do nothing.
     * Returns the node that was 'solved', or nullptr otherwise.
     */
    static const Node* try_solve_betweener(const Betweener& b, std::map<const Node*, XYVect>& known) {
        uint8_t bitmask = betweener_bitmask(b, known);

        switch (bitmask) {
            case 0b111: return nullptr;
            case 0b011: {
                XYVect delta_right_to_center = { known.at(b.center).x - known.at(b.right).x, known.at(b.center).y - known.at(b.right).y };
                known[b.left] = XYVect { known.at(b.center).x + delta_right_to_center.x, known.at(b.center).y + delta_right_to_center.y };
                return b.left;
            }
            case 0b101: {
                XYVect sum = { known.at(b.left).x + known.at(b.right).x, known.at(b.left).y + known.at(b.right).y };
                if (sum.x % 2 == 1 || sum.y % 2 == 1) throw std::logic_error("lossy integer division.");
                known[b.center] = XYVect { sum.x / 2, sum.y / 2 };
                return b.center;
            }
            case 0b110: {
                XYVect delta_left_to_center = { known.at(b.center).x - known.at(b.left).x, known.at(b.center).y - known.at(b.left).y };
                known[b.right] = XYVect { known.at(b.center).x + delta_left_to_center.x, known.at(b.center).y + delta_left_to_center.y };
                return b.right;
            }
            default: return nullptr;
        }
    }

    static void try_find_substitutions_with_betweener(const Betweener& b, std::map<const Node*, XYVect>& known, std::vector<const Node*>& subbed) {
        uint8_t bitmask = betweener_bitmask(b, known);

        switch (bitmask) {
            case 0b010:
                try_find_substitutions_center_known(b, known, subbed);
                break;
            case 0b001: case 0b100:
                try_find_substitutions_edge_known(b, known, subbed, bitmask);
                break;
            default:
                break;
        }
    }

    static void try_find_substitutions_center_known(const Betweener& b, std::map<const Node*, XYVect>& known, std::vector<const Node*>& subbed) {
        // WTF is this, Eric?
        // Given: 010 type structure on a betweener b
        // And  : left and right each have an arbitrary length chains
        // When : There exists some cycle such that left and right lead back to a betweener b' != b, 
        // Then : Substitution on the found betweener with the average of the left and rights relative coordinates.
        std::vector<std::tuple<XYVect, const Node*, const Betweener*>> chains_on_the_left;
        std::vector<std::tuple<XYVect, const Node*, const Betweener*>>chains_on_the_right;
        XYVect relative_value = {0,0};

        std::set<const Node*> seen;
        walk_until_betweeners(b.left, chains_on_the_left, seen, relative_value);
        seen.clear();
        walk_until_betweeners(b.right, chains_on_the_right, seen, relative_value);

        for (auto& b1 : chains_on_the_left) {

            // todo: is there more we can do here?
            if (known.contains(std::get<2>(b1)->center)) continue; // Prevents re-treading known spots. Also causes 'b.center' to be excluded, which is what we want.

            for (auto& b2 : chains_on_the_right) {
                if (std::get<2>(b1)->center == std::get<2>(b2)->center) {
                    auto& b1xy = std::get<0>(b1);
                    auto& b2xy = std::get<0>(b2);
                    // std::cout << b1.second->id << " can be substituted!!\n";
                    XYVect base = { known.at(b.center) };
                    XYVect sum { b1xy.x + b2xy.x, b1xy.y + b2xy.y };
                    if (sum.x % 2 == 1 || sum.y % 2 == 1) throw std::logic_error("lossy integer division.");
                    XYVect new_coords { base.x + sum.x / 2, base.y + sum.y / 2 };
                    known[std::get<2>(b1)->center] = new_coords;
                    subbed.emplace_back(std::get<2>(b1)->center);
                }
            }
        }
    }

    static void try_find_substitutions_edge_known(const Betweener& b, std::map<const Node*, XYVect>& known, std::vector<const Node*>& subbed, uint8_t bitmask) {
        // WTF is this, Eric?
        // Given: 001 or 100 type structure on a betweener B
        // And  : '0' side has some relative path p* leading to some betweener B'
        // And  : B.center has some relative path p*' leading to some betweener B''
        // When : B'.center == B''.center and B' is not known
        // Then : end of B' not in p* = known_side - sum(p*) + 2 * sum(p*')

        const Node* known_side;
        const Node* unknown_side;
        switch (bitmask) {
            case 0b100:
                known_side = b.left;
                unknown_side = b.right;
                break;
            case 0b001:
                known_side = b.right;
                unknown_side = b.left;
                break;
            default: throw std::logic_error("Unexpected bitmask.");
        }

        std::vector<std::tuple<XYVect, const Node*, const Betweener*>> chains_on_the_edge;
        std::vector<std::tuple<XYVect, const Node*, const Betweener*>> chains_on_the_center;
        XYVect relative_value = {0,0};

        std::set<const Node*> seen_edge;
        walk_until_betweeners(unknown_side, chains_on_the_edge, seen_edge, relative_value);
        std::set<const Node*> seen_center;
        walk_until_betweeners(b.center, chains_on_the_center, seen_center, relative_value);

        for (auto& b1 : chains_on_the_edge) {
            for (auto& b2 : chains_on_the_center) {
                if (std::get<2>(b1)->center == std::get<2>(b2)->center && std::get<2>(b2)->center == std::get<1>(b2)) {
                    XYVect base = known.at(known_side);
                    const Node* target;
                    if (std::get<1>(b1) == std::get<2>(b1)->left) {
                        target = std::get<2>(b1)->right;
                    } else if (std::get<1>(b1) == std::get<2>(b1)->right) {
                        target = std::get<2>(b1)->left;
                    } else {
                        throw std::logic_error("Should be OK to do nothing here but I want an error in case it happens to know about it.");
                    }

                    if (! known.contains(target)) {
                        std::cout << "SOLVED EXTRA: " << target->id << "\n";
                        XYVect delta_p = std::get<0>(b1);
                        XYVect delta_p_prime = std::get<0>(b2);

                        XYVect out = { base.x - delta_p.x + 2*delta_p_prime.x, base.y - delta_p.y + 2*delta_p_prime.y };
                        known[target] = out;
                        subbed.emplace_back(target);
                    }
                }
            }
        }
    }
    
    static void walk_until_betweeners(const Node* point, std::vector<std::tuple<XYVect, const Node*, const Betweener*>>& out, std::set<const Node*>& seen, XYVect coords) {
        if (seen.contains(point)) return;
        
        seen.emplace(point);
        for (auto& b : point->between_connections) {
            // std::cout << "add betweener " << b.center->id << " w/ rel coords " << coords.x << ", " << coords.y << "\n";
            out.emplace_back(coords, point, &b); // can also emplace the origin point, this needs to be checked against by the client.
        }

        for (auto& e : point->connections) {
            walk_until_betweeners(e.to, out, seen, XYVect{coords.x + e.cost.x, coords.y + e.cost.y});
        }
    }
    
    void BFS(std::map<const Node*, XYVect>& coords, bool simple_mode = true) const {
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

            if (simple_mode) continue;

            // Wave 3: evil ass substitutions
            for (auto* n : wave_2_candidates) {
                for (auto& betweener : n->between_connections) {
                    std::vector<const Node*> substitutions;
                    try_find_substitutions_with_betweener(betweener, coords, substitutions);
                    for (auto* p : substitutions) {
                        frontier.emplace(p);
                        std::cout << "performed sub " << p->id << " and placed " << coords.at(p).x << ", " << coords.at(p).y << "\n";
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

        reportSolution(ans);
    }

    void v2() const override {
        std::map<const Node*, XYVect> coords;
        BFS(coords, false);

        // Is the remainder _really_ unsolvable?
        for (auto [n, xy] : coords) {
            std::cout << n->id << "\n";
            for (auto& e : n->connections) {
                if (! coords.contains(e.to)) {
                    std::cout << "UNSOLVED: " << e.to->id << "\n";
                }
            }
            for (auto& b : n->between_connections) {
                std::cout << n->id << ":" << coords.contains(b.left) << coords.contains(b.center) << coords.contains(b.right) << "\n";
            }
        }

        std::cout << coords.size() << "/" << graph.size() << "\n";

        std::cout << *graph.at("FPR") << "\n";
        std::cout << coords.at(graph.at("NDMQ")).x << " , " << coords.at(graph.at("NDMQ")).y << "\n";

        XYVect answer = coords.at(graph.at("X"));
        std::string ans = std::to_string(answer.x) + "," + std::to_string(answer.y);
        
        reportSolution(ans);
    }

    void parseBenchReset() override {
        graph.clear();
    }

    private:
    Graph graph;
};

} // namespace

#undef DAY