#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>

#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 8

NAMESPACE_DEF(DAY) {

CLASS_DEF(DAY) {
    public:
    DEFAULT_CTOR_DEF(DAY)

    void parse(std::ifstream &input) override {
        std::string seedline;
        std::string startline;
        std::string lengthline;

        std::getline(input, seedline);
        std::getline(input, startline);
        std::getline(input, lengthline);

        seed = seedline.substr(6);
        pass_start = std::stoi(startline.substr(16));
        pass_len = std::stoi(lengthline.substr(17));
    }

    static void insert_data(auto inserter, auto taker, int amount) {
        for (int i = 0; i < amount; ++i) {
            *inserter = *taker;
            ++taker;
            ++inserter;
        }
    }

    static int fill(std::vector<char>& out, int goal, int step_size) {
        while (out.size() < goal) {
            out.reserve(out.size() + step_size);
            int size = step_size;
            auto reverse_reader = out.rend() - (step_size + size - 1);
            auto back = std::back_inserter(out);

            insert_data(back, reverse_reader, step_size);
            
            ++step_size;
        }

        return step_size;
    }

    void v1() const override {
        std::vector<char> data (seed.size());
        auto goal = pass_start + pass_len;
        data.reserve(static_cast<int>(goal * 1.1));

        std::ranges::copy(seed, data.begin());

        fill(data, goal, 1);
        

        std::string out;
        out.resize(pass_len);
        auto start = data.begin() + pass_start - 1;
        std::ranges::copy(start, start + pass_len, out.begin());

        std::ranges::for_each(data, [](char d){ std::cout << d; });
        
        reportSolution(out);
    }
    
    void v2() const override {
        // What step and offset are we actually in?
        int64_t position = security + pass_start;

        // function mapping to step is a pyramid: 1,3,6,10,... N*(N+1)/2
        // find N so that N*N+1/2 > position.
        constexpr int64_t layers_before_answer = 14142135;
        constexpr int64_t chars_before_my_step = layers_before_answer * (layers_before_answer+1) / 2;
        static_assert((layers_before_answer * (layers_before_answer+1)) / 2 < security);
        static_assert((layers_before_answer+1) * (layers_before_answer+2) / 2 > security + 1568 + 16); // hardcoded numbers based on puzzle input.

        int64_t real_offset = chars_before_my_step + static_cast<int64_t>(seed.size());
        int64_t pass_beginning_in_step = (position - real_offset) - 1; // todo: keep a close eye on this -1, this is bug fuel.

        // Walk backwards only through the 'arrows' of the example instead of brute force.
        // The recursion needs to be able to handle splitting up across multiple steps.

        // Build a base case table to look up from.
        std::vector<char> lookup;
        fill(lookup, 1'000'000, 1);
        
        reportSolution(pass_beginning_in_step);
    }

    void parseBenchReset() override {

    }

    private:
    std::string seed;
    int pass_start = 0;
    int pass_len = 0;
    static constexpr int64_t security = 100'000'000'000'000;
};

} // namespace

#undef DAY