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

using DirMap = std::map<std::pair<Dir,Dir>, int>;
    
struct Room {

    static Room parse(std::ifstream& input) {
        Room r;
        
        std::string ln;
        std::getline(input, ln);
        r.name = ln[6];
        std::getline(input, ln); // newline.

        while (std::getline(input, ln), ! ln.empty()) {
            r.meta.emplace_back(ln.begin(), ln.end());
        }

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

        std::getline(input, ln); // consume extra \n.

        r.solve_maze();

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
    
    std::vector<std::vector<bool>> maze;
    std::vector<std::vector<char>> meta;

    char name = '\0';
    DirMap maze_sols;

    static constexpr int inf_dist = 999'999'999;
};
    
CLASS_DEF(DAY) {
    public:
    DEFAULT_CTOR_DEF(DAY)

    void parse(std::ifstream &input) override {
        while (input.peek() != EOF) {
            Room r = Room::parse(input);
            rooms.emplace(r.name, r);
        }
    }

    void v1() const override {
        reportSolution(0);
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