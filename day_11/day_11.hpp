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

    // Given two ranges, create a third range, if applicable, for the overlap.
    // Adjusts itself and the other so that the intersection of the three ranges is none.
    // Range consolidate(Range& other) {
    //     int64_t start_overlap = std::max(lower, other.lower);
    //     int64_t end_overlap = std::min(upper, other.upper);
    //     int64_t overlap_mul = multiplicity + other.multiplicity;
    //     
    //     if (start_overlap > end_overlap) return empty();
    //
    //     if (lower == start_overlap) {
    //         lower = end_overlap + 1;
    //         other.upper = start_overlap - 1;
    //     } else { // other.lower == start_overlap
    //         other.lower = end_overlap + 1;
    //         upper = start_overlap - 1;
    //     }
    //
    //     kill_empty(); // broken.
    //     other.kill_empty();
    //
    //     return Range { start_overlap, end_overlap, overlap_mul };
    // }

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

    void find_reverse_answers(std::set<int64_t>& answers, const int64_t goal, const int program_idx, std::vector<std::set<int64_t>>& cache) const {
        if (program_idx < 0) { // 'is this value reachable when running 0 instructions?' -> yes, just set the ACC to it.
            answers.emplace(goal); // N.B. in practice this seems to be always unique,
            // but the brute-forcer is not performant enough for the full puzzle so i'm not going to optimize that and risk incorrectness.
            return;
        }

        if (cache.at(program_idx).contains(goal)) { // have the reverse calculations for this goal been done yet Y/N ?
            return;
        }

        // if not: go and calculate them.
        auto& ins = program.at(program_idx);
        std::set<int64_t> possible;
        ins.calculate_reverse(possible, goal);
        for (auto previous : possible) {
            cache.at(program_idx).emplace(previous);
            find_reverse_answers(answers, previous, program_idx-1, cache);
        }
    }

    int64_t brute_force_for(int64_t goal) const {
        std::cout << "BF FOR " << goal << "\n";
        std::set<int64_t> answers;

        // do the reverse thing
        std::vector<std::set<int64_t>> cache;
        cache.resize(program.size());
        find_reverse_answers(answers, goal, static_cast<int>(program.size()) - 1, cache);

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
            for (auto& v : m) {
                std::cout << v << ", ";
            }
            std::cout << "\n";
        }

        return static_cast<int64_t>(cache[0].size());
    }
    
    
    static void calc_ranges(const Instruction& ins, std::vector<Range>& in, std::vector<Range>& out) {
        out.clear();
        
        for (auto& r : in) {
            ins.calculate(r, out);
        }
        eliminate(out);
        consolidate(out);

        for (auto& r : out) {
            std::cout << r << "; ";
        }
        std::cout << "\n";
    }

    static void consolidate(std::vector<Range>& out) {
        bool changes_made;
        std::cout << "BEGIN CONSOLIDATE\n";
        do {
            changes_made = false;
            std::vector<Range> intermediate;

            std::cout << "\tstep:\n\t\t"; for (auto& r : out) { std::cout << r << "; "; } std::cout << "\n";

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
        std::cout << "END CONSOLIDATE\n";
        //
        // std::ranges::sort(out, [](auto& A, auto& B) -> bool {
        //     return A.lower < B.lower || (A.lower == B.lower && A.upper < B.upper);
        // });
        //
        // std::cout << "pre:\n";
        // for (auto& r : out) {
        //     std::cout << r << "; ";
        // }
        // std::cout << "\n";
        //
        // // select all multiplicities that fit this line.
        // auto get_mult = [&out](const int64_t value) -> int64_t {
        //     int64_t multiplicity = 0;
        //     for (auto & target : out) {
        //         if (target.lower > value) break; // pointless again, since sorted.
        //     
        //         if (target.contains(value)) {
        //             multiplicity += target.multiplicity;
        //         }
        //     }
        //     return multiplicity;
        // };
        //
        // // 100:105 ; 105:106 ; 105:110  106:109   -->  100, 104, 105, 106, 109, 110
        // auto find_next_lowest = [&out](const std::set<int64_t*>& used, int64_t line) {
        //     int64_t best = out.back().upper;
        //     int64_t* pick = nullptr;
        //
        //     for (auto & subject : out) {
        //         if (! used.contains(&subject.lower) && subject.lower >= line && subject.lower <= best) {
        //             best = subject.lower;
        //             pick = &subject.lower;
        //         }
        //
        //         if (! used.contains(&subject.upper) && subject.upper >= line && subject.upper <= best) {
        //             best = subject.upper;
        //             pick = &subject.upper;
        //         }
        //     }
        //
        //     return std::make_pair(best, pick);
        // };
        //
        // auto does_range_start_at = [&out](int64_t val) {
        //     return std::ranges::any_of(out, [val](auto& r) { return r.lower == val; });
        // };
        //
        // auto is_inf = [](int64_t v) { return v == MAX_INF || v == MIN_INF; };
        //
        // std::set<int64_t*> consumed;
        // int64_t line = out.at(0).lower;
        // consumed.emplace(& out.at(0).lower);
        // std::cout << "vals:\n";
        // while (line <= out.back().upper) {
        //     auto [next, pick] = find_next_lowest(consumed, line);
        //     consumed.emplace(pick); // [x1 -inf : 1030 ]; [x2 1031 : 1078 ]; [x1 1079 : +inf ]; 
        //
        //     int64_t upper;
        //     // does some range start at this number? Then we need to cut at -1.
        //     if (does_range_start_at(next)) {
        //         upper = is_inf(next) ? next : std::max(line, next-1);
        //     } else {
        //         upper = next;
        //     }
        //
        //     Range r_new = { line, upper, get_mult(upper) };
        //
        //     line = upper + 1; // todo: handle empty segments.
        //     std::cout << upper << " - ";
        //
        //     intermediate.emplace_back(r_new);
        // }
        // std::cout << "\n";
        //
        // out = std::move(intermediate);

        
        //     // find the next number after the line starting from 'at'.
        //     int64_t next_lowest = out.at(at).upper;
        //     for (int i = at + 1; i < out.size(); ++i) {
        //         auto& candidate = out.at(i);
        //
        //         if (candidate.lower == MIN_INF) continue;
        //         if (candidate.lower > next_lowest) break; // nothing coming up will beat it, since it's sorted lexicographically on 'lower' then 'upper'.
        //
        //         if (candidate.lower >= line && candidate.lower <= next_lowest) {
        //             next_lowest = candidate.lower;
        //         }
        //         if (candidate.upper >= line && candidate.upper <= next_lowest) {
        //             next_lowest = candidate.upper;
        //         }
        //     }
        //
        //     // check 'credits' for this lowest value.
        //     int credit = histo.at(next_lowest);
        //     int64_t range_end;
        //     if (credit == 1) { // this value is alone. The range must end here.
        //         range_end = next_lowest;
        //     } else { // there are more, range must end at N-1.
        //         range_end = std::max(line, next_lowest - 1);
        //         // 100:105 ; 105:106 ; 105:110  106:109   -->  100, 104, 105, 106, 109, 110
        //     }
        //
        //     Range r_new = { line, range_end, get_mult(range_end) };
        
            // // create a range with handling for unary size ranges.
            // Range r_new;
            // if (next_lowest == line || next_lowest == MAX_INF || next_lowest == MIN_INF) { // range of size 1, do not subtract.
            //     r_new = Range { line, next_lowest, 0 };
            // } else {
            //     r_new = Range { line,  next_lowest - 1, 0 };
            // }
        
            // select all multiplicities that fit this line.
            // for (int i = at; i < out.size(); ++i) {
            //     auto& target = out.at(i);
            //     if (target.lower > r_new.upper) break; // pointless again, since sorted.
            //     
            //     if (target.contains(r_new.upper)) {
            //         r_new.multiplicity += target.multiplicity;
            //     }
            // }
        
            // Can this one be consolidated into the most recently added entry?
            // Examples of this happening: [100 : 106] [105 : 110] -> [x1 100 : 104], [x2 105 : 105], [x2 106 : 106], [x1 107 : 110]: This could merge the inner two.
            // if (! intermediate.empty()) {
            //     auto& prev = intermediate.back();
            //     if (prev.upper == r_new.lower - 1 && prev.multiplicity == r_new.multiplicity) {
            //         // std::cout << "merge\n";
            //         prev.upper = r_new.upper;
            //         r_new.multiplicity = 0;
            //     }
            // }
            
        //     line = r_new.upper + 1;
        //     if (r_new.multiplicity > 0) { intermediate.emplace_back(r_new); } // happens in merges and in gaps of coverage by ranges.
        //
        //     // update 'at' to the first number past the point.
        //     for ( ; at < out.size(); ++at) {
        //         auto& target = out.at(at);
        //         if (target.upper >= line) break;
        //     }
        // }
        //
        // out = std::move(intermediate);
    }

    static void eliminate(std::vector<Range>& out) {
        std::erase_if(out, [](Range& r) { return r.is_empty(); });
    }

    void v2() const override {
        // if (brute_force_for(2394) != 2) std::cout << "FAIL\n";
        // if (brute_force_for(2395) != 2) std::cout << "FAIL\n";
        // if (brute_force_for(2379) != 4) std::cout << "FAIL\n";
        // if (brute_force_for(2382) != 4) std::cout << "FAIL\n";
        // if (brute_force_for(2391) != 4) std::cout << "FAIL\n";
        // if (brute_force_for(2393) != 4) std::cout << "FAIL\n";
        // if (brute_force_for(2383) != 8) std::cout << "FAIL\n";
        // if (brute_force_for(2390) != 8) std::cout << "FAIL\n";
        // if (brute_force_for(2378) != 2) std::cout << "FAIL\n";
        // if (brute_force_for(2377) != 2) std::cout << "FAIL\n";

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