#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>

#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 10

NAMESPACE_DEF(DAY) {

struct XYVect { int x; int y; };
inline bool operator<(const XYVect& a, const XYVect& b) { return a.y < b.y || (a.y == b.y && a.x < b.x); }
    
struct Node {
    std::set<Node*> cons{};

    char type = '\0';

    Node() = delete;
    explicit Node(char t) : type(t) {}
};
    
struct Problem { // contains multiple robots that need to pathfind over a graph to a shelter tile. On the input, it appears that shelters are NOT shared.
    Problem() = delete;
    Problem(const Problem& other) = delete;
    Problem(Problem&& other) noexcept { // whoops, double-free error when the Problem vector grows. Certified raw pointer moment ;)
        bots = other.bots;
        nodes = other.nodes;
        shelters = other.shelters;
        other.nodes.clear();
        other.bots.clear();
        other.shelters.clear();
    }
    
    explicit Problem(const std::string& input) {
        std::istringstream ss(input);

        int x = 0; int y = 0;
        while (ss.peek() != EOF) {
            char c = static_cast<char>(ss.get());
            XYVect xy = {x,y};
            switch (c) {
                case '#': break;
                case '.': nodes.emplace(xy, new Node(c)); break;
                case '@': nodes.emplace(xy, new Node(c)); bots.emplace(xy); break;
                case 'S': nodes.emplace(xy, new Node(c)); shelters.emplace(xy); break;
                case '\n': ++y; x = -1; break;
                default: throw std::logic_error("Unknown char.");
            }
            ++x;
        }

        // make connections, bidirectional.
        for (auto& [xy, n] : nodes) {
            XYVect L {xy.x-1, xy.y};
            XYVect R {xy.x+1, xy.y};
            XYVect U {xy.x, xy.y-1};
            XYVect D {xy.x, xy.y+1};

            if (nodes.contains(L)) {
                n->cons.emplace(nodes.at(L));
            }
            if (nodes.contains(R)) {
                n->cons.emplace(nodes.at(R));
            }
            if (nodes.contains(U)) {
                n->cons.emplace(nodes.at(U));
            }
            if (nodes.contains(D)) {
                n->cons.emplace(nodes.at(D));
            }
        }
    }

    [[nodiscard]] int get_step_count() const {
        int s = 0;
        for (auto& vec : bots) {
            s += find_steps_to_S(nodes.at(vec));
        }
        return s;
    }

    static int find_steps_to_S(const Node* start) {
        // BFS to any S.
        using Data = std::pair<const Node*, int>;
        std::queue<Data> q;
        std::set<const Node*> seen;

        q.emplace(start, 0);
        seen.emplace(start);
        while (! q.empty()) {
            auto [n, d] = q.front();
            q.pop();

            if (n->type == 'S') return d;
            
            for (auto* p : n->cons) {
                if (! seen.contains(p)) {
                    seen.emplace(p);
                    q.emplace(p, d+1);
                }
            }
        }

        throw std::logic_error("Unreachable.");
    }

    struct State {
        std::vector<XYVect> positions;
        std::string to_str() {
            std::ostringstream ss;;
            for (auto& [x, y] : positions) {
                ss << x << "," << y << ";";
            }
            return ss.str();
        }
    };

    [[nodiscard]] int get_broadcast_step_count() const {

        std::map<XYVect, int> distances;
        calc_distances(distances);
        
        std::set<std::string> known_states;
        State s { {bots.begin(), bots.end()} };
        std::string s_str = s.to_str();
        
        std::queue<std::pair<State, int>> queue;
        queue.emplace(std::move(s), 0);
        known_states.emplace(std::move(s_str));

        int best = 0;
        while (! queue.empty()) {
            auto [current, depth] = std::move(queue.front());
            queue.pop();

            if (depth > best) {
                best = depth;
                std::cout << best << "\n";
            }

            if (state_is_sheltered(current)) {
                std::cout << "ans = " << depth << "\n";
                return depth;
            }

            std::array<State, 4> n_states;
            n_states[0] = state_move(current, XYVect{0, -1});
            n_states[1] = state_move(current, XYVect{0, 1});
            n_states[2] = state_move(current, XYVect{-1, 0});
            n_states[3] = state_move(current, XYVect{1, 0});

            for (auto& n_s : n_states) {
                auto n_s_str = n_s.to_str();
                if (! known_states.contains(n_s_str)) {
                    // It's too slow! we need a heuristic to decide whether a state should be pruned.
                    // Idea: mark each node with a distance to S.
                    // If a new state is _objectively_ worse, being, EVERY position is worse than before. Don't queue it.
                    known_states.emplace(std::move(n_s_str));
                    if (! state_is_objectively_worse(current, n_s, distances)) {
                        queue.emplace(std::move(n_s), depth + 1);
                    }
                }
            }

            // std::cout << "QS: " << queue.size() << "\n";
        }

        throw std::logic_error("No solution");
    }

    [[nodiscard]] State state_move(const State& input, XYVect delta) const {
        // try to make the move by referencing the node map. The individual bots do not move if there is no adjacent node.
        State result;
        for (auto& pos : input.positions) {
            XYVect target = { pos.x + delta.x, pos.y + delta.y };
            XYVect newpos{};
            if (nodes.contains(target)) {
                newpos = target;
            } else {
                newpos = pos;
            }

            result.positions.emplace_back(newpos);
        }

        return result;
    }

    [[nodiscard]] bool state_is_sheltered(const State& input) const {
        bool OK = true;
        for (auto& xy : input.positions) {
            OK = OK && nodes.at(xy)->type == 'S';
        }
        return OK;
    }

    static bool state_is_objectively_worse(const State& before, const State& after, const std::map<XYVect, int>& distances) {
        if (before.positions.size() != after.positions.size()) throw std::logic_error("How did you even do that?");
        
        for (int i = 0; i < before.positions.size(); ++i) {
            int xybefore = distances.at(before.positions[i]);
            int xyafter = distances.at(after.positions[i]);

            if (xyafter < xybefore) {
                return false;
            }
        }
        
        return true;
    }

    void calc_distances(std::map<XYVect, int>& distances) const {
        for (auto& s : shelters) {
            
            std::queue<std::pair<XYVect, int>> q;
            std::set<XYVect> seen;

            q.emplace(s, 0);
            seen.emplace(s);

            while (! q.empty()) {
                auto [current, dist] = q.front();
                q.pop();

                distances.emplace(current, dist);

                std::array<XYVect, 4> next = {{
                        {current.x, current.y-1}, {current.x, current.y+1},
                        {current.x-1, current.y}, {current.x+1, current.y}
                }};

                for (auto& xy : next) {
                    if (nodes.contains(xy)) {
                        if (! seen.contains(xy)) {
                            seen.emplace(xy);
                            q.emplace(xy, dist + 1);
                        }
                    }
                }
            }
            
        }
    }
    
    std::set<XYVect> bots;
    std::set<XYVect> shelters;
    std::map<XYVect, Node*> nodes;
    ~Problem() { for (auto* n : nodes | std::views::values) delete n; }
};
    
CLASS_DEF(DAY) {
    public:
    DEFAULT_CTOR_DEF(DAY)

    void parse(std::ifstream &input) override {
        std::string data;
        data.reserve(5000);
        int prev = EOF;
        while (input.peek() != EOF) {
            auto i = input.get();

            if (i == '\n' && prev == '\n') {
                // end of problem, commit and make a new one.
                puzzles.emplace_back(data);
                data.clear();
            } else {
                data += static_cast<char>(i);
            }

            prev = i;
        }

        puzzles.emplace_back(data); // after the EOF, the last commit.
    }

    void v1() const override {
        int64_t product = 1;
        for (const auto& p : puzzles) {
            product *= p.get_step_count();
        }
        reportSolution(product);
    }

    // answers reported by brute force:
    // 27, 62, 544, 30, 24. The brute force completed in the background while i was implementing optimisations. LOL.
    void v2() const override {
        int64_t product = 1;

#pragma omp parallel for default(none) shared(product)
        for (const auto & puzzle : puzzles) {
            auto ans = puzzle.get_broadcast_step_count();

#pragma omp critical
            {
                product *= ans;
            }
        }
        
        reportSolution(product);
    }

    void parseBenchReset() override {
        puzzles.clear();
    }

    private:
    std::vector<Problem> puzzles;
};

} // namespace

#undef DAY