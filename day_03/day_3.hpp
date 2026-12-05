#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>

#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 3

NAMESPACE_DEF(DAY) {

struct Tree {
    int x;
    int y;

    [[nodiscard]] bool is_h_line_piece(const Tree& other) const {
        return other.y == y;
    }

    [[nodiscard]] bool is_v_line_piece(const Tree& other) const {
        return other.x == x;
    }

    bool operator==(const Tree& other) const { return other.x == x && other.y == y; }
};

using Line = std::pair<Tree, Tree>;
using Parallel = std::pair<Line, Line>;
    
CLASS_DEF(DAY) {
    public:
    DEFAULT_CTOR_DEF(DAY)

    void parse(std::ifstream &input) override {
        int x = 0;
        int y = 0;
        while (input.peek() != EOF) {
            char v = static_cast<char>(input.get());
            switch (v) {
                case '\n':
                    ++y;
                    x = 0;
                    break;
                case '#':
                    trees.emplace_back(x, y);
                    ++x;
                    break;
                default:
                    ++x;
                    break;
            }
        }
    }

    static bool is_parallel_h_piece(Line& l1, Line& l2) {
        return l1.first.x == l2.first.x && l1.second.x == l2.second.x;
    }

    static bool is_parallel_v_piece(Line& l1, Line& l2) {
        return l1.first.y == l2.first.y && l1.second.y == l2.second.y;
    }

    static bool is_rectangle(Parallel& p1, Parallel& p2) {
        return p1.first.first == p2.first.first && p1.first.second == p2.second.first && p1.second.first == p2.first.second && p1.second.second == p2.second.second;
    }

    void v1() const override {
        // std::ranges::for_each(trees, [](auto& t) { std::cout << t.x << ", " << t.y << "\n"; });

        std::vector<Line> h_lines;
        std::vector<Line> v_lines;
        std::vector<Parallel> h_para;
        std::vector<Parallel> v_para;
        
        for (auto& t1 : trees) {
            for (auto& t2 : trees) {
                if (&t1 == &t2) continue;
                
                if (t1.is_h_line_piece(t2) && t1.x < t2.x) {
                    h_lines.emplace_back(t1, t2);
                }

                if (t1.is_v_line_piece(t2) && t1.y < t2.y) {
                    v_lines.emplace_back(t1, t2);
                }
            }
        }

        // std::cout << h_lines.size() << " .. " << v_lines.size() << "\n";
        
        for (Line& line1 : h_lines) {
            for (Line& line2 : h_lines) {
                if (&line1 == &line2) continue;

                if (is_parallel_h_piece(line1, line2) && line1.first.y < line2.first.y) {
                    h_para.emplace_back(line1, line2);
                }
            }
        }

        for (Line& line1 : v_lines) {
            for (Line& line2 : v_lines) {
                if (&line1 == &line2) continue;

                if (is_parallel_v_piece(line1, line2) && line1.first.x < line2.first.x) {
                    v_para.emplace_back(line1, line2);
                }
            }
        }

        // std::cout << "para " << h_para.size() << " , " << v_para.size() << "\n";

        int square = 0;
        for (auto& hp : h_para) {
            for (auto& vp : v_para) {
                if (is_rectangle(hp, vp)) {
                    square += (hp.first.second.x - hp.first.first.x) == (vp.first.second.y - vp.first.first.y); 
                }
            }
        }
        
        reportSolution(square);
    }

    void v2() const override {
        std::vector<Tree> sorted = trees;
        std::ranges::sort(sorted, [](auto& a, auto& b) {
            return a.y < b.y || (a.y == b.y && a.x < b.x);
        });

        // This solution is horrendous.
        // I think instead, this could have worked in O(x^2) instead of O(x^4):
        // take two arbitrary coordinates, compute the vector.
        // In point 1 and point 2: Rotate the vector 90 degrees using a classic 2x2 matrix, if there is points at the vec for both it's a square.
        int square = 0;
        for (int i = 0; i < sorted.size(); ++i) {
            for (int j = i + 1; j < sorted.size(); ++j) {
                for (int k = j + 1; k < sorted.size(); ++k) {
                    for (int l = k + 1; l < sorted.size(); ++l) {
                        auto& p1 = sorted[i];
                        auto& p2 = sorted[j];
                        auto& p3 = sorted[k];
                        auto& p4 = sorted[l];
                        auto delta_h_1 = std::make_pair(p1.x - p2.x, p1.y - p2.y);
                        auto delta_h_2 = std::make_pair(p3.x - p4.x, p3.y - p4.y);
                        auto delta_v_1 = std::make_pair(p1.x - p3.x, p1.y - p3.y);
                        auto delta_v_2 = std::make_pair(p2.x - p4.x, p2.y - p4.y);
                        auto diag_dist_1 = std::make_pair(p1.x - p4.x, p1.y - p4.y);
                        auto diag_dist_2 = std::make_pair(p2.x - p3.x, p2.y - p3.y);

                        if (delta_h_1 == delta_h_2 && delta_v_1 == delta_v_2) {
                            // if (std::abs(diag_dist_1.first) == std::abs(diag_dist_2.first) && std::abs(diag_dist_1.second) == std::abs(diag_dist_2.second)) {
                            auto pyt = [](std::pair<int,int>& p) { return std::sqrt(p.first * p.first + p.second * p.second); };
                            // auto manhattan = [](std::pair<int,int>& p) { return std::abs(p.first) + std::abs(p.second); };
                            if (pyt(delta_h_1) == pyt(delta_v_1) && pyt(delta_h_1) == pyt(delta_v_2) && pyt(diag_dist_1) == pyt(diag_dist_2)) { //  && pyt(delta_h_2) == pyt(delta_v_1) && pyt(delta_h_2) == pyt(delta_v_2)
                                square++;
                                // std::cout << delta_h_1.first << "!" << delta_h_1.second << ", " << delta_v_1.first << "!" << delta_v_1.second << "\n";
                                // std::cout << "sqr " << p1.x << "," << p1.y << " - " << p2.x << ", " << p2.y << " - " << p3.x << ", " << p3.y << " - " << p4.x << ", " << p4.y << "\n";
                                // std::cout << diag_dist_1.first << ", " << diag_dist_1.second << " : " << diag_dist_2.first << ", " << diag_dist_2.second << "\n";
                            }
                        }
                    }
                }
            }
        }
        
        
        reportSolution(square);
    }

    void parseBenchReset() override {
        trees.clear();
    }

    private:
    std::vector<Tree> trees;
};

} // namespace

#undef DAY