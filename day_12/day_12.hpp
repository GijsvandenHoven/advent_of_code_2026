#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>

#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 12

NAMESPACE_DEF(DAY) {

enum class Dir {
    N, E, S, W
};

inline std::ostream& operator<<(std::ostream& os, const Dir& d) { os << (d == Dir::N ? 'N' : d == Dir::E ? 'E' : d == Dir::S ? 'S' : d == Dir::W ? 'W' : '?'); return os; } 

struct Path {
    std::vector<std::tuple<char,Dir,Dir>> sequence;
    int64_t cost;
};
    
using DirMap = std::map<std::pair<Dir,Dir>, int>;
using PathMap = std::map<std::pair<Dir, Dir>, Path>;
    
struct Room {

    static void parse_meta(Room& r, std::ifstream& input) {
        std::string ln;
        while (std::getline(input, ln), ! ln.empty()) {
            r.meta.emplace_back(ln.begin(), ln.end());

            if (input.peek() == EOF) break;
        }
    }

    static void parse_maze(Room& r, std::ifstream& input) {
        std::string ln;
        std::vector<std::vector<char>> mundane;
        while (std::getline(input, ln), ! ln.empty()) {
            mundane.emplace_back(ln.begin(), ln.end());

            if (input.peek() == EOF) break;
        }

        for (auto& v : mundane) {
            r.maze.emplace_back();
            for (auto& c : v) {
                r.maze.back().emplace_back(c == '.');
            }
        }
    }

    static Room parse(std::ifstream& input) {
        Room r;
        
        std::string ln;
        std::getline(input, ln);
        r.name = ln[6];
        std::getline(input, ln); // newline.

        parse_meta(r, input);

        parse_maze(r, input);

        std::getline(input, ln); // consume extra \n. that the puzzle input uses to separate rooms.

        return r;
    }

    void solve_maze() {
        // get the distance from any point to any other point. Assumes square mazes.
        int center = static_cast<int>(maze.size()) / 2;
        int edge = static_cast<int>(maze.size() - 1);
        static const std::map<Dir, std::pair<int,int>> endpoints = {
            {Dir::N, {center, 0}},
            {Dir::E, {edge, center}},
            {Dir::S, { center, edge }},
            {Dir::W, { 0, center } }
        };

        for (auto& [key, point] : endpoints) {
            // do a full BFS, fill in the distances.
            std::vector<std::vector<int>> distances;
            BFS_maze(distances, point);
            for (auto& [k2, p2] : endpoints) {
                maze_sols.emplace(std::make_pair(key, k2), distances.at(p2.second).at(p2.first));
            }
        }

        // Check: Do rooms exist that have more than one exit?
        // int exit_count = 0;
        // for (auto& [path, cost] : maze_sols) {
        //     if (cost != 0 && cost != inf_dist) {
        //         std::cout << name << ": (" << cost << ") " << path.first << "-" << path.second << "\n";
        //         ++exit_count;
        //     }
        // }
        // if (exit_count > 2) std::cout << "\t! " << name << "\n";
    }

    void BFS_maze(std::vector<std::vector<int>>& distances, std::pair<int,int> start) const {
        std::queue<std::pair<std::pair<int,int>, int>> q;
        std::set<std::pair<int,int>> seen;

        const std::vector input(maze.size(), inf_dist);
        distances.resize(maze.size(), input);

        q.emplace(start, 0);
        seen.emplace(start);

        while (!q.empty()) {
            auto [p, d] = q.front();
            q.pop();
            
            distances.at(p.second).at(p.first) = d;
            std::array<std::pair<int,int>, 4> neighbors = {{
                { p.first-1, p.second }, { p.first+1, p.second }, { p.first, p.second+1 }, { p.first, p.second-1 }
            }};
            
            for (auto [x,y] : neighbors) {
                if (x < 0 || x >= maze.size() || y < 0 || y >= maze.size()) continue; // assuming square once again.
                if (! maze.at(y).at(x)) continue;

                auto candidate = std::make_pair(x,y);
                if (! seen.contains(candidate)) {
                    seen.emplace(candidate);
                    q.emplace(candidate, d+1);
                }
            }
        }
    }

    void solve_meta(const std::map<char, Room>& mundane_solutions) {
        // commit 2e6204e6a8d010bb387c542b36b5dda74e6edd04 showed that only cardinal ends of all puzzle pieces are entry/exit points.
        std::vector<std::tuple<int,int,Dir>> points = {
            { meta.size()/2, 0, Dir::N },
            { meta.size()-1, meta.size()/2, Dir::E },
            { meta.size()/2, meta.size()-1, Dir::S },
            { 0, meta.size()/2, Dir::W }
        };

        std::cout << "Solve for " << name << "\n";
        for (auto& p : points) {
            BFS_meta(p, mundane_solutions);
        }
        for (auto& [dp, dist] : meta_sols) {
            std::cout << dp.first << ", " << dp.second << " -> " << dist.cost << "\n\t";
            for (auto& room : dist.sequence) { std::cout << std::get<0>(room) << " (" << std::get<1>(room) << "|" << std::get<2>(room) << ") - "; } std::cout << "\n";
        }
    }

    void BFS_meta(const std::tuple<int,int, Dir>& start, const std::map<char, Room>& mundane_solutions) {
        auto can_go_to_here = [&](char k, Dir f, Dir t) -> bool {
            auto dist = mundane_solutions.at(k).maze_sols.at({f,t});
            return dist != 0 && dist != inf_dist;
        };
        auto coord = [&](Dir d, const std::pair<int,int>& origin) -> std::pair<int,int> {
            switch (d) {
                case Dir::E: return {origin.first + 1, origin.second};
                case Dir::W: return {origin.first - 1, origin.second};
                case Dir::N: return {origin.first, origin.second - 1};
                case Dir::S: return {origin.first, origin.second + 1};
                default: throw std::logic_error("Dir enum corrupted.");
            }
        };
        auto inv = [](Dir d) { return d == Dir::E ? Dir::W : d == Dir::W ? Dir::E : d == Dir::N ? Dir::S : d == Dir::S ? Dir::N : static_cast<Dir>(999);  };

        std::queue<std::tuple<int,int,Dir,Path>> q; // Path has a vector getting copied into a queue, super cringe but building a sequence of pointers to parent like in the textbook seems... annoying :)

        // Straight up not needed because the puzzle has no cycles it appears. We would notice otherwise! (infinite loops)
        // std::set<std::tuple<int,int,Dir>> seen;
        // seen.emplace(start);
        
        Path p {{}, 0};
        q.emplace(std::get<0>(start), std::get<1>(start), std::get<2>(start), p);

        while (! q.empty()) {
            auto [x, y, d, path] = q.front();
            char key = meta.at(y).at(x);
            q.pop();

            auto add_to_solutions_if_exit = [&](Dir exit) {
                if (can_go_to_here(key, d, exit)) {
                    // 1 is added because traversal cost is defined as the price to 'leave' this maze. This makes smooth connections with the start point assuming already being in.
                    // In the topmost layer of the puzzle, this cost-of-one to leave must be subtracted. Inner layers do have to count it.
                    int traversal_cost = 1 + path.cost + mundane_solutions.at(key).maze_sols.at({d, exit});
                    Path p_c { path.sequence, traversal_cost };
                    p_c.sequence.emplace_back(key, d, exit);
                    meta_sols[{std::get<2>(start), exit}] = p_c;
                }
            };

            // This position is an exit if it is on the edge and there exists a way to get out from our entry point.
            // This is duplicated snusk.
            if (x == 0) { // on the left edge, can we get west?
                add_to_solutions_if_exit(Dir::W);
            } else if (x == meta.size() - 1) {
                add_to_solutions_if_exit(Dir::E);
            }
            
            if (y == 0) {
                add_to_solutions_if_exit(Dir::N);
            } else if (y == meta.size() - 1) {
                add_to_solutions_if_exit(Dir::S);
            }

            // explore neighbors of this spot.
            for (auto& nd : dirs) {
                auto step = std::make_pair(d, nd);
                auto nc = coord(nd, {x,y});
                if (can_go_to_here(key, d, nd) && (nc.first >= 0 && nc.first < meta.size() && nc.second >= 0 && nc.second < meta.size())) {
                    int this_dist = mundane_solutions.at(key).maze_sols.at(step);
                    Path p_c { path.sequence, path.cost + this_dist + 1 };
                    p_c.sequence.emplace_back(key, d, nd);
                    q.emplace(nc.first, nc.second, inv(nd), p_c);
                }
            }
        }
    }
    
    std::vector<std::vector<bool>> maze;
    std::vector<std::vector<char>> meta;

    char name = '\0';
    DirMap maze_sols;
    PathMap meta_sols;

    static constexpr int inf_dist = 999'999'999;
    static constexpr std::array<Dir, 4> dirs = {{ Dir::N, Dir::E, Dir::S, Dir::W }};
};
    
CLASS_DEF(DAY) {
    public:
    DEFAULT_CTOR_DEF(DAY)

    void parse(std::ifstream &input) override {
        while (input.peek() != EOF) {
            Room r = Room::parse(input);
            rooms.emplace(r.name, r);
        }

        // Yeah, I am solving part of the puzzle in the parse step. What will you do about it?
        // It's this or copy the rooms map in the solution with my architecture.
        for (auto& r : rooms | std::views::values) {
            r.solve_maze();
        }
        for (auto& r : rooms | std::views::values) {
            r.solve_meta(rooms);
        }
    }

    // I need to see what this nonsense looks like.
    // Observations:   9 is a complete dead end. Nothing enters and leaves. Useless trash block.
    //                 2 is a diagonal passage. from center bottom to right, from left to top.
    //                 t is a diagonal passage. from center bottom to left, from top to right.
    //                 T is a left-to-right passage.
    //                     This makes sense then, because of T being T -> T -> t -> t -> 2 -> 2 -> T.
    //                     Furthermore then, A T can be chained. 't' is 24 steps (either) and so is '2'.
    //                     40 + 40 + 24 + 24 + 24 + 24 + 40 BUT extra step to transition, so + 6 = 222 steps for a double-expansion T.
    //                      5 * 24 for a double-expanded 't'.
    //                      5 * 24 for a double expanded '2' likewise.
    //                      Adding a flat 6 again to transition between the double-expanded tiles, there is 1152 steps for triple expansion.
    //                      5 * 120 * 4 -> 2400 tiles on the '2t' segment trip-expanded. Add 6 and 3xT -> 5862 for quad expansion.
    //                      5 * 600 * 4 -> 12k tiles on '2t' quad expanded. Add 6 and 3xT -> 29'592 for quint expansion.
    //                      5 * 3k * 4 -> 60k tiles on '2t' quint expanded. Add 6 and 3xT -> 148'782 for sext expansion
    //                      5 * 15k * 4 -> 300k tiles on '2t' sext expanded. Add 6 and 3xT -> 746'352 for sept expansion.
    //                      5 * 75k * 4 -> 1.5m tiles on '2t' sept expanded. Add 6 and 3xT -> 3'739'062 for oct expansion.
    // not quite right. +1? 5 * 375k * 4 -> 7.5m tiles on '2t' oct expanded. Add 6 and 3xT -> 18'717'192??
    // Not quite like the 19,472,200 answer. Something is wrong here? Maybe compounding off by one? Also, the end digit is stuck on '2'.

    // This was tried again using paths that act like puzzle pieces: A protrusion of 'one' to bridge the connection.
    // Only on the final layer, the extra 'one' is removed.
    // Proc: Know the string of meta it takes to move through the room.
    // In the case of example T: 'T -> T -> t -> t -> 2 -> 2 -> T'.
    // Costing, as produced by the meta solution map: 41+41+25+25+25+25+41
    // The other rooms relevant, 't' and '2', have strings 't t t t t' and '2 2 2 2 2' respectively. Thus, its cost is 5x{itself} on an expansion.
    // The cost per layer for T is then: 3xT + 2xt + 2x{2}.
    // T(1) = 223 t(1) = 125   2(1) = 125    (from now on, t and 2 will be represented as one)
    // T(2) = 3x T(1) + 4x t(1) = 1169  ;   t(2) = 5 x t(1) = 625
    // T(3) = 3x T(2) + 4x t(2) = 6007  ;   t(3) = 5 x t(2) = 3125
    // T(4) = 3x T(3) + 4x t(3) = 30521 ;   t(4) = 5 x t(3) = 15625
    // T(5) = 3x T(4) + 4x t(4) = 154063    t(5) = 78125
    // T(6) = 774689
    // T(7) = 3886567
    // T(8) = 19472201
    // Ans = T(8) - 1 = 19472200.
    void print_one_expansion() const {
        auto& grid = rooms.at('T').meta;
        // for each char, print the maze
        // by printing the 5 rows
        for (auto& row : grid) {
            for (int i = 0; i < row.size(); ++i) { // square assumed.
                // print every element at this sub-row.
                for (auto c : row) {
                    auto& m = rooms.at(c).maze;
                    auto& mazerow = m.at(i);
                    for (auto b : mazerow) std::cout << (b ? '.' : '#');
                }
                std::cout << "\n";
            }
        }
    }

    void human_solving_test_grounds() const {
        // print_one_expansion();
        Room test_r;
        std::ifstream file;
        file.open("../day_12/puzzle_T_expanded.txt");
        Room::parse_maze(test_r, file);
        file.close();

        // Given this expansion of T, let's find out how many ways there really are through there.
        // I suspect there is only one in each cardinal direction, AT MOST.
        // get potential starting points from the perimeter.
        int i = 0;
        std::vector<std::pair<int,int>> entries;
        for (auto& row : test_r.maze) {
            if (i == 0 || i == test_r.maze.size() - 1) {
                for (int j = 0; j < row.size(); ++j) {
                    if (row.at(j)) {
                        entries.emplace_back(j, i);
                    }
                }
            }

            if (row.at(0)) {
                entries.emplace_back(0, i);
            }
            if (row.at(row.size() - 1)) {
                entries.emplace_back(row.size() - 1, i);
            }
            
            ++i;
        }

        std::cout << " There are " << entries.size() << " Entry points.\n"; // 4x19, kinda obvious. oops.

        for (auto& entry : entries) {
            std::vector<std::vector<int>> distances;
            test_r.BFS_maze(distances, entry);
            // for an exit to exist, it must have a distance value for some other entry. Except 0, of course. That's itself.
            for (auto& exit : entries) {
                auto& d = distances.at(exit.second).at(exit.first);
                if (d != 0 && d != Room::inf_dist) {
                    // Capital T of the main puzzle has 1180 steps to go from left to right, and it's the only path. That can be a good verification tool.
                    // This also means that the shape of the puzzle input, similar to the example, is a constantly expanded left-to-right.
                    // Later note: the meta_solve reports 1181, which is indeed correct as it adds 1 at the end for 'traversal cost'.
                    std::cout << entry.first << ", " << entry.second << " has (" << d << " step) exit at " << exit.first << ", " << exit.second << "\n";
                }
            }
        }
    }

    // 6131066257801 by 6131066257801 map. (19^10). Even just the meta tiles is 322687697779 by 322687697779.
    void v1() const override {
        // human_solving_test_grounds();

        // Calculate the recurrence layers.
        std::array<std::map<std::tuple<char, Dir, Dir>, int64_t>, 9> answers{};
        // room(0) is defined as the entry for the meta sol.
        // enter room(0) :
        for (auto& [key, r] : rooms) {
            for (auto from : Room::dirs) {
                for (auto to : Room::dirs) {
                    auto iter = r.meta_sols.find({from, to});
                    if (iter != r.meta_sols.end()) {
                        answers[0][{key, from, to}] = iter->second.cost;
                    }
                }
            }
        }

        std::cout << "\n\nanswers[0]\n";
        for (auto& [k, v] : answers[0]) {
            auto& [key, from, to] = k;
            std::cout << key << ": " << from << " - " << to << " = " << v << "\n";
        }

        // room(i) is given by sum of room(i-1) for each room in the sequence.
        for (int i = 1; i < answers.size(); ++i) {
            for (auto& [key, r] : rooms) {
                for (auto from : Room::dirs) {
                    for (auto to : Room::dirs) {
                        auto iter = r.meta_sols.find({from, to});
                        if (iter != r.meta_sols.end()) {
                            int64_t the_cost = 0;
                            auto& the_sequence = iter->second.sequence;
                            for (auto [item, in, out] : the_sequence) {
                                the_cost += answers[i-1].at({item, in, out});
                            }
                            answers[i][{key, from, to}] = the_cost;
                        }
                    }
                }
            }
        }

        std::cout << "\n\nanswers[8]\n";
        for (auto& [k, v] : answers[8]) {
            auto& [key, from, to] = k;
            std::cout << key << ": " << from << " - " << to << " = " << v << "\n";
        }
        

        // 834'239'268'979'600
        reportSolution(answers[8].at({'T', Dir::E, Dir::W}) - 1);
    }

    void v2() const override {
        reportSolution(0);
    }

    void parseBenchReset() override {

    }

    private:
    std::map<char, Room> rooms;
};

} // namespace

#undef DAY