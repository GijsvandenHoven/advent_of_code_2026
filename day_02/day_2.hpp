#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>

#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 2

NAMESPACE_DEF(DAY) {

enum class Language : char {
    R = 'r',
    O = 'o',
    Y = 'y',
    G = 'g',
    B = 'b',
    V = 'v'
};
    
CLASS_DEF(DAY) {
    public:
    DEFAULT_CTOR_DEF(DAY)

    void parse(std::ifstream &input) override {
        int c;
        while ((c = input.get()) != EOF) {
            auto token = static_cast<Language>(static_cast<char>(c));
            program.emplace_back(token);
        }

        // std::ranges::for_each(program, [](auto& l) { std::cout << static_cast<char>(l) << "\n"; });
    }

    static int next(int x) { return (x + 1) % size; }
    static int prev(int x){ return (x - 1 + size) % size; };

    void v1() const override {
        
        std::map<Language, std::map<Language, int>> state_machine;
        for (int i = 0; i < size; ++i) {
            auto& map = state_machine[order[i]];
            int dist = 1;
            for (int j = next(i); j != i; j = next(j)) {
                map[order[j]] = dist++;
            }
            map[order[i]] = dist;
        }

        int dist = 0;
        Language state = Language::R;
        for (auto& instruction : program) {

            dist += state_machine.find(state)->second.find(instruction)->second;
            state = instruction;
        }
        
        reportSolution(dist);
    }

    void v2() const override {
        std::map<Language, int> histogram;
        for (auto& item : program) {
            histogram[item]++; // kind of a bad histogram, it would skip keys that don't exist, could instead represent that as 0?
        }
        histogram[Language::R]++; // The implicit starting point is also counted as a visit for this one.
        
        int i = 0;
        int dist = 0;
        do {
            auto state = order[i];
            
            if (histogram.contains(state)) { // I see that input, it is MISSING A COLOR!!!
                const int color_cont_dist = size * (histogram[state] - 1);
                dist += color_cont_dist;
            }
            
            i = prev(i);
        } while (i != 0);

        i = 0;
        while (true) {
            int steps_to_next = dist_to_farthest_from(i, histogram);
            i = (i + steps_to_next) % size;

            if (i == 0) break;

            dist += steps_to_next;
        }
        
        reportSolution(dist);
    }

    static int dist_to_farthest_from(int i, const std::map<Language, int>& histogram) {
        for (int dist = 5; dist > 0; --dist) {
            i = prev(i);
            auto target = order[i];
            if (histogram.contains(target)) {
                return dist;
            }
        }

        throw std::logic_error("Nothing other than this color exists in the histogram. There is no previous to visit.");
    }

    void parseBenchReset() override {
        program.clear();
    }

    private:
    std::vector<Language> program;
    static constexpr std::array<Language, 6> order = { Language::R, Language::O, Language::Y, Language::G, Language::B, Language::V };
    static constexpr int size = order.size();
};

} // namespace

#undef DAY