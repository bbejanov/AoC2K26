#include <string>
#include <sstream>
#include <fstream>
#include <iostream>

#include <memory>
#include <utility>
#include <iomanip>

#include <vector>
#include <map>

#include <algorithm>
#include <format>

#include <cassert>

#include <type_traits>

bool debug = false;

using Name = std::string;

struct Location
{
    unsigned X, Y;
    bool known;
    Location() : X(0), Y(0), known(false) {};
    Location(unsigned x, unsigned y) : X(x), Y(y), known(true) {};
    Location &operator=(const Location &other)
    {
        X = other.X;
        Y = other.Y;
        known = other.known;
        return *this;
    }
    Location &assign(unsigned x, unsigned y)
    {
        X = x;
        Y = y;
        known = true;
        return *this;
    }
    bool operator==(const Location &other) const
    {
        return known && other.known && (X == other.X) && (Y == other.Y);
    }
    friend std::ostream &operator<<(std::ostream &o, const Location &loc)
    {
        if (loc.known)
        {
            return o << std::format("at {},{}", loc.X, loc.Y);
        }
        else
        {
            return o << "unknown";
        }
    }
};
using Locations = std::map<Name, Location>;

std::string parse_location(const char *str, Locations &locations)
{
    char nm[128];
    unsigned x, y;
    int ret = sscanf(str, "%127s is at %u,%u", nm, &x, &y);
    assert(ret == 3);
    std::string name{nm};
    locations.emplace(name, Location(x, y));
    return name;
}

struct From
{
    int dX, dY;
    Name from;
    From(int dx, int dy, const char *name) : dX(dx), dY(dy), from(name) {};
    From(int dx, int dy, const Name name) : dX(dx), dY(dy), from(name) {};
    bool operator==(const From &other) const
    {
        return dX == other.dX && dY == other.dY && from == other.from;
    };
    Location compute(const Location &L) const
    {
        return Location(L.X + dX, L.Y + dY);
    }
    friend std::ostream &operator<<(std::ostream &o, const From &F)
    {
        return o << std::format("{},{} from {}", F.dX, F.dY, F.from);
    }
};
using Froms = std::multimap<Name, From>;

std::string parse_from(const char *str, Froms &froms)
{
    char nm[128], from[128];
    int dx, dy;
    int ret = sscanf(str, "%127s is %d,%d from %127s", nm, &dx, &dy, from);
    assert(ret == 4);
    std::string name{nm};
    froms.emplace(name, From(dx, dy, from));
    return name;
}

struct BetweenBase
{
    Name one, two;
    // BetweenBase(const char *n1, const char *n2) : one(n1), two(n2) {};
    BetweenBase(const Name n1, const Name n2) : one(n1), two(n2) {};
    virtual ~BetweenBase() = default;
    virtual Location compute(const Location &L1, const Location &L2) const = 0;

    template <typename T,
              typename = typename std::enable_if<std::is_base_of<BetweenBase, T>::value>::type>
    friend std::ostream &operator<<(std::ostream &o, const T &B)
    {
        return o << std::format(T::format_str, B.one, B.two);
    }
};

struct Between : BetweenBase
{
    constexpr static const char format_str[] = "between {} and {}";
    Between(const Name n1, const Name n2) : BetweenBase(n1, n2) {}
    Location compute(const Location &L1, const Location &L2) const override
    {
        return Location((L1.X + L2.X) / 2, (L1.Y + L2.Y) / 2);
    }
    bool operator==(const Between &other) const
    {
        return (one == other.one && two == other.two) || (one == other.two && two == other.one);
    }
};
using Betweens = std::multimap<Name, Between>;

std::string parse_between(const char *str, Betweens &betweens)
{
    char nm[128], n1[128], n2[128];
    int ret = sscanf(str, "%127s is between %127s and %127s", nm, n1, n2);
    assert(ret == 3);
    std::string name{nm};
    betweens.emplace(name, Between(n1, n2));
    return name;
}

struct Symmetric : BetweenBase
{
    constexpr static char format_str[] = "symmetric to {} about {}";
    Symmetric(const Name n1, const Name n2) : BetweenBase(n1, n2) {}
    Location compute(const Location &EL, const Location &ML) const
    {
        return Location(2 * ML.X - EL.X, 2 * ML.Y - EL.Y);
    }
    bool operator==(const Symmetric &other) const
    {
        return one == other.one && two == other.two;
    }
};
using Symmetrics = std::multimap<Name, Symmetric>;

void read_instructions(std::istream &in, Locations &locations, Froms &froms, Betweens &betweens)
{
    std::string line;
    while (!in.eof())
    {
        std::getline(in, line);
        if (line.empty())
            continue;
        if (line.find("at") != std::string::npos)
        {
            parse_location(line.c_str(), locations);
        }
        else if (line.find("between") != std::string::npos)
        {
            parse_between(line.c_str(), betweens);
        }
        else if (line.find("from") != std::string::npos)
        {
            parse_from(line.c_str(), froms);
        }
        else
        {
            std::cerr << "Failed to parse line: " << line << "\n";
            exit(1);
        }
    }
}

void update_locations_from(bool &updated, Froms &froms, Locations &locations)
{
    for (auto it = froms.begin(); it != froms.end();)
    {
        const std::string &name = it->first;
        const From &F = it->second;
        if (locations.contains(F.from))
        {
            Location L = F.compute(locations.at(F.from));
            if (locations.contains(name))
            {
                if (L != locations.at(name))
                {
                    std::cerr << "Computed location `" << name << "` doesn't match: \n"
                              << "  stored:   " << locations.at(name) << "\n"
                              << "  computed: " << L << "\n"
                              << "  via: " << F << "\n";
                    exit(1);
                }
            }
            else
            {
                locations.emplace(name, L);
                updated = true;
            }
            it = froms.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

template <typename T,
          typename = typename std::enable_if<std::is_base_of<BetweenBase, T>::value>::type>
void update_locations_between(bool &updated, std::multimap<Name, T> &betweens, Locations &locations)
{
    for (auto it = betweens.begin(); it != betweens.end();)
    {
        const std::string &name = it->first;
        const T &B = it->second;
        if (locations.contains(B.one) && locations.contains(B.two))
        {
            const Location &L1 = locations.at(B.one);
            const Location &L2 = locations.at(B.two);
            Location L = B.compute(L1, L2);
            if (locations.contains(name))
            {
                if (L != locations.at(name))
                {
                    std::cerr << "Computed location `" << name << "` doesn't match: \n"
                              << "  stored:   " << locations.at(name) << "\n"
                              << "  computed: " << L << "\n"
                              << "  via: " << B << "\n";
                    exit(1);
                }
            }
            else
            {
                locations.emplace(name, L);
                updated = true;
            }
            it = betweens.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

void update_locations(Locations &locations, Froms &froms, Betweens &betweens, Symmetrics &symmetrics)
{
    if (debug)
        std::cerr << "\nupdate_locations iterations:\n";
    bool updated = false;
    do
    {
        updated = false;
        update_locations_from(updated, froms, locations);
        update_locations_between(updated, betweens, locations);
        update_locations_between(updated, symmetrics, locations);
        // if (debug)
        {
            std::cout << "    "
                      << locations.size() << " locations, "
                      << froms.size() << " froms, "
                      << betweens.size() << " betweens, "
                      << symmetrics.size() << " symmetrics. "
                      << "\n";
        }
    } while (updated);
    if (debug)
        std::cerr << "\n";
}

void enrich_instructions(Froms &froms, Betweens &betweens, Symmetrics &symmetrics)
{
    // each "A is X,Y from B" implies "B is -X,-Y from A"
    for (auto it = froms.begin(); it != froms.end(); ++it)
    {
        const Name &name = it->first;
        const From &F = it->second;
        From newF{-F.dX, -F.dY, name};
        bool found = false;
        auto [begin, end] = froms.equal_range(F.from);
        for (auto it = begin; it != end; ++it)
        {
            if (it->second == newF)
            {
                found = true;
                break;
            }
        }
        if (!found)
        {
            froms.emplace(F.from, newF);
        }
    }

    // each "A is between B and C"
    // implies "B is symmetric to C about A"
    // and  "C is symmetric to B about A"
    for (auto it = betweens.begin(); it != betweens.end(); ++it)
    {
        const Name &name = it->first;
        const Between &B = it->second;
        const Name n[2] = {B.one, B.two};
        Symmetric newS[2] = {{n[1], name}, {n[0], name}};
        for (int i = 0; i < 2; ++i)
        {
            bool found = false;
            auto [begin, end] = symmetrics.equal_range(n[i]);
            for (auto it = begin; it != end; ++it)
            {
                if (it->second == newS[i])
                {
                    found = true;
                    break;
                }
            }
            if (!found)
            {
                symmetrics.emplace(n[i], newS[i]);
            }
        }
    }

    // identify aliases, i.e. locations with identical instructions,
    // meaning that they occupy the same location
    // E.g., if we have "A is ..." and "B is ..." where the "..." are identical,
    // then we can add "A is 0,0 from B" and "B is 0,0 from A"

    std::multimap<Name, Name> aliases;
    for (auto &z : froms)
    {
        auto [name1, F1] = z;
        for (auto it = froms.upper_bound(name1); it != froms.end(); ++it)
        {
            auto [name2, F2] = *it;
            if ((F1 == F2) && (name1 != name2))
            {
                aliases.emplace(name1, name2);
            }
        }
    }
    for (auto &z : betweens)
    {
        auto [name1, B1] = z;
        for (auto it = betweens.upper_bound(name1); it != betweens.end(); ++it)
        {
            auto [name2, B2] = *it;
            if ((B1 == B2) && (name1 != name2))
            {
                aliases.emplace(name1, name2);
            }
        }
    }
    for (auto [name1, name2] : aliases)
    {
        froms.emplace(name1, From(0, 0, name2));
        froms.emplace(name2, From(0, 0, name1));
    }
}

void eliminate_aliases(Locations &locations, Froms &froms, Betweens &betweens)
{
    std::multimap<Name, Name> aliases;
    for (auto [name1, F1] : froms)
    {
        for (auto [name2, F2] : froms)
        {
            if ((name1 < name2) && (F1 == F2))
            {
                aliases.emplace(name1, name2);
            }
        }
    }
    for (auto [name1, B1] : betweens)
    {
        for (auto [name2, B2] : betweens)
        {
            if ((name1 < name2) && (B1 == B2))
            {
                aliases.emplace(name1, name2);
            }
        }
    }
    if (debug)
        std::cerr << "\nFound " << aliases.size() << " aliases.\n";

    bool updated = false;
    do
    {
        updated = false;
        for (auto [name1, name2] : aliases)
        {
            bool replaced = false;
            bool have_1 = locations.contains(name1);
            bool have_2 = locations.contains(name2);
            std::string repl, keep;
            if (have_1 && have_2)
            {
                continue;
            }
            else if (have_1)
            {
                keep = name1;
                repl = name2;
            }
            else
            {
                keep = name2;
                repl = name1;
            }

            for (auto it = froms.begin(); it != froms.end();)
            {
                if (it->first == repl)
                {
                    froms.emplace(keep, it->second);
                    it = froms.erase(it);
                    replaced = true;
                    continue;
                }
                else
                {
                    From &F = it->second;
                    if (F.from == repl)
                    {
                        F.from = keep;
                        replaced = true;
                    }
                    ++it;
                    continue;
                }
            }

            for (auto it = betweens.begin(); it != betweens.end();)
            {
                if (it->first == repl)
                {
                    betweens.emplace(keep, it->second);
                    it = betweens.erase(it);
                    replaced = true;
                    continue;
                }
                else
                {
                    Between &B = it->second;
                    if (B.one == repl)
                    {
                        B.one = keep;
                        replaced = true;
                    }
                    if (B.two == repl)
                    {
                        B.two = keep;
                        replaced = true;
                    }
                    ++it;
                    continue;
                }
            }
            if (replaced)
            {
                if (debug)
                    std::cerr << "    replacing " << repl << " with " << keep << "\n";
                updated = true;
            }
        }
    } while (updated);
}

template <class C>
std::ostream &print_container(std::ostream &o, const C &c, const std::string prefix = "")
{
    for (auto &it : c)
    {
        o << prefix << it.first << " is " << it.second << "\n";
    }
    return o;
}

void print_containers(std::ostream &o, const Locations &locations, const Froms &froms,
                      const Betweens &betweens, const Symmetrics &symmetrics)

{
    if (locations.empty() == false)
        print_container(o << "Locations: \n", locations, "    ");
    if (froms.empty() == false)
        print_container(o << "Froms: \n", froms, "    ");
    if (betweens.empty() == false)
        print_container(o << "Betweens: \n", betweens, "    ");
    if (symmetrics.empty() == false)
        print_container(o << "Symmetrics: \n", symmetrics, "    ");
}

int main(int argc, char *argv[])
{
    debug = argc > 1;
    std::string input_fname = argc > 1 ? argv[1] : "input.txt";

    Locations locations;
    Froms froms;
    Betweens betweens;
    Symmetrics symmetrics;

    {
        std::ifstream in(input_fname);
        assert(in.is_open());
        read_instructions(in, locations, froms, betweens);
    }

    std::cout << "Input file: " << input_fname << "\n    "
              << locations.size() << " locations, "
              << froms.size() << " froms, "
              << betweens.size() << " betweens, "
              << symmetrics.size() << " symmetrics. "
              << "\n";
    if (debug)
        print_containers(std::cerr, locations, froms, betweens, symmetrics);

    update_locations(locations, froms, betweens, symmetrics);
    std::cout << "After update_locations: \n    "
              << locations.size() << " locations, "
              << froms.size() << " froms, "
              << betweens.size() << " betweens, "
              << symmetrics.size() << " symmetrics. "
              << "\n";

    enrich_instructions(froms, betweens, symmetrics);
    std::cout << "\nAfter enrich_instructions: \n    "
              << locations.size() << " locations, "
              << froms.size() << " froms, "
              << betweens.size() << " betweens, "
              << symmetrics.size() << " symmetrics. "
              << "\n";

    eliminate_aliases(locations, froms, betweens);
    std::cout << "\nAfter eliminate_aliases: \n    "
              << locations.size() << " locations, "
              << froms.size() << " froms, "
              << betweens.size() << " betweens, "
              << symmetrics.size() << " symmetrics. "
              << "\n";
    if (debug)
        print_containers(std::cerr, locations, froms, betweens, symmetrics);

    // enrich_instructions(froms, betweens, symmetrics);
    // std::cout << "\nAfter enrich_instructions: \n    "
    //           << locations.size() << " locations, "
    //           << froms.size() << " froms, "
    //           << betweens.size() << " betweens, "
    //           << symmetrics.size() << " symmetrics. "
    //           << "\n";
    // if (debug)
    //     print_containers(std::cerr, locations, froms, betweens, symmetrics);

    update_locations(locations, froms, betweens, symmetrics);
    std::cout << "After update_locations: \n    "
              << locations.size() << " locations, "
              << froms.size() << " froms, "
              << betweens.size() << " betweens, "
              << symmetrics.size() << " symmetrics. "
              << "\n";

    if (debug)
        print_containers(std::cerr, locations, froms, betweens, symmetrics);

    std::cout << "\n";
    std::cout << "SHOVEL is at " << locations["SHOVEL"] << "\n";
    std::cout << "X is at " << locations["X"] << "\n";

    return 0;
}
