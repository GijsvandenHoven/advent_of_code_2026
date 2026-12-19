#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>

#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 11

NAMESPACE_DEF(DAY) {

constexpr int64_t MIN_INF = -0xDE0B6B3A7640000;
constexpr int64_t MAX_INF = 0xDE0B6B3A7640000;
    
struct Range {
    int64_t lower = MIN_INF;
    int64_t upper = MAX_INF;

    int64_t multiplicity = 1;
    
    static Range empty() { return Range{0,0,0}; }

    private: void kill_empty() { if (lower > upper) *this = empty(); }
    public:  [[nodiscard]] bool is_empty() const { return multiplicity == 0; }

    // 'at' is inclusive on the lower range and exclusive on the upper range.
    Range split(int64_t at) {
        if (at < lower || at > upper) throw std::logic_error("Unecessary split.");
        
        Range left { lower, at, multiplicity };

        lower = at + 1;
        kill_empty();

        return left;
    }

    [[nodiscard]] bool contains(int64_t v) const {
        return (lower <= v) && (upper >= v);
    }

    [[nodiscard]] bool overlaps(const Range& other) const {
        int64_t start_overlap = std::max(lower, other.lower);
        int64_t end_overlap = std::min(upper, other.upper);

        return start_overlap <= end_overlap;
    }

    void consolidate(const Range& other, std::vector<Range>& out) const {
        int64_t start_overlap = std::max(lower, other.lower);
        int64_t end_overlap = std::min(upper, other.upper);
        int64_t overlap_mul = multiplicity + other.multiplicity;

        bool this_is_lower = lower < other.lower;
        bool this_is_upper = upper > other.upper;
        
        if (start_overlap > end_overlap) throw std::logic_error("Not overlapping. Use 'bool overlaps'.");

        // 105:105  105:106 -> [?x 105:104], [105:105], [106:106]
        Range r_lower { this_is_lower ? lower : other.lower,start_overlap - 1, this_is_lower ? multiplicity : other.multiplicity } ;
        Range r_middle { start_overlap, end_overlap, overlap_mul };
        Range r_upper { end_overlap + 1, this_is_upper ? upper : other.upper, this_is_upper ? multiplicity : other.multiplicity };

        if (r_lower.lower <= r_lower.upper) out.emplace_back(r_lower);
        out.emplace_back(r_middle);
        if (r_upper.lower <= r_upper.upper) out.emplace_back(r_upper);
    }
};

inline std::ostream& operator<<(std::ostream& os, const Range& r) {
    static const auto str = [](int64_t i) -> std::string { if (i == MIN_INF) { return "-inf"; } else if (i == MAX_INF) { return "+inf"; } else { return std::to_string(i); } };
    os << "[x" << r.multiplicity << " " << str(r.lower) << " : " << str(r.upper) << " ]";
    return os;
}
    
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
    }

    void unconditional_calc(const Range& r, std::vector<Range>& out) const {
        // just apply the offset to the r.
        auto r_c = r;
        if (r.lower == MIN_INF) {
            if (add) { r_c.lower = MIN_INF; } else { r_c.upper = MAX_INF; }
        } else {
            auto v = perform(r.lower);
            if (add) { r_c.lower = v; } else { r_c.upper = v; } 
        }
        if (r.upper == MAX_INF) {
            if (add) { r_c.upper = MAX_INF; } else { r_c.lower = MIN_INF; }
        } else {
            auto v = perform(r.upper);
            if (add)  { r_c.upper = v; } else { r_c.lower = v; }
        }

        out.emplace_back(r_c);
    }

    void calculate(const Range& r, std::vector<Range>& out) const {
        if (c == Condition::None) {
            unconditional_calc(r, out);
        } else {
            if ((r.lower >= Y && c == Condition::Lesser) || (r.upper <= Y && c == Condition::Greater)) { // false for whole range.
                out.emplace_back(r); // full NOP.
            } else if ((r.upper < Y && c == Condition::Lesser) || (r.lower > Y && c == Condition::Greater)) { // true for the whole range.
                unconditional_calc(r, out);
            } else {
                auto r_c_right = r; // Y+1 : r.upper
                auto r_c_left = r_c_right.split(Y); //  r.lower : Y

                if (c == Condition::Greater) {
                    unconditional_calc(r_c_right, out);
                    out.emplace_back(r_c_left); // NOP.
                } else {
                    r_c_right.lower -= 1; // Y : r.upper
                    r_c_left.upper -= 1; // r.lower : Y - 1;

                    unconditional_calc(r_c_left, out);
                    out.emplace_back(r_c_right);
                }
            }
        }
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
    
    static void calc_ranges(const Instruction& ins, std::vector<Range>& in, std::vector<Range>& out) {
        out.clear();
        
        for (auto& r : in) {
            ins.calculate(r, out);
        }
        eliminate(out);
        consolidate(out);
    }

    static void consolidate(std::vector<Range>& out) {
        bool changes_made;
        do {
            changes_made = false;
            std::vector<Range> intermediate;

            std::vector<bool> consumed;
            consumed.resize(out.size(), false);

            for (int i = 0; i < out.size(); ++i) {

                if (consumed.at(i)) continue;
                bool this_range_had_overlap = false;
                
                for (int j = i+1; j < out.size(); ++j) {

                    if (consumed.at(j)) continue;
                    
                    auto& A = out.at(i);
                    auto& B = out.at(j);

                    if (A.overlaps(B)) {
                        A.consolidate(B, intermediate);
                        
                        this_range_had_overlap = true;
                        // A technically redundant to mark but... I'm done with all these bugs!
                        consumed.at(i) = true;
                        consumed.at(j) = true;
                        break;
                    }
                }
                
                if (! this_range_had_overlap) {
                    intermediate.emplace_back(out.at(i)); // No delta, just copy it over.
                }
                
                changes_made = changes_made || this_range_had_overlap;
            }

            out = std::move(intermediate);
        } while (changes_made);
    }

    static void eliminate(std::vector<Range>& out) {
        std::erase_if(out, [](Range& r) { return r.is_empty(); });
    }

    void v2() const override {

        std::vector<std::vector<Range>> ranges_per_layer;
        ranges_per_layer.resize(program.size() + 1);
        ranges_per_layer.at(0).emplace_back();
        for (int i = 0; i < program.size(); ++i) {
            auto& prev_ranges = ranges_per_layer.at(i);
            auto& upcoming_ranges = ranges_per_layer.at(i+1);
            auto& ins = program.at(i);
            calc_ranges(ins, prev_ranges, upcoming_ranges);
        }

        auto& layer_with_answer = ranges_per_layer.back();
        // Find the layer with 2026 in it. There should be precisely one.
        int count = 0;
        int64_t ans;
        for (auto& r : layer_with_answer) {
            if (r.lower <= 2026 && r.upper >= 2026) {
                count++;
                ans = r.multiplicity;
            }
        }

        if (count != 1) throw std::logic_error("Multiple answers. (or zero...)");

        // 17742324580 == TOO LOW.
        // 196886279602930 == THANK GOD.
        reportSolution(ans);
    }

    void parseBenchReset() override {
        program.clear();
    }

    private:
    std::vector<Instruction> program;
};

} // namespace

#undef DAY