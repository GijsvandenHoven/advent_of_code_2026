#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>

#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 4

NAMESPACE_DEF(DAY) {

CLASS_DEF(DAY) {
    public:
    DEFAULT_CTOR_DEF(DAY)

    void parse(std::ifstream &input) override {
        std::string str;
        while (std::getline(input, str)) {
            codes.emplace_back(std::move(str));
        }

        std::ranges::for_each(codes, [this](const std::string& s) {
            gigacode += s;
        });
    }

    static bool can_char_fit_on_parity(char c, int dist, int offset, const std::string& code) {
        for (int i = offset; i < code.size(); i += dist) {
            if (code[i] != '?' && code[i] != c) {
                return false;
            }
        }
        return true;
    }

    static int get_cost(const std::string& code) {
        int dist = 1;
        for (int i = 0; i < code.size(); ++i) {
            char c = code[i];
            if (c == '?') continue;

            if (can_char_fit_on_parity(c, dist, i % dist, code)) continue;
            
            ++dist;
            i = 0;
        }

        return dist;
    }

    void v1() const override {
        int cost = 0;
        for (auto& code : codes) {
            int this_cost = get_cost(code);
            std::cout << this_cost << "\n";
            cost += this_cost;
        }
        
        reportSolution(cost);
    }

    void v2() const override {
        reportSolution(get_cost(gigacode));
    }

    void parseBenchReset() override {
        codes.clear();
        gigacode.clear();
    }

    private:
    std::vector<std::string> codes;
    std::string gigacode;
};

} // namespace

#undef DAY