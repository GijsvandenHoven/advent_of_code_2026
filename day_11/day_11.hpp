#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>

#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 11

NAMESPACE_DEF(DAY) {

struct Instruction {
    Instruction() = delete;
    explicit Instruction(const std::string& input) {
        std::function<bool(int64_t)> condition = [](int64_t){ return true; };
        int64_t X = 0;
        int64_t Y = 0;
        bool add;
        std::istringstream ss(input);
        if (input[6] != 'a') {
            ss.seekg(6);
            ss >> X;
            ss.seekg(ss.tellg() + std::istringstream::pos_type(7));
            add = false;
            
        } else {
            ss.seekg(12);
            ss >> X;
            ss.get();
            add = true;
        }

        if (ss.peek() == 'i') { // there is a condition.
            ss.seekg(ss.tellg() + std::istringstream::pos_type(7));
            bool greater = ss.get() == '>';
            ss >> Y;

            if (greater) {
                condition = [Y](int64_t acc) -> int64_t { return acc > Y; };
            } else {
                condition = [Y](int64_t acc) -> int64_t { return acc < Y; };
            }
        }

        if (! add) {
            perform = [condition, X](int64_t acc) -> int64_t { return condition(acc) ? X - acc : acc; };
        } else {
            perform = [condition, X](int64_t acc) -> int64_t { return condition(acc) ? acc + X : acc; };
        }
    }
    
    std::function<int64_t(int64_t)> perform = [](int64_t) { return 0; };
};
    
CLASS_DEF(DAY) {
    public:
    DEFAULT_CTOR_DEF(DAY)

    void parse(std::ifstream &input) override {
        std::string line;
        while (std::getline(input, line)) {
            program.emplace_back(line);
        }
    }

    // the answer is not 2026.
    void v1() const override {
        int64_t acc = 2026;

        for (const auto& ins : program) {
            acc = ins.perform(acc);
        }
        
        reportSolution(acc);
    }

    void v2() const override {
        std::vector<int64_t> test_set = {
            2385,
            2384
        };

        for (auto acc : test_set) {
            for (const auto& ins : program) {
                acc = ins.perform(acc);
            }
            std::cout << acc << "\n";
        }
        
        reportSolution(0);
    }

    void parseBenchReset() override {
        program.clear();
    }

    private:
    std::vector<Instruction> program;
};

} // namespace

#undef DAY