#pragma once

// This is where you would write your solution. You will probably not need a .cpp file.

#include <iostream>

#include "../util/Day.hpp"
#include "../util/macros.hpp"

#define DAY 9

NAMESPACE_DEF(DAY) {

enum class TileType;
    
using CoordSet = std::set<std::pair<int,int>>;
using MetaPiece = std::map<std::pair<int,int>, std::set<TileType>>;
    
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

    void backtrack_solve(const CoordSet::iterator point, const CoordSet::iterator end, MetaPiece& WIP, MetaPiece& out) {
        if (point == end) {
            for (auto& [coord, set] : WIP) {
                out[coord].insert(set.begin(), set.end());
            }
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
            WIP[*point].insert(possible);

            auto copy = point;
            ++copy;
            backtrack_solve(copy, end, WIP, out); 

            WIP.erase(*point);
            t.t = TileType::B;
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

    void find_metapieces_for_cluster(MetaPiece& all_options, const CoordSet& cluster) {
        MetaPiece M;
        backtrack_solve(cluster.begin(), cluster.end(), M, all_options);
    }

    void get_clusters_of_dots(std::vector<CoordSet>& coords) {
        CoordSet assigned_to_cluster;
        for (size_t y = 0; y < H; ++y) {
            for (size_t x = 0; x < W; ++x) {
                auto coord = std::make_pair<int,int>(x, y);
                auto& T = get_t(coord.first, coord.second);
                if (T.t == TileType::B && ! assigned_to_cluster.contains(coord)) { // this has to become part of a cluster now.
                    CoordSet cluster;
                    create_cluster(cluster, coord);
                    assigned_to_cluster.insert(cluster.begin(), cluster.end());
                    coords.emplace_back(std::move(cluster));
                }
            }
        }
    }

    void get_metapiece(MetaPiece& out, std::vector<CoordSet>& coords) {
        coords.clear();
        out.clear();
        get_clusters_of_dots(coords);
        
        for (const auto& cluster : coords) {
            find_metapieces_for_cluster(out, cluster);
        }
    }
    
    int fill_in_deduction() {
        // gather all the clusters of dots in need of solving.
        MetaPiece all_opts;
        std::vector<CoordSet> coords;
        get_metapiece(all_opts, coords);

        for (auto& coord : coords) {
            for (auto& [x, y] : coord) {
                if (all_opts.contains({x,y}) && all_opts.at({x,y}).size() > 1) {
                    eliminate_illegal_options_v2(all_opts, x, y);
                }
            }
        }
        
        int filled = 0;
        for (auto& [coord, opts] : all_opts) {
            if (opts.empty()) throw std::logic_error("!!! no solutions !!!");
            if (opts.size() == 1) {
                ++filled;
                get_t(coord.first, coord.second).t = *opts.begin();
            }
        }

        return filled;
    }

    void eliminate_illegal_options(MetaPiece& opts, int x, int y) { // if this was extended to use a walker, it would do a lot better.
        const Tile& left = get_t(x-1, y);
        const Tile& left_d = get_t(x-1, y+1);
        const Tile& left_u = get_t(x-1, y-1);
        const Tile& right = get_t(x+1, y);
        const Tile& right_d = get_t(x+1, y+1);
        const Tile& right_u = get_t(x+1, y-1);
        const Tile& up = get_t(x, y-1);
        const Tile& down = get_t(x, y+1);
        const Tile& self = get_t(x,y);

        // std::cout << left_u << up << right_u << "\n" << left << self << right << "\n" << left_d << down << right_d << "\n";
        // The third tile other than 'self' and the two checked does not even have to be '.'.
        // Even if it is already filled in, for sure it is not connecting with the erased option.
        if (right.t == TileType::S && right_d.t == TileType::J) {
            opts.at({x,y}).erase(TileType::F); // cannot be F, would force a loop.
        }
        if (right.t == TileType::J && right_u.t == TileType::S) {
            opts.at({x,y}).erase(TileType::L);
        }
        if (up.t == TileType::F && right_u.t == TileType::S) {
            opts.at({x,y}).erase(TileType::L);
        }
        if (up.t == TileType::S && left_u.t == TileType::F) {
            opts.at({x,y}).erase(TileType::J);
        }
        if (left.t == TileType::F && left_d.t == TileType::L) {
            opts.at({x,y}).erase(TileType::S);
        }
        if (left.t == TileType::L && left_u.t == TileType::F) {
            opts.at({x,y}).erase(TileType::J);
        }
        if (down.t == TileType::L && right_d.t == TileType::J) {
            opts.at({x,y}).erase(TileType::F);
        }
        if (down.t == TileType::J && left_d.t == TileType::L) {
            opts.at({x,y}).erase(TileType::S);
        }
    }
    
    struct Walker {
        std::pair<int,int> pos{};
        std::pair<int,int> prev{};

        [[nodiscard]] Walker next(TileType t) const {
            std::array<std::pair<int,int>, 2> opts;
            switch (t) {
                default: throw std::logic_error("Walker does't know what to do.");
                case TileType::F: opts.at(0) = {pos.first + 1, pos.second}; opts.at(1) = {pos.first, pos.second + 1}; break;
                case TileType::J: opts.at(0) = {pos.first - 1, pos.second}; opts.at(1) = {pos.first, pos.second - 1}; break;
                case TileType::L: opts.at(0) = {pos.first + 1, pos.second}; opts.at(1) = {pos.first, pos.second - 1}; break;
                case TileType::S: opts.at(0) = {pos.first - 1, pos.second}; opts.at(1) = {pos.first, pos.second + 1}; break;
                case TileType::H: opts.at(0) = {pos.first - 1, pos.second}; opts.at(1) = {pos.first + 1, pos.second}; break;
                case TileType::V: opts.at(0) = {pos.first, pos.second - 1}; opts.at(1) = {pos.first, pos.second + 1}; break;
            }

            if (opts.at(0) == prev) {
                return Walker{opts.at(1), pos};
            } else {
                return Walker(opts.at(0), pos);
            }
        }
    };

    void eliminate_illegal_options_v2(MetaPiece& opts, int x, int y) {
        const Tile& left = get_t(x-1, y);
        const Tile& right = get_t(x+1, y);
        const Tile& up = get_t(x, y-1);
        const Tile& down = get_t(x, y+1);
        Tile& self = get_t(x,y);

        auto& allowed = opts.at({x,y});

        auto walker_reachable = [&](int gx, int gy) -> bool {
            bool reached = false;
            // not at all efficient, any legal piece connects to the same point. We know there is only one connection point, too.
            // Too bad!
            for (auto& opt : allowed) {

                Walker w({x,y}, {x,y});
                auto w_n = w.next(opt);

                if (get_t(w_n.pos.first, w_n.pos.second).t == TileType::B) {
                    w.prev = w_n.pos;
                    w_n = w.next(opt); // this way is into a dot, which we don't want. Go the other way then.
                }

                if (get_t(w_n.pos.first, w_n.pos.second).t == TileType::B) { // if this is also a dot, this option is bullshit. Can't check anything yet.
                    continue;
                }

                reached = reached || is_blank_reachable_with_walker(w_n, gx, gy);
            }

            return reached;
        };

        if (self.t != TileType::B) return; // no point to do anything.

        if (up.t == TileType::B) { // I am dot and above is dot. Can I reach above with a walker from here? Then this piece may not point up.
            if (walker_reachable(x, y-1)) {
                allowed.erase(TileType::L);
                allowed.erase(TileType::J);
                allowed.erase(TileType::V);
            }
        }
        if (left.t == TileType::B) { // I am dot and left is dot. Can I reach left with a walker from here? Then this piece may not point left.
            if (walker_reachable(x-1, y)) {
                allowed.erase(TileType::S);
                allowed.erase(TileType::J);
                allowed.erase(TileType::H);
            }
        }
        if (right.t == TileType::B) { // I am dot and right is dot. Can I reach right with a walker from here? Then this piece may not point right.
            if (walker_reachable(x+1, y)) {
                allowed.erase(TileType::L);
                allowed.erase(TileType::F);
                allowed.erase(TileType::H);
            }
        }
        if (down.t == TileType::B) { // I am dot and down is dot. Can I reach down with a walker from here? Then this piece may not point down.
            if (walker_reachable(x, y+1)) {
                allowed.erase(TileType::F);
                allowed.erase(TileType::S);
                allowed.erase(TileType::V);
            }
        }
    }

    bool is_blank_reachable_with_walker(Walker w, int gx, int gy) {
        while (get_t(w.pos.first, w.pos.second).t != TileType::B) {
            w = w.next(get_t(w.pos.first, w.pos.second).t);
        }
        return w.pos.first == gx && w.pos.second == gy;
    }
    
    void fill_in_brute_force() {
        MetaPiece all_opts;
        std::vector<CoordSet> coords;
        get_metapiece(all_opts, coords);
        // int count_to_fill_in = static_cast<int>(all_opts.size());
        Walker w = {std::make_pair(0,0), std::make_pair(0,0)};
        CoordSet seen;

        std::cout << " goal is " << all_opts.size() << "\n";

        // // to aid in solving, implement a function that prints the path from a given coordinate w/ walker.
        // human_assistance_print_from_coord(7, 63);

        // walker_brute_force(all_opts, w, seen);
    }

    void human_assistance_print_from_coord(int x, int y) {
        const Tile& left = get_t(x-1, y);
        const Tile& left_d = get_t(x-1, y+1);
        const Tile& left_u = get_t(x-1, y-1);
        const Tile& right = get_t(x+1, y);
        const Tile& right_d = get_t(x+1, y+1);
        const Tile& right_u = get_t(x+1, y-1);
        const Tile& up = get_t(x, y-1);
        const Tile& down = get_t(x, y+1);
        const Tile& self = get_t(x,y);

        std::cout << left_u << up << right_u << "\n" << left << self << right << "\n" << left_d << down << right_d << "\n";

        if (self.t != TileType::B) throw std::logic_error("You screwed up the input.");
        CoordSet seen;
        seen.emplace(x,y);

        Walker w {{x,y}, {x,y}};
        if (left.t == TileType::H || left.t == TileType::F || left.t == TileType::L) {
            w.pos = {x-1, y};
        } else if (right.t == TileType::H || right.t == TileType::J || right.t == TileType::S) {
            w.pos = {x+1, y};
        } else if (up.t == TileType::V || up.t == TileType::F || up.t == TileType::S) {
            w.pos = {x, y-1};
        } else if (down.t == TileType::V || down.t == TileType::J || down.t == TileType::L) {
            w.pos = {x, y+1};
        } else throw std::logic_error("Nope.");

        while ((! seen.contains({w.pos})) && get_t(w.pos.first, w.pos.second).t != TileType::B) {
            seen.emplace(w.pos);
            w = w.next(get_t(w.pos.first, w.pos.second).t);
        }

        std::cout << y+1 << ":" << x+1 << " - " << w.pos.second+1 << ":" << w.pos.first+1 << "\n";

        // extra printage.
        x = w.pos.first;
        y = w.pos.second;

        const Tile& _left = get_t(x-1, y);
        const Tile& _left_d = get_t(x-1, y+1);
        const Tile& _left_u = get_t(x-1, y-1);
        const Tile& _right = get_t(x+1, y);
        const Tile& _right_d = get_t(x+1, y+1);
        const Tile& _right_u = get_t(x+1, y-1);
        const Tile& _up = get_t(x, y-1);
        const Tile& _down = get_t(x, y+1);
        const Tile& _self = get_t(x,y);

        std::cout << _left_u << _up << _right_u << "\n" << _left << _self << _right << "\n" << _left_d << _down << _right_d << "\n";
    }

    bool walker_brute_force(const MetaPiece& opts, const Walker w, CoordSet& seen, int solved = 0) {
        std::cout << solved << "\n";
        if (seen.contains(w.pos)) { // We made a cycle! unless we've filled in all the dots, that's a problem.
            return solved == opts.size();
        }
        
        seen.emplace(w.pos);
        auto& tile = get_t(w.pos.first, w.pos.second);

        
        auto w_n = w.next(tile.t);
        auto& tile_n = get_t(w_n.pos.first, w_n.pos.second);
        if (tile_n.t != TileType::B) {
            if (walker_brute_force(opts, w_n, seen, solved)) { // only thing to try is to just... walk this tile then.
                return true;
            }
        } else {
            for (auto& opt : opts.at({w_n.pos.first, w_n.pos.second})) {
                tile_n.t = opt;
                if (is_tile_legal(w_n.pos.first, w_n.pos.second, true)) {
                    int n_solved = solved + 1;
                    if (walker_brute_force(opts, w_n, seen, n_solved)) {
                        return true;
                    }
                }
                tile_n.t = TileType::B;
            }
        }
        
        seen.erase(w.pos);
        return false;
    }

    [[nodiscard]] bool is_tile_legal(int x, int y, bool permit_dot_neighbors = false) const {
        const Tile& self = get_t(x, y);
        if (self.t == TileType::B) return permit_dot_neighbors;
        if (self.t == TileType::O) return true;

        auto possible = possible_in_spot(x, y);

        const bool is_only_one = possible.size() == 1;
        bool is_equal = false;
        if (permit_dot_neighbors) {
            return possible.contains(self.t);
        }
        
        if (is_only_one) {
            is_equal = self.t == *possible.begin();
        } 

        return is_only_one && is_equal;
    }

    [[nodiscard]] bool is_grid_legal(bool allow_incomplete) const {
        bool legal = true;
        for (size_t y = 0; y < H; ++y) {
            for (size_t x = 0; x < W; ++x) {
                legal = legal && is_tile_legal(static_cast<int>(x),static_cast<int>(y), allow_incomplete);;
            }
        }

        return legal;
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

                default: throw std::logic_error("corrupted input." + std::to_string(i));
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

        // now do more compilcated deductions.
        while (g_copy.fill_in_deduction() ) { /*nothing*/ }

        // Now deploy a walker to fill it in with every possible option...
        g_copy.fill_in_brute_force();
        
        int x = 0;
        for (auto& t : g.data) {
            if (t.t == TileType::B) {
                x ++;
            }
        }
        
        std::cout << g_copy << "\n";
        //
        // std::cout << x << "\n";

        if (! g_copy.is_grid_legal(true)) throw std::logic_error("bro..");
        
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