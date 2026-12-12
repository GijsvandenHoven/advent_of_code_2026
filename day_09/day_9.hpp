#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>

#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 9

NAMESPACE_DEF(DAY) {

enum class TileType;
    
using CoordSet = std::set<std::pair<int,int>>;
using MetaPiece = std::map<std::pair<int,int>, TileType>; // locally valid solution meaning: at coordinate, use tiletype.
    
enum class TileType {
    V = 0,
    H,
    B,
    O,
    F,
    S,
    L,
    J
};

inline std::ostream& operator<<(std::ostream& os, const TileType t) {
    switch (t) {
        case TileType::V: os << "|"; break;
        case TileType::H: os << "-"; break;
        case TileType::F: os << "F"; break;
        case TileType::S: os << "7"; break;
        case TileType::L: os << "L"; break;
        case TileType::J: os << "J"; break;
        case TileType::O: os << "#"; break;
        case TileType::B: os << "."; break;

        default: throw std::logic_error("corrupted enum.");
    }

    return os;
}
    
struct Tile {
    TileType t;
    
    [[nodiscard]] int cost() const {
        switch (t) {
            case TileType::V: return 2;
            case TileType::H: return 3;
            case TileType::F: return 5;
            case TileType::S: return 7;
            case TileType::L: return 11;
            case TileType::J: return 13;

            default: return 0; 
        }
    }

    friend std::ostream& operator<<(std::ostream& os, const Tile& _) {
        os << _.t;
        return os;
    }
};
    
struct Grid {
    std::vector<Tile> data;
    size_t H = 0;
    size_t W = 0;

    Grid() { data.resize(4); std::fill(data.begin(), data.end(), Tile{TileType::O}); }
    explicit Grid(std::vector<std::vector<Tile>> raw) {
        H = raw.size();
        W = raw.empty() ? 0 : raw.at(0).size();

        data.resize((H+2)*(W+2));
        std::fill(data.begin(), data.begin() + static_cast<int>(W+2), Tile{ TileType::O });

        auto start = data.begin() + static_cast<int>(H+2);
        auto end = data.end() - static_cast<int>(W+2);

        int i = 0;
        while (start < end) {
            *start = Tile{TileType::O};
            ++start;
            start = std::copy(raw.at(i).begin(), raw.at(i).end(), start);
            *start = Tile{TileType::O};
            ++start;
            ++i;
        }
        std::fill(start, data.end(), Tile{ TileType::O });
    }

    [[nodiscard]] const Tile& get_t(int x, int y) const {
        return  data.at((y+1) * (W+2) + x + 1);
    }
    [[nodiscard]] Tile& get_t(int x, int y) {
        return  data.at((y+1) * (W+2) + x + 1);
    }

    [[nodiscard]] int get_cost_of_tile(int x, int y) const {
        return get_t(x,y).cost() * (1 + x * 1000 + y * 1);
    }

    [[nodiscard]] int64_t cost() const {
        int64_t total = 0;
        for (size_t y = 0; y < H; ++y) {
            for (size_t x = 0; x < W; ++x) {
                total += get_cost_of_tile(static_cast<int>(x), static_cast<int>(y));
            }
        }

        return total;
    }

    int deduce_tiles() {
        int gained = 0;

        for (size_t y = 0; y < H; ++y) {
            for (size_t x = 0; x < W; ++x) {
                gained += try_fill_in_tile(static_cast<int>(x), static_cast<int>(y));
            }
        }

        return gained;
    }

    [[nodiscard]] std::set<TileType> possible_in_spot(int x, int y) const {
        // inspect neighbors: two adjacent connectors pointing into self, or a corner _not_ connecting to self.
        TileType up = get_t(x, y-1).t;
        TileType down = get_t(x, y+1).t;
        TileType left = get_t(x-1, y).t;
        TileType right = get_t(x+1, y).t;

        std::set possible = { TileType::H, TileType::V, TileType::F, TileType::S, TileType::L, TileType::J };
        
        switch (up) {
            default: break;
            case TileType::F: case TileType::V: case TileType::S: // pointing into self.
                possible.erase(TileType::H); // so self must point up.
                possible.erase(TileType::F);
                possible.erase(TileType::S);
                break;
            case TileType::O: case TileType::H: case TileType::J: case TileType::L: // self may not point up.
                possible.erase(TileType::V);
                possible.erase(TileType::L);
                possible.erase(TileType::J);
                break;
        }
        switch (right) {
            default: break;
            case TileType::H: case TileType::J: case TileType::S: // pointing into self.
                possible.erase(TileType::V); // so self must point right.
                possible.erase(TileType::J);
                possible.erase(TileType::S);
                break;
            case TileType::O: case TileType::V: case TileType::F: case TileType::L: // self may not point right.
                possible.erase(TileType::H);
                possible.erase(TileType::F);
                possible.erase(TileType::L);
                break;
        }
        switch (down) {
            default: break;
            case TileType::J: case TileType::V: case TileType::L: // pointing into self.
                possible.erase(TileType::H); // so self must point down.
                possible.erase(TileType::L);
                possible.erase(TileType::J);
                break;
            case TileType::O: case TileType::H: case TileType::F: case TileType::S: // self may not point down.
                possible.erase(TileType::V);
                possible.erase(TileType::F);
                possible.erase(TileType::S);
                break;
        }
        switch (left) {
            default: break;
            case TileType::H: case TileType::F: case TileType::L: // pointing into self.
                possible.erase(TileType::V); // so self must point left.
                possible.erase(TileType::F);
                possible.erase(TileType::L);
                break;
            case TileType::O: case TileType::V: case TileType::J: case TileType::S: // self may not point left.
                possible.erase(TileType::H);
                possible.erase(TileType::S);
                possible.erase(TileType::J);
                break;
        }

        return possible;
    }

    bool try_fill_in_tile(int x, int y) {
        Tile& self = get_t(x, y);
        if (self.t != TileType::B) return false;

        auto possible = possible_in_spot(x, y);

        const bool can_fill_in = possible.size() == 1;
        if (can_fill_in) {
            self.t = *possible.begin();
        }

        return can_fill_in;
    }

    void backtrack_solve(const CoordSet::iterator point, const CoordSet::iterator end, MetaPiece& WIP, std::vector<MetaPiece>& out) {
        if (point == end) {
            out.emplace_back(WIP);
            return;
        }

        auto [x, y] = *point;
        auto& t = get_t(x,y);
        if (t.t != TileType::B) { // can't change what's here. Keep going.
            auto copy = point;
            ++copy;
            backtrack_solve(copy, end, WIP, out);
            return;
        }
        
        for (auto& possible : possible_in_spot(x, y)) {

            t.t = possible;
            WIP.emplace(*point, possible);

            auto copy = point;
            ++copy;
            backtrack_solve(copy, end, WIP, out);

            t.t = TileType::B;
            WIP.erase(*point);
        }
    }

    void create_cluster(CoordSet& out, std::pair<int,int> start) {
        if (! out.contains(start)) {
            // add self, queue up adding neighbours.
            out.emplace(start); // yes, do this first, so that the cluster includes the non-dot neighbours for later validity checking.
            if (get_t(start.first, start.second).t == TileType::B) {
                create_cluster(out, { start.first, start.second+1 });
                create_cluster(out, { start.first, start.second-1 });
                create_cluster(out, { start.first+1, start.second });
                create_cluster(out, { start.first-1, start.second });
            }
        }
    }

    void find_metapieces_for_cluster(std::vector<MetaPiece>& out, CoordSet& cluster) {
        MetaPiece M;
        backtrack_solve(cluster.begin(), cluster.end(), M, out);
    }
    
    void fill_in_brute_force() {
        // gather all the clusters of dots in need of solving.
        std::vector<CoordSet> coords;
        CoordSet assigned_to_cluster;

        for (size_t y = 0; y < H; ++y) {
            for (size_t x = 0; x < W; ++x) {
                auto coord = std::make_pair<int,int>(x, y);
                auto& T = get_t(coord.first, coord.second);
                if (T.t == TileType::B && ! assigned_to_cluster.contains(coord)) { // this has to become part of a cluster now.
                    std::cout << "add a cluster\n";
                    CoordSet cluster;
                    create_cluster(cluster, coord);
                    assigned_to_cluster.insert(cluster.begin(), cluster.end());
                    coords.emplace_back(std::move(cluster));
                }
            }
        }

        
        std::map<int, std::vector<MetaPiece>> metapieces; // locally valid solutions to the puzzle, mapped by index in coordsets.
        for (auto& set : coords) {
            std::vector<MetaPiece> local_solutions;
            find_metapieces_for_cluster(local_solutions, set);
            for (auto& sol : local_solutions) {
                // try to disqualify the metasolution.
                std::cout << ".";
            }
            std::cout << "\n";
        }
    }

    [[nodiscard]] bool is_tile_legal(int x, int y) const {
        const Tile& self = get_t(x, y);
        if (self.t == TileType::B) return false;
        if (self.t == TileType::O) return true;

        auto possible = possible_in_spot(x, y);

        const bool is_only_one = possible.size() == 1;
        bool is_equal = false;
        if (is_only_one) {
            is_equal = self.t == *possible.begin();
        } 

        return is_only_one && is_equal;
    }

    [[nodiscard]] bool is_grid_legal() const {
        bool legal = true;
        for (size_t y = 0; y < H; ++y) {
            for (size_t x = 0; x < W; ++x) {
                legal = legal && is_tile_legal(static_cast<int>(x),static_cast<int>(y));
            }
        }

        return true;
    }

    friend std::ostream& operator<<(std::ostream& os, const Grid& g) {
        int i = 0;
        for (auto iter = g.data.begin(); iter < g.data.end(); ++iter, ++i) {
            if (i > 0 && i % (g.W+2) == 0) os << "\n";

            os << *iter;
        }

        return os;
    }
};
    
CLASS_DEF(DAY) {
    public:
    DEFAULT_CTOR_DEF(DAY)

    void parse(std::ifstream &input) override {
        std::vector<std::vector<Tile>> raw;
        raw.emplace_back();
        while (input.peek() != EOF) {
            auto i = input.get();
            switch (i) {
                case '|': raw.back().emplace_back(TileType::V); break;
                case '-': raw.back().emplace_back(TileType::H); break;
                case 'F': raw.back().emplace_back(TileType::F); break;
                case '7': raw.back().emplace_back(TileType::S); break;
                case 'L': raw.back().emplace_back(TileType::L); break;
                case 'J': raw.back().emplace_back(TileType::J); break;
                case '#': raw.back().emplace_back(TileType::O); break;
                case '.': raw.back().emplace_back(TileType::B); break;
                case '\n': raw.emplace_back(); break;
                case EOF: break;

                default: throw std::logic_error("corrupted input.");
            }
        }

        g = Grid(raw);
    }

    static void deduce_all(Grid& g) {
        int gained = 0;
        do {
            // std::cout << g << "\n";
            gained = g.deduce_tiles();
        } while (gained > 0);
    } 

    void v1() const override {
        Grid g_copy = g;
        deduce_all(g_copy);
        
        reportSolution(g_copy.cost());
    }

    void v2() const override {
        Grid g_copy = g;
        deduce_all(g_copy);

        int x = 0;
        for (auto& t : g.data) {
            if (t.t == TileType::B) {
                x ++;
            }
        }

        // now do recursive backtracking.
        g_copy.fill_in_brute_force();
        std::cout << g_copy << "\n";
        
        reportSolution(g_copy.cost());
    }

    void parseBenchReset() override {
        // not needed, g is overwritten by parse.
    }

    private:
    Grid g;
};

} // namespace

#undef DAY