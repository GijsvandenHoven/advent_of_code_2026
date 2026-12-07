#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>

#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 5

NAMESPACE_DEF(DAY) {

struct OperandAccessor {
    OperandAccessor() = delete;
    explicit OperandAccessor(int i) : size(i) {}
    
    int size;
    std::array<int, 2> accessor {};

    int& operator[](size_t i) {
        std::cout << "get " << i << ", has " << size << "\n"; 
        if (i >= size) throw std::logic_error("Accessing operand at index " + std::to_string(i) + " while size is " + std::to_string(size));

        return accessor[i];
    }
};
    
struct Button {
    OperandAccessor operands;
    
    virtual ~Button() = default;
    Button() : operands(0) {}
    explicit Button(int a) : operands(1) { operands[0] = a; }
    Button(int a, int b) : operands(2) { operands[0] = a; operands[1] = b; }
    
    virtual int perform(int input) = 0;
};

struct ConcatButton : Button {
    using Button::Button;

    int perform(int input) override { return (10*input) + operands[0]; }
};

struct MulButton : Button {
    using Button::Button;

    int perform(int input) override { return input * operands[0]; }
};

struct DivButton : Button {
    using Button::Button;

    int perform(int input) override { return input / operands[0]; }
};

struct SubstituteButton : Button {
    using Button::Button;

    int perform(int input) override { // assumes single character replacing.
        char target = std::to_string(operands[0])[0];
        char replacer = std::to_string(operands[1])[0];
        auto s = std::to_string(input);

        for (auto& cc : s) {
            if (cc == target) {
                cc = replacer;
            }
        }

        return std::stoi(s);
    }
};

struct OctalButton : Button {
    using Button::Button;

    int perform(int input) override {
        int out = 0;
        int mul = 1;
        while (input != 0) {
            int data = input & 0b111;
            out += mul * data;
            mul *= 10;
            input >>= 3;
        }

        return out;
    }
};

struct BackButton : Button {
    using Button::Button;

    int perform(int input) override {
        return input/10;
    }
};
    
struct FeatureFactory {
    static std::unique_ptr<Button> make(const std::string& in) {
        switch (in[0]) {
            case '*':
                return std::make_unique<MulButton>(std::stoi(in.substr(1)));
            case '/':
                return std::make_unique<DivButton>(std::stoi(in.substr(1)));
            case 'o':
                return std::make_unique<OctalButton>();
            case 'b':
                return std::make_unique<BackButton>();
            default: break;
        }

        std::istringstream ss(in);
        int digit_1;
        ss >> digit_1;
        if (ss.eof()) {
            return std::make_unique<ConcatButton>(digit_1);
        }
        ss.clear();
        while (ss.peek() != '>') {
            ss.get();
        }
        ss.get();
        int digit_2;
        ss >> digit_2;

        return std::make_unique<SubstituteButton>(digit_1, digit_2);
    }
};
    
CLASS_DEF(DAY) {
    public:
    DEFAULT_CTOR_DEF(DAY)

    void parse(std::ifstream &input) override {
        int result = FeatureFactory::make("1->8")->perform(101);

        std::cout << "result = " << result << "\n";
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
};

} // namespace

#undef DAY