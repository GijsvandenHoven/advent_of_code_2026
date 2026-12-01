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

        void get_sorted_histogram(std::vector<std::pair<int,int>>& result) const {
            std::map<int, int> histogram;
            for (auto& v : IDs) {
                histogram[v] += 1;
            }
            
            result.resize(histogram.size());
            std::partial_sort_copy(histogram.begin(), histogram.end(), result.begin(), result.end(), [](auto& p1, auto& p2) {
                return p1.second > p2.second;
            });
        }

        void v1() const override {
            std::vector<std::pair<int,int>> histo;
            get_sorted_histogram(histo);
            
            reportSolution(histo[0].first * histo[1].first * histo[2].first);
        }

        void v2() const override {
            std::vector<std::pair<int,int>> histo;
            get_sorted_histogram(histo);

            std::ranges::reverse(histo);
            
            reportSolution(histo[0].first * histo[1].first * histo[2].first);
        }

        void parseBenchReset() override {

        }

        private:
        std::vector<int> IDs;
    };

} // namespace

#undef DAY