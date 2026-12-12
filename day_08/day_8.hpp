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

    static auto has_repeat(auto start, const auto end, int size) {
        auto beginning = start;
        std::vector<char> target;
        for (int i = 0; i < size; ++i) {
            target.emplace_back(*start);
            ++start;
        }

        // std::cout <<"repeat check\n";
        // std::ranges::for_each(target, [](char d){ std::cout << d; });
        // std::cout << "\n";
        

        auto start_of_match = start;
        int at = 0;
        while (start < end) {
            if (*start == target.at(at)) {
                ++at;
            } else {
                start = start - at; // rewind this match. Upcoming increment puts me one past.
                start_of_match = start;
                at = 0;
            }
            if (target.size() == at) {
                auto distance = std::distance(beginning, start_of_match);
                std::cout << "There is a match " << distance << " from the start\n";
                return std::make_pair(start_of_match, distance);
            }
            ++start;
        }

        return std::make_pair(end, 0L);
    }

    static bool is_data_eq(const std::string& substr, auto a, auto b) {
        for (int i = 0; i < substr.length(); ++i) {
            if (*(a+i) != *(b+i)) {
                return false;
            }
        }
        return true;
    }
    
    void v2() const override {
        std::vector<char> data (seed.size());
        std::ranges::copy(seed, data.begin());

        // constants chosen based on vibes.
        constexpr int increment = 100'000;
        bool repeat_found = false;
        int repeat_size_wanted = 500;
        int step_size = 1;
        int first_rep_start;
        int first_rep_rep;
        while (!repeat_found) {
            auto goal = data.size() + increment;
            step_size = fill(data, static_cast<int>(goal), step_size);

            auto iter_at_start = data.begin()+static_cast<int>(data.size())-increment;
            auto [iter_at_repeat, _] = has_repeat(iter_at_start, data.end(), repeat_size_wanted);
            repeat_found = data.end() != iter_at_repeat;
            
            first_rep_start = std::distance(data.begin(), iter_at_start);
            first_rep_rep = std::distance(data.begin(), iter_at_repeat);
        }

         std::cout << "repeating?\n";
        for (int i = 0; i < repeat_size_wanted; ++i) { std::cout << data[first_rep_start+i]; } std::cout << "\n";
        for (int i = 0; i < repeat_size_wanted; ++i) { std::cout << data[first_rep_rep+i]; } std::cout << "\n";

        std::string repeatlet;
        for (int i = 0; i < pass_len; ++i) {
            repeatlet += data.at(i+first_rep_start);
        }

        std::ranges::for_each(data, [](char d){ std::cout << d; });
        std::cout << "\n";;

        std::cout << "repeatlet: " << repeatlet << "\n";
        auto start = data.begin() + first_rep_start;
        int n = 777;
        while (true) {
            // auto iter_and_dist = has_repeat(start, data.end(), pass_len);
            // start = iter_and_dist.first + iter_and_dist.second;
            // theorem: these are 777+n apart
            bool ok = is_data_eq(repeatlet, start, start+n);

            if (!ok) throw std::logic_error("NOK at " + std::to_string(n));
            
            n += 1;
            start = start + n;
        }
        
        //int goal = data.size() + 5'000'000;
        //step_size = fill(data, goal, step_size);
        
        std::string out;
        out.resize(pass_len);
        start = data.begin() + pass_start - 1;
        std::ranges::copy(start, start + pass_len, out.begin());

        std::ranges::for_each(data, [](char d){ std::cout << d; });
        std::cout << "\n";;
        std::cout << data.size() << "\n";
        
        reportSolution(out);
    }

    void parseBenchReset() override {

    }

    private:
    std::string seed;
    int pass_start = 0;
    int pass_len = 0;
    int64_t security = 100'000'000'000'000;
};

} // namespace

#undef DAY