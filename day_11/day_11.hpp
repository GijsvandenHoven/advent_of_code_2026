#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>

#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 11

NAMESPACE_DEF(DAY) {

enum class Condition {
    None,
    Greater,
    Lesser
};
    
struct Instruction {
    Instruction() = delete;
    explicit Instruction(const std::string& input) {
        X = 0;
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
            c = ss.get() == '>' ? Condition::Greater : Condition::Lesser;
            ss >> Y;
        } else {
            c = Condition::None;
            Y = 0;
        }
        
    }

    Condition c;
    bool add;
    int64_t X;
    int64_t Y;

    [[nodiscard]] int64_t perform(int64_t acc) const {
        const bool condition_ok = c == Condition::None || (c == Condition::Greater && acc > Y) || (c == Condition::Lesser && acc < Y);

        if (condition_ok) {
            acc = add ? acc + X : X - acc;
        }

        return acc;
    }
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