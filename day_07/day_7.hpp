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

struct Node {
    int x{};
    int y{};
    bool known = false;
    std::string id;
    std::set<Node*> edges;

    Node() = delete;
    explicit Node(std::string s) : id(std::move(s)) {}
};
    
struct Direction {
    virtual ~Direction() = default;
    Direction() = delete;
    explicit Direction(std::string id) : id(std::move(id)) {}

    virtual void register_labels_as_nodes(std::map<std::string, Node>& graph) const { graph.emplace(id, Node(id)); }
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

    [[nodiscard]] std::pair<int,int> get_location(const DirMap& ref) const override {
        return std::make_pair(x,y);
    }

    int x;
    int y;
};

struct BetweenDirection : Direction {
    BetweenDirection(const std::string& id, std::string first, std::string second) : Direction(id), left(std::move(first)), right(std::move(second)) {}

    void register_labels_as_nodes(std::map<std::string, Node>& graph) const override {
        Direction::register_labels_as_nodes(graph);
        graph.emplace(left, Node(left));
        graph.emplace(right, Node(right));

        graph.at(id).edges.emplace(& graph.at(left));
        graph.at(left).edges.emplace(& graph.at(id));
        graph.at(id).edges.emplace(& graph.at(right));
        graph.at(right).edges.emplace(& graph.at(id));
        graph.at(right).edges.emplace(& graph.at(left));
        graph.at(left).edges.emplace(& graph.at(right));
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

    void register_labels_as_nodes(std::map<std::string, Node>& graph) const override {
        Direction::register_labels_as_nodes(graph);
        graph.emplace(target, Node(target));

        // sure hope this graph internals never change because we are just pointing into it :)
        graph.at(id).edges.emplace(& graph.at(target));
        graph.at(target).edges.emplace(& graph.at(id));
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
        
        for (auto& kvp : directions) {
            for (auto& direction : kvp.second) {
                direction->register_labels_as_nodes(graph_blueprint);
            } 
        }
    }

    void v1() const override {
        // thankfully there is only one shovel.
        auto [x, y] = directions.at("SHOVEL")[0]->get_location(directions);
        reportSolution(std::to_string(x) + "," + std::to_string(y));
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

        auto graph = graph_blueprint;
        // yes, my pointer shortcut hack now forces me to deal with them...
        for (auto& [k, v] : graph) {
            auto tmp = v.edges;
            v.edges.clear();
            for (auto& n : tmp) {
                v.edges.emplace(&graph.at(n->id));
            }
        }
        
        for (auto& [k, v] : graph) {
            if (coords.contains(k)) {
                auto [x, y] = coords.at(k);
                v.known = true;
                v.x = x;
                v.y = y;
            }
        }

        std::queue<std::pair<Node*, Node*>> work;
        std::map<Node*, Node*> seen;
        auto* s = &graph.at("X");
        work.emplace(s, nullptr);
        seen.emplace(s, nullptr);

        Node* first_known = nullptr;
        while (! work.empty()) {
            auto [c, parent] = work.front();
            work.pop();
            
            if (c->known) {
                first_known = c;
                break;
            }
            
            for (auto* con : c->edges) {
                if (! seen.contains(con)) {
                    seen.emplace(con, c);
                    work.emplace(con, c);
                }
            }
        }

        std::cout << first_known->id << " - ";
        Node* parent = seen.at(first_known);
        while (parent) {
            std::cout << parent->id << " - ";
            parent = seen.at(parent);
        }
        std::cout << "\n";

        {
            auto [x,y] = coords.at("SHPVF");
            std::cout << "SHPVF " << x << ", " << y << "\n";
        }
        {
            auto [x,y] = coords.at("FMCTS");
            std::cout << "FMCTS " << x << ", " << y << "\n";

            coords.emplace("FWDKD", coords.at("FMCTS"));
            auto& n = graph.at("FWDKD");
            n.known = true;
            auto [xx,yy] = coords.at("FWDKD");
            n.x = xx;
            n.y = yy;
        }
        
        reportSolution(0);
    }

    void parseBenchReset() override {
        directions.clear();
    }

    private:
    DirMap directions;
    std::map<std::string, Node> graph_blueprint;
};

} // namespace

#undef DAY