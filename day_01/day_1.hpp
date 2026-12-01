#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>

#include "../util/Day.hpp"
#include "../util/macros.hpp"
#include <set>

#define DAY 1

NAMESPACE_DEF(DAY) {

    CLASS_DEF(DAY) {
        public:
        DEFAULT_CTOR_DEF(DAY)

        void parse(std::ifstream &input) override {
            while (! input.eof()) {
                int x;
                input >> x;
                IDs.emplace_back(x);
            }
        }

        void v1() const override {
            std::map<int, int> histogram;
            for (auto& v : IDs) {
                histogram[v] += 1;
            }

            std::vector<std::pair<int,int>> sorted (histogram.size());
            std::partial_sort_copy(histogram.begin(), histogram.end(), sorted.begin(), sorted.end(), [](auto& p1, auto& p2) {
                return p1.second > p2.second;
            });

            std::ranges::for_each(sorted, [](auto& p) { std::cout << p.first << ", " << p.second << "\n"; });
            
            reportSolution(sorted[0].first * sorted[1].first * sorted[2].first);
        }

        void v2() const override {
            reportSolution(0);
        }

        void parseBenchReset() override {

        }

        private:
        std::vector<int> IDs;
    };

} // namespace

#undef DAY