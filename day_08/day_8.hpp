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

    static int64_t pyra_size(const int64_t N) {
        return (N*(N+1)) / 2LL;
    }

    int64_t what_step_is_position(int64_t pos) const {
        // The growth of the string is a pyramid, with an offset for the seed size.
        const auto seedsize = static_cast<int64_t>(seed.size());
        if (pos < seed.size()) return 0; // This should not be possible though.

        int64_t in_growth_sequence = pos - seedsize;
        // find N such that (N+1) > in_grow_sequence for the following function: (X+1)*X / 2.  (Pyramid)
        // Then P(N) <= in_grow_sequence.
        // nchars = igs + 1...
        // x+1*x / 2 = nchars
        // x+1*x = 2nchars
        // x^2+x - 2nchars = 0
        // 1 - (4 * 1 * -2nc)
        // 1 - -8nc = 1 + 8nc
        // yeet the negative root. ans = (-1 + sqrt(1+8nc))/2
        // The answer to this is: how many full layers can be built with this number of chars?
        // We want to know that, because the next layer is what WE are in. So we should ask it for our number of chars - 1
        // This cancels out the conversion of index to n_chars, so we can ask it with index instead.
        // Lastly, add 1 to go to the step number this was produced from.
        auto N = 1 + static_cast<int64_t>((std::sqrt(8 * in_growth_sequence + 1) - 1) / 2);
        
        std::cout << "heuristic says " << N << ", because: ";
        auto bigp = pyra_size(N);
        auto smallp = pyra_size(N-1);
        if (in_growth_sequence >= bigp) {
            throw std::logic_error("Heuristic cooked, N too small.");
        }
        if (in_growth_sequence < smallp) {
            throw std::logic_error("Heuristc cooked, N too big.");
        }
        std::cout << (smallp-1) << " < " << in_growth_sequence << " < " << bigp << "\n";
        
        return N;
    }

    char solve_for_char(int64_t position, std::map<int64_t, char>& known) const {
        if (position < seed.size()) {
            return seed.at(position);
        }

        if (known.contains(position)) {
            return known.at(position);
        }
        // Need to know where the character came from, then solve for that position.

        // What step is this position?
        int64_t step_N = what_step_is_position(position);
        if (step_N <= 0) throw std::logic_error("step N should be positive.");
        // What is the offset within this step?
        // todo
        // Where must this character come from?
        // Solve for that char.

        int64_t previous_position = 0;
        char result = solve_for_char(previous_position, known);
        known.emplace(position, result);
        return result;
    }
    
    void v2() const override {
        // What step and offset are we actually in?
        int64_t position = security + pass_start;
        std::string solution;
        std::map<int64_t, char> known;
        for (int i = 0; i < pass_len; ++i) {
            // What is the index in the string of this character?
            int64_t this_char_p = position + i - 1;
            char ans = solve_for_char(this_char_p, known);
            solution +=ans;
        }

        
        //
        // // function mapping to step is a pyramid: 1,3,6,10,... N*(N+1)/2
        // // find N so that N*N+1/2 > position.
        // constexpr int64_t layers_before_answer = 14142135;
        // constexpr int64_t chars_before_my_step = layers_before_answer * (layers_before_answer+1) / 2;
        // static_assert((layers_before_answer * (layers_before_answer+1)) / 2 < security);
        // static_assert((layers_before_answer+1) * (layers_before_answer+2) / 2 > security + 1568 + 16); // hardcoded numbers based on puzzle input.
        //
        // int64_t real_offset = chars_before_my_step + static_cast<int64_t>(seed.size());
        // int64_t pass_beginning_in_step = (position - real_offset) - 1;
        //
        // // Walk backwards only through the 'arrows' of the example instead of brute force.
        // // The recursion needs to be able to handle splitting up across multiple steps.

        
        
        reportSolution(0);
    }

    void parseBenchReset() override {

    }

    private:
    std::string seed;
    int pass_start = 0;
    int pass_len = 0;
    static constexpr int64_t security = 0; //100'000'000'000'000;
};

} // namespace

#undef DAY