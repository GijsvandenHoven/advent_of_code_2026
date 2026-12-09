#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>
#include <utility>

#include "day_7.hpp"
#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 7

NAMESPACE_DEF(DAY) {

struct Direction;
using DirectionPtr = std::unique_ptr<Direction>;
using DirMap = std::map<std::string, std::vector<DirectionPtr>>;
    
struct Direction {
    virtual ~Direction() = default;
    Direction() = delete;
    explicit Direction(std::string id) : id(std::move(id)) {}

    [[nodiscard]] virtual bool references_label(const std::string& lbl) const = 0;
    [[nodiscard]] virtual std::pair<bool, std::pair<int,int>> try_deduce(const DirMap& ref, const std::map<std::string, std::pair<int,int>>& known) = 0;
    [[nodiscard]] virtual std::pair<int,int> get_location(const DirMap& ref) const = 0;
    [[nodiscard]] static std::pair<int, int> get_location(const std::vector<DirectionPtr>& multi, const DirMap& ref) {
        if (multi.empty()) throw std::logic_error("This is empty.");
        
        bool first = true;
        std::pair<int,int> truth;
        for (auto& entry : multi) {
            try {
                auto spot = entry->get_location(ref);
                if (first) {
                    first = false;
                    truth = spot;
                }

                if (truth != spot) {
                    throw std::logic_error(entry->id + " has conflicting locations.");
                }
            } catch (std::out_of_range&) {
                std::cout << "Caught something for " << entry->id << ", keep trying...\n";
            }
        }

        if (first) {
            throw std::out_of_range { "This has zero coordinates that can be resolved..." };
        }

        return truth;
    }
    virtual void print() const = 0;
    std::string id;

    static std::pair<int,int> parse_coords(const std::string& coords) {
        std::istringstream ss(coords);
        int x;
        int y;
        ss >> x; ss.get(); ss >> y;
        return std::make_pair(x, y);
    }

    static void everything_referencing_label(const std::string& label, const DirMap& all, std::vector<const Direction*>& out) {
        for (auto& kvp : all) {
            for (auto& dir : kvp.second) {
                if (dir->references_label(label)) {
                    std::cout << "lbl referenced by: "; dir->print(); std::cout << "\n";
                    out.emplace_back(dir.get());
                }
            }
        }
    }
};

struct AbsoluteDirection : Direction {
    AbsoluteDirection(const std::string& id, const std::string& coords) : Direction(id) {
        auto xy = parse_coords(coords);
        x = xy.first;
        y = xy.second;
    }

    void print() const override {
        std::cout << "At " << x << ", " << y << "\n";
    }

   [[nodiscard]] bool references_label(const std::string& lbl) const override {
        return id == lbl;
    }

    [[nodiscard]] std::pair<int,int> get_location(const DirMap& ref) const override {
        return std::make_pair(x,y);
    }

    [[nodiscard]] std::pair<bool, std::pair<int,int>> try_deduce(const DirMap& ref, const std::map<std::string, std::pair<int,int>>& known) override {
        return { true, {x,y} };
    }

    int x;
    int y;
};

struct BetweenDirection : Direction {
    BetweenDirection(const std::string& id, std::string first, std::string second) : Direction(id), left(std::move(first)), right(std::move(second)) {}

    [[nodiscard]] bool references_label(const std::string& lbl) const override {
        return id == lbl || left == lbl || right == lbl;
    }
    
    [[nodiscard]] std::pair<bool, std::pair<int,int>> try_deduce(const DirMap& ref, const std::map<std::string, std::pair<int,int>>& known) override {
        std::cout << "between direction deduction unsupported\n";
        return { false, {0,0} };
    }
    
    [[nodiscard]] std::pair<int,int> get_location(const DirMap& ref) const override {
        auto [ax, ay] = Direction::get_location(ref.at(left), ref);
        auto [bx, by] = Direction::get_location(ref.at(right), ref);

        auto sx = ax + bx;
        auto sy = ay + by;

        if (sx % 2 == 1 || sy % 2 == 1) throw std::logic_error("integer division, yo");
        
        return std::make_pair(sx/2,sy/2);
    }

    void print() const override {
        std::cout << "Between " << left << ", " << right << "\n";
    }
    
    std::string left;
    std::string right;
};

struct RelativeDirection : Direction {
    RelativeDirection(const std::string& id, const std::string& offset, std::string target) : Direction(id), target(std::move(target)) {
        auto xy = parse_coords(offset);
        x = xy.first;
        y = xy.second;
    }

    [[nodiscard]] bool references_label(const std::string& lbl) const override {
        return id == lbl || target == lbl;
    }

    [[nodiscard]] std::pair<bool, std::pair<int,int>> try_deduce(const DirMap& ref, const std::map<std::string, std::pair<int,int>>& known) override {

        if (known.contains(target)) {
            std::cout << id << " was trivially deducible.\n";
            auto coords = known.at(target);
            return {true, { coords.first + x, coords.second + y }};
        }
        
        std::vector<const Direction*> leads;
        everything_referencing_label(target, ref, leads);
        for (auto& lead : leads) {
            std::cout << lead->id << "is referencing " << target << " : "; lead->print(); std::cout << "\n";
            if (known.contains(lead->id)) { // known by substitution.
                auto coords = known.at(lead->id);
                return { true, {  } };
            }
        }
        
        return { false, {0,0} };
    }

    [[nodiscard]] std::pair<int,int> get_location(const DirMap& ref) const override {
        auto [rx, ry] = Direction::get_location(ref.at(target), ref);
        return std::make_pair(x+rx,y+ry);
    }

    void print() const override {
        std::cout << "Relative to " << target << ", " << x << ", " << y << "\n";
    }

    std::string target;
    int x;
    int y;
};

struct DirectionFactory {
    static DirectionPtr MakeDirection(const std::string& id, std::istringstream& data) {
        std::string token;
        std::vector<std::string> words;
        while (std::getline(data, token, ' ')) { words.emplace_back(token);  }
        
        if (words.front() != "is") throw std::logic_error("input data misaligned.");
        
        constexpr auto hasher = [](std::string_view s) {
            int result = 0;
            for (int i = 0; i < 4 && i < s.size(); ++i) {
                result |= static_cast<int>(s[i]) << (i * 8); // very cryptographically secure, never collides ever.
            }

            return result;
        };
        
        switch (hasher(words[1])) {
            case hasher("at"):
                return std::make_unique<AbsoluteDirection>(id, words[2]);
            case hasher("between"):
                return std::make_unique<BetweenDirection>(id, words[2], words[4]);
            default:
                switch (hasher(words[2])) {
                case hasher("from"):
                        return std::make_unique<RelativeDirection>(id, words[1], words[3]);
                default:
                        throw std::logic_error("Unknown data string.");
                }
        }
    }
};

struct Node {
    int x{};
    int y{};
    bool known = false;
    std::string id;

    Node() = delete;
    explicit Node(std::string s) : id(std::move(s)) {}
};
    
CLASS_DEF(DAY) {
    public:
    DEFAULT_CTOR_DEF(DAY)

    void parse(std::ifstream &input) override {
        std::string line;
        while (std::getline(input, line)) {
            std::string key;
            std::istringstream ss(line);
            std::getline(ss, key, ' ');

            auto direction = DirectionFactory::MakeDirection(key, ss);
            if (directions.contains(key)) {
                directions.at(key).emplace_back(std::move(direction));
            } else {
                directions[key].emplace_back(std::move(direction));
            }
        }

        // for (auto& kvp : directions) {
        //     std::cout << kvp.first << " : "; kvp.second->print();
        // }
    }

    void v1() const override {
        // thankfully there is only one shovel.
        auto [x, y] = directions.at("SHOVEL")[0]->get_location(directions);
        reportSolution(std::to_string(x) + "," + std::to_string(y));
    }

    std::pair<bool, std::pair<int,int>> try_deduce(const std::vector<DirectionPtr>& clues, std::map<std::string, std::pair<int,int>>& coords) const {
        bool success = false;
        std::pair<int,int> ans;
        for (auto& dp : clues) {
            auto r = dp->try_deduce(directions, coords);
            if (r.first) {
                ans = r.second;
                break;
            }
        }

        return std::make_pair(success, ans);
    }

    void v2() const override {
        // I don't think a DP is really necessary here, just brute force all trivial points I guess.
        std::map<std::string, std::pair<int,int>> coords;
        std::set<std::string> unknown;
        std::ranges::for_each(directions, [&](auto& kvp) {
            try {
                coords.emplace(kvp.first, Direction::get_location(kvp.second, directions));
            } catch (std::out_of_range&) { // this should really be std::optional, this is awful stuff. too bad!
                std::cout << "Caught out of range for " << kvp.first << ", not noted as a coordinate.\n";
            }
        });
        // for (auto& kvp : coords) {
        //     std::cout << kvp.first << ": " << kvp.second.first << " , " << kvp.second.second << "\n";
        // }

        std::cout << " There are " << directions.size() << " dirs, but " << coords.size() << " known spots\n";

        std::cout << "PROTOTYPE ZONE:\n";

        // create a graph by making an entry for every node, then assigning coordinates that are known.
        // 
        std::map<std::string, Node> graph;
        std::ranges::for_each(directions, [&](auto& kvp) {
            
        });
        
        // auto ans = try_deduce(directions.at("VFKWJ"), coords);
        // if (ans.first) {
        //     std::cout << "x: " << ans.second.first << ", " << ans.second.second << "\n";
        // } else std::cout << "nope.\n";
        
        reportSolution(0);
    }

    void parseBenchReset() override {
        directions.clear();
    }

    private:
    DirMap directions;
};

} // namespace

#undef DAY