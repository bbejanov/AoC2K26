
// io
#include <string>
#include <format>
#include <sstream>
#include <fstream>
#include <iostream>
#include <iomanip>

//
#include <utility>
#include <memory>
#include <algorithm>

// C
#include <cassert>
#include <cstring>
#include <cmath>

// containers
#include <vector>
#include <array>
#include <map>
#include <set>
#include <stack>

bool validate_input_(const std::string &line)
{
    return !line.empty();
}

bool debug = false;

using Name = std::string;
struct Location;
using Locations = std::map<Name, Location>;

struct Position
{
    unsigned X, Y;
    bool known;
    Position() : X(0), Y(0), known(false) {};
    Position(unsigned x, unsigned y) : X(x), Y(y), known(true) {};
    std::string str(void) const;
};

struct Instruction;

struct Location
{
    Name name;
    std::unique_ptr<Instruction> instruction;
    Position position;
    std::string str(size_t pad = 0) const;
    std::vector<std::unique_ptr<Instruction>> duplicate_instructions;
    void update_position(const Locations &);
};

struct Instruction
{
    // virtual ~Instruction(void) = default;
    virtual std::string str(void) const = 0;
    // virtual std::string str(void) const { return "unknown instruction"; }

    virtual std::vector<Name> depends(void) const = 0;
    virtual Position calculate_position(const Locations &) const = 0;
};

void Location::update_position(const Locations &locations)
{
    position = instruction->calculate_position(locations);
}

struct At : public Instruction
{
    unsigned X, Y;
    At(unsigned x, unsigned y) : X(x), Y(y) {};
    std::string str(void) const override
    {
        return std::format("at {},{}", X, Y);
    };

    std::vector<Name> depends(void) const override { return {}; }
    Position calculate_position(const Locations &) const override { return {X, Y}; }
};

struct From : public Instruction
{
    signed dX, dY;
    Name name;
    From(signed dx, signed dy, const char *n) : dX(dx), dY(dy), name(n) {};
    std::string str(void) const override
    {
        return std::format("{},{} from {}", dX, dY, name);
    };

    std::vector<Name> depends(void) const override { return {name}; }
    Position calculate_position(const Locations &locs) const override
    {
        const Position &p = locs.at(name).position;
        assert(p.known);
        return {p.X + dX, p.Y + dY};
    }
};

struct Between : public Instruction
{
    Name name1, name2;
    Between(const char *n1, const char *n2) : name1(n1), name2(n2) {};
    std::string str(void) const override
    {
        return std::format("between {} and {}", name1, name2);
    };
    std::vector<Name> depends(void) const override { return {name1, name2}; }
    Position calculate_position(const Locations &locs) const override
    {
        const Position &p1 = locs.at(name1).position;
        const Position &p2 = locs.at(name2).position;
        assert(p1.known && p2.known);
        Position pos{p1.X + p2.X, p1.Y + p2.Y};
        assert((pos.X % 2 == 0) && (pos.Y % 2 == 0));
        pos.X /= 2;
        pos.Y /= 2;
        return pos;
    }
};

std::string Location::str(size_t npad) const
{
    if (duplicate_instructions.empty())
    {
        return name + " is " + instruction->str() + ". " + position.str();
    }
    else
    {
        std::string ret = name + " is ";
        std::string pad = "";
        do
        {
            pad += ' ';
        } while (pad.length() < npad + ret.length());
        ret += instruction->str() + ". " + position.str();
        for (auto &inst : duplicate_instructions)
        {
            ret += "\n" + pad + inst->str();
        }
        return ret;
    }
};

std::string Position::str(void) const
{
    if (known)
        return std::format("Position: {},{}", X, Y);
    else
        return "Position: unknown";
}

std::unique_ptr<Instruction> parse_instruction(std::string inst_str)
{
    if (inst_str.starts_with("at"))
    {
        // parse At
        unsigned X, Y;
        int ret = std::sscanf(inst_str.c_str(), "at %u,%u", &X, &Y);
        if (ret != 2)
            goto failed_to_parse;

        return std::make_unique<At>(X, Y);
    }
    else if (inst_str.starts_with("between"))
    {
        // parse Between
        char b1[128], b2[128];
        if (2 != std::sscanf(inst_str.c_str(), "between %127s and %127s", b1, b2))
            goto failed_to_parse;
        return std::make_unique<Between>(b1, b2);
    }
    else
    {
        // parse From
        signed dX, dY;
        static char buffer[128];
        int ret = std::sscanf(inst_str.c_str(), "%d,%d from %127s", &dX, &dY, buffer);
        if (ret != 3)
            goto failed_to_parse;
        return std::make_unique<From>(dX, dY, buffer);
    }
failed_to_parse:
    {
        std::cerr << "Failed to parse instruction \"" << inst_str << "\"\n";
        exit(1);
    }
}

void compute_location(Locations &locations, const std::string name)
{
    Location *target = &locations[name];
    if (target->position.known)
        return;
    std::stack<Location *> S;
    S.push(target);
    do
    {
        Location *top = S.top();
        if (top->position.known)
        {
            S.pop();
            continue;
        }
        bool all_known = true;
        for (const Name &n : top->instruction->depends())
        {
            if (!locations.contains(n))
            {
                std::cerr << "ERROR: location not found: " << n << "\n"
                          << "  needed for " << top->str() << "\n";
                exit(1);
            }
            Location *dep = &locations.at(n);
            if (!dep->position.known)
            {
                S.push(dep);
                all_known = false;
            }
        }
        if (all_known)
        {
            top->update_position(locations);
            S.pop();
        }
    } while (!S.empty());
}

bool check_instruction(Instruction &instruction, const Locations &locations)
{
    auto dep_names = instruction.depends();
    return std::all_of(dep_names.begin(), dep_names.end(),
                       [&locations](const Name &name)
                       { return locations.contains(name); });
}

void rotate_instructions(Locations &locations)
{
    for (auto &nl : locations)
    {
        Location &loc = nl.second;
        assert(nl.first == loc.name);
        if (check_instruction(*loc.instruction, locations))
            continue;
        bool found = false;
        for (auto &ins : loc.duplicate_instructions)
        {
            if (check_instruction(*ins, locations))
            {
                std::swap(ins, loc.instruction);
                found = true;
                break;
            }
        }
        if (!found)
        {
            std::cerr << "Failed to find valid instruction for\n";
            std::cerr << "    " << loc.str() << "\n";
            // exit(1);
        }
    }
}

void trim_locations(Locations &locations)
{
    bool all_good;
    do
    {
        all_good = true;
        for (auto nl = locations.begin(); nl != locations.end();)
        {
            Location &loc = nl->second;
            if (check_instruction(*loc.instruction, locations))
            {
                ++nl;
                continue;
            }
            else
            {
                bool good = false;
                for (auto &instr : loc.duplicate_instructions)
                {
                    if (check_instruction(*instr, locations))
                    {
                        std::swap(loc.instruction, instr);
                        good = true;
                        break;
                    }
                }
                if (good)
                {
                    ++nl;
                    continue;
                }
                else
                {
                    if (debug)
                        std::cerr << "Drop " << loc.str(5) << "\n";
                    nl = locations.erase(nl);
                }
            }
        }
    } while (!all_good);
}

int main(int argc, char *argv[])
{
    std::vector<std::string> input_lines;
    debug = argc > 1;
    std::string fname = (debug) ? argv[1] : "input.txt";

    do
    {
        std::ifstream in(fname);
        if (in.is_open() == false)
        {
            std::cerr << "Failed to open input file " << fname << "\n";
            return 1;
        }
        while (!in.eof())
        {
            std::string line;
            std::getline(in, line);
            if (validate_input_(line))
                input_lines.push_back(line);
        }
        std::cout << "Lines read from " << fname << ": " << input_lines.size() << "\n";
    } while (false);

    // ###############################################################

    Locations locations;

    for (auto &line : input_lines)
    {
        auto pos = line.find_first_of(' ');
        assert(pos != std::string::npos);
        std::string name = line.substr(0, pos);
        auto pos2 = line.find_first_of(' ', pos + 1);
        assert((pos2 != std::string::npos) && (pos2 == pos + 3));
        assert(line.substr(pos + 1, 2) == "is");
        std::string inst_str = line.substr(pos2 + 1);
        if (!locations.contains(name))
        {
            // new location
            Location loc;
            loc.name = name;
            loc.instruction = parse_instruction(inst_str);
            locations[name] = std::move(loc);
        }
        else
        {
            // new instruction for known location
            if (debug)
                std::cerr << "Duplicate name " << name << "\n";
            Location &loc = locations[name];
            loc.duplicate_instructions.emplace_back(parse_instruction(inst_str));
        }
    }

    std::cout << "Read " << locations.size() << " locations from " << input_lines.size() << " lines.\n";

    // rotate_instructions(locations);
    trim_locations(locations);

    std::cout << "Kept " << locations.size() << " useful locations.\n";

    compute_location(locations, "SHOVEL");

    if (debug)
    {
        std::cerr << "\n";
        for (const auto &nl : locations)
        {
            const Location &loc = nl.second;
            assert(nl.first == loc.name);
            std::cerr << loc.str() << "\n";
        }
        std::cerr << "\n";
    }

    std::cout << locations["SHOVEL"].str() << "\n";

    // PART 2 ========================================================

    if (locations.contains("X"))
    {
        compute_location(locations, "X");
        std::cout << locations["X"].str() << "\n";
    }
    else
    {
        std::cout << "X is unknown.\n";
    }

    return 0;
}