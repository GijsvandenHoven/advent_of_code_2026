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

    void check(size_t i) const {
        if (i >= size) throw std::logic_error("Accessing operand at index " + std::to_string(i) + " while size is " + std::to_string(size));
    }
    
    int& operator[](size_t i) {
        check(i); return accessor[i];
    }

    const int& operator[](size_t i) const {
        check(i); return accessor[i];
    }
};
    
struct Button {
    OperandAccessor operands;
    
    virtual ~Button() = default;
    Button() : operands(0) {}
    explicit Button(int a) : operands(1) { operands[0] = a; }
    Button(int a, int b) : operands(2) { operands[0] = a; operands[1] = b; }

    [[nodiscard]] int perform_safe(int input) const { int r = perform(input); return r > 9999 ? input : r; }
protected:
    [[nodiscard]] virtual int perform(int input) const = 0;
};

struct ConcatButton : Button {
    using Button::Button;

    [[nodiscard]] int perform(int input) const override { return 10*input + operands[0]; }
};

struct MulButton : Button {
    using Button::Button;

    [[nodiscard]] int perform(int input) const override { return input * operands[0]; }
};

struct DivButton : Button {
    using Button::Button;

    [[nodiscard]] int perform(int input) const override { return input / operands[0]; }
};

struct SubstituteButton : Button {
    using Button::Button;

    [[nodiscard]] int perform(int input) const override { // assumes single character replacing.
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

    [[nodiscard]] int perform(int input) const override {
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

    [[nodiscard]] int perform(int input) const override {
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

using Cache = std::map<std::pair<int, int>, std::set<int>>;
    
CLASS_DEF(DAY) {
    public:
    DEFAULT_CTOR_DEF(DAY)

    void parse(std::ifstream &input) override {
        while (! input.eof()) {
            char c = static_cast<char>(input.get());
            switch (c) {
                default: throw std::logic_error("Parser consumed char " + std::to_string(c) + " Which is not allowed.");
                case ' ': case EOF: continue;
                case '[':
                    std::string button_text;
                    while (input.peek() != ']') {
                        button_text += static_cast<char>(input.get());
                    }
                    input.get(); // consume ']'.

                    buttons.emplace_back(FeatureFactory::make(button_text));
                    break;
            }
        }
        // std::cout << "loaded " << buttons.size() << " buttons\n";
    }

    void get_n_opt(Cache& cache, std::set<int>& answer, int display = 0, int n_presses = 3) const {
        if (n_presses == 0) {
            return;
        }
        
        auto key = std::make_pair(display, n_presses);
        if (cache.contains(key)) {
            // std::cout << "CACHE HIT on " << key.first << " : " << key.second << "\n";
            answer = cache[key];
            return;
        }

        // unknown state. We must compute all possibilities from here.
        for (const auto & button : buttons) {
            int new_display = button->perform_safe(display);
            int new_n_presses = n_presses - 1;
            std::set<int> results = { new_display };

            get_n_opt(cache, results, new_display, new_n_presses);

            answer.merge(results);
        }

        cache[ {display, n_presses} ] = answer;
    }

    void v1() const override {
        Cache c;
        std::set<int> answer;
        get_n_opt(c, answer, 0, 3);

        int sum = 0;
        for (auto& v : answer) {
            sum += v;
        }

        // for (auto& [key, value] : c) {
        //     std::cout << key.first << ", " << key.second << " : (";
        //     for (auto& v : value) std::cout << v << " ";
        //     std::cout << ")\n";
        // }
        reportSolution(sum);
    }

    void get_total_opt(std::set<int>& all, int display = 0) const {
        
        if (all.contains(display)) {
            // std::cout << "already seen on " << display << "\n";
            return;
        }

        // unknown state. We must compute all possibilities from here.
        all.insert(display);
        for (const auto & button : buttons) {
            int new_display = button->perform_safe(display);
            get_total_opt(all, new_display);
        }
    }

    void v2() const override {
        std::set<int> all;
        get_total_opt(all);
        int64_t sum = 0;
        for (auto& v : all) {
            sum += v;
        }
        reportSolution(sum);
    }

    void parseBenchReset() override {
        buttons.clear();
    }

    private:
    std::vector<std::unique_ptr<Button>> buttons;
};

} // namespace

#undef DAY