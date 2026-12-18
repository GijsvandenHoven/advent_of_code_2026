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

    [[nodiscard]] int64_t calculate_reverse_no_cond(int64_t Z) const {
        // A + X = Z -> Z - X = A
        // X - A = Z -> -A = Z - X -> A = X - Z 
        return add ? (Z - X) : (X - Z);
    }

    void calculate_reverse(std::set<int64_t>& possible, int64_t outcome) const {
        auto pre = possible.size();
        int64_t candidate = calculate_reverse_no_cond(outcome);
        if (c == Condition::None) { // just translate it.
            possible.emplace(candidate);
        } else {
            auto is_condition_true = [this](int64_t v) {
                return (c == Condition::Lesser && v < Y) || (c == Condition::Greater && v > Y);
            };
            
            // The outcome is possible by no-op if the condition would not trigger on it.
            if (! is_condition_true(outcome)) {
                possible.emplace(outcome);
            } 
            // The outcome is possible by op if the acc would trigger on it.
            if (is_condition_true(candidate)) {
                possible.emplace(candidate);
            }
        }

        auto after = possible.size();
        // std::cout << "INS: " << (!add ? std::to_string(X) + " - acc" : "acc + " + std::to_string(X)) << " added: " << (after - pre) << " items\n";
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

    int64_t execute_program(int64_t acc) const {
        for (const auto& ins : program) {
            acc = ins.perform(acc);
        }

        return acc;
    }
    
    void v1() const override {
        int64_t acc = 2026;

        acc = execute_program(acc);
        
        reportSolution(acc);
    }

    void find_reverse_answers(std::vector<int64_t>& answers, const int64_t goal, const int program_idx, const int stop_idx, std::vector<std::set<int64_t>>& cache) const {
        if (program_idx < stop_idx) { // 'is this value reachable when running 0 instructions?' -> yes, just set the ACC to it.
            answers.emplace_back(goal);
            return;
        }
        // else if (program_idx > 64 && !answers.empty()) {
        //     std::cout << "write...\n";
        //     std::ofstream out;
        //     out.open("data.txt");
        //     for (auto& i : answers) {
        //         out << i << ", ";
        //     }
        //     out.close();
        //     exit(-1);
        // }

        if (cache.at(program_idx).contains(goal)) { // have the reverse calculations for this goal been done yet Y/N ?
            return;
        }

        // if not: go and calculate them.
        auto& ins = program.at(program_idx);
        std::set<int64_t> possible;
        ins.calculate_reverse(possible, goal);
        for (auto previous : possible) {
            cache.at(program_idx).emplace(previous);
            find_reverse_answers(answers, previous, program_idx-1, stop_idx, cache);
        }
    }

    void v2() const override {
        std::vector<int64_t> answers;
        constexpr int64_t goal = 2026;
        constexpr int split = 96;

        // do the reverse thing
        std::vector<std::set<int64_t>> cache;
        cache.resize(program.size());
        find_reverse_answers(answers, goal, static_cast<int>(program.size()) - 1, split, cache);
        std::cout << "Step 1 done, " << answers.size() << " numbers.";
        auto uniq = std::set<int64_t>(answers.begin(), answers.end());
        answers = std::vector<int64_t>(uniq.begin(), uniq.end());
        std::cout << " " << uniq.size() << " unique.\n";

        std::set<int64_t> final;
# pragma omp parallel for default(none) shared(std::cout, final, answers, cache)
        for (int i = 0; i < answers.size(); ++i) {
            std::vector<int64_t> results;
            find_reverse_answers(results, answers.at(i), split - 1, 0, cache); // race conditions on cache can lead to double work, this is fine. std::set will fix it.

#pragma omp critical
            {
                if (i % 100 == 0) std::cout << i << " / " << answers.size() << "\n";
                final.insert(results.begin(), results.end());
            }
        }

        std::cout << "Verifying\n";
        answers = std::vector<int64_t>(final.begin(), final.end());
        // verification
        for (auto v : answers) {
            int64_t ans = execute_program(v);
            if (ans != goal) {
                throw std::logic_error("Verification failure, backwards calculation produces incorrect answers.");
            }
            // std::cout << "A: " << v << "\n";
        }

        int i = 0;
        std::cout << "CACHE\n";
        for (auto& m : cache) {
            std::cout << i++ << " (" << m.size() << "): ";
            // for (auto& v : m) {
            //     std::cout << v << ", ";
            // }
            std::cout << "\n";
        }
        
        reportSolution(answers.size());
    }

    void parseBenchReset() override {
        program.clear();
    }

    private:
    std::vector<Instruction> program;
};

} // namespace

#undef DAY