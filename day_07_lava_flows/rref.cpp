// use rref to attempt to solve under-determined system

#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <format>

#include <utility>
#include <memory>

#include <cassert>

#include <map>
#include <vector>

#include <algorithm>

bool debug = false;
std::string input_fname = "input.txt";

void read_input(const std::string &fname);
void parse_instruction(const std::string &line);

using Name = std::string;
using Index = unsigned; // or size_t or int or ?
using Float = float;    // or double?
constexpr Float EPS = 10 * __FLT_EPSILON__;

inline Float maybe_zero(Float val) { return std::abs(val) < EPS ? Float(0) : val; }

struct Variables
{
    std::vector<Name> vars;
    std::map<Name, Index> var_index;

    auto size(void) const { return vars.size(); }
    Index at(const Name &&var) const { return var_index.at(var); }
    Index at(const Name &var) const { return var_index.at(var); }
    Name at(const Index ind) const { return vars.at(ind); }
    Index new_var(const Name var);
    void self_check(void) const
    {
        assert(vars.size() == var_index.size());
        for (size_t i = 0; i < vars.size(); ++i)
            assert(i == var_index.at(vars[i]));
    }
};

struct Equation
{
    //    std::map<Index, Name> vars;
    std::map<Index, Float> coeffs;
    // allow for multiple right-hand-sides, so we can solve them all in one go
    std::vector<Float> rhs;

    auto nvars(void) const { return coeffs.size(); }
    auto nrhs(void) const { return rhs.size(); }

    Equation &normalize(void);
    Equation &operator*=(Float val);
    Equation &operator/=(Float val);
    Equation &operator+=(const Equation &other);
    Equation &operator-=(const Equation &other);
    Equation operator*(Float val);
    Equation operator/(Float val);
    Equation operator+(const Equation &other) const;
    Equation operator-(const Equation &other) const;
};
std::ostream &operator<<(std::ostream &out, const Equation &eqn);
Equation make_equation(const std::vector<Name> &vars, std::vector<Float> coeffs, std::vector<Float> rhs);

Variables variables;
std::vector<Equation> equations;
std::map<Name, Equation> pivot_eqn;

void easy_pivots(void);
void forward_elimination(void);

void print_equations(std::ostream &os = std::cout)
{
    os << "Equations: \n";
    for (auto eq : equations)
        os << "  " << eq << "\n";
    os << "\n";
}

void print_pivots(std::ostream &os = std::cout)
{
    os << "Pivots: \n";
    for (auto it : pivot_eqn)
        os << "  " << it.first << ": " << it.second << "\n";
    os << "\n";
}

int main(int argc, char *argv[])
{
    if (argc > 1)
    {
        debug = argc > 1;
        input_fname = std::string(argv[1]);
    }
    read_input(input_fname);
    std::cout << "  " << equations.size() << " equations\n";
    std::cout << "  " << variables.size() << " variables\n";
    variables.self_check();
    if (debug)
    {
        print_equations(std::cerr);
    }

    /*
    easy_pivots();
    if (debug)
    {
        std::cerr << "After easy_pivots(): \n";
        print_pivots(std::cerr);
        print_equations(std::cerr);
    }
    */

    forward_elimination();
    if (debug)
    {
        std::cerr << "After forward_elimination(): \n";
        print_pivots(std::cerr);
        print_equations(std::cerr);
    }

    if (pivot_eqn.contains("SHOVEL"))
        std::cout << "SHOVEL: " << pivot_eqn.at("SHOVEL") << "\n";

    if (pivot_eqn.contains("X"))
        std::cout << "X: " << pivot_eqn.at("X") << "\n";

    return 0;
}

// --------------------------------------------------------------------------

void read_input(const std::string &fname)
{
    size_t nlines = 0;
    std::ifstream input(fname);
    if (input.is_open() == false)
    {
        std::cerr << "Failed to read input file: " << fname << "\n";
        exit(1);
    }
    while (input.eof() == false)
    {
        std::string line;
        std::getline(input, line);
        if (line.empty())
        {
            continue;
        }
        nlines++;
        parse_instruction(line);
    }
    input.close();
    std::cout << "Read " << nlines << "non-empty lines from " << fname << "\n";
}

void parse_instruction(const std::string &line)
{
    if (line.find("at") != std::string::npos)
    {
        char name[128];
        float vals[2];
        auto ret = sscanf(line.c_str(), "%127s is at %f,%f", name, vals, vals + 1);
        assert(ret == 3);
        auto eqn = make_equation({name}, {1}, {vals[0], vals[1]});
        equations.push_back(eqn);
        return;
    }
    if (line.find("from") != std::string::npos)
    {
        char name1[128], name2[128];
        float vals[2];
        auto ret = sscanf(line.c_str(), "%127s is %f,%f from %127s", name1, vals, vals + 1, name2);
        assert(ret == 4);
        auto eqn = make_equation({name1, name2}, {1, -1}, {vals[0], vals[1]});
        equations.push_back(eqn);
        return;
    }
    if (line.find("between") != std::string::npos)
    {
        char name1[128], name2[128], name3[128];
        auto ret = sscanf(line.c_str(), "%127s is between %127s and %127s", name1, name2, name3);
        assert(ret == 3);
        auto eqn = make_equation({name1, name2, name3}, {2, -1, -1}, {0, 0});
        equations.push_back(eqn);
        return;
    }
    std::cout << "Failed to parse input line: " << line << "\n";
    exit(2);
}

Equation make_equation(const std::vector<Name> &vars, std::vector<Float> coeffs, std::vector<Float> rhs)
{
    auto nvars = vars.size();
    assert(nvars == coeffs.size());
    assert(rhs.size() == 2);
    std::map<Index, Float> A;
    for (unsigned i = 0; i < vars.size(); ++i)
    {
        auto &v = vars.at(i);
        auto coeff = coeffs.at(i);
        auto ind = variables.new_var(v);
        auto [pos, success] = A.emplace(ind, coeff);
        assert(success);
    }
    return Equation(A, rhs);
}

Index Variables::new_var(const Name var)
{
    auto iter = var_index.find(var);
    if (iter == var_index.end())
    {
        vars.push_back(var);
        auto [pos, success] = var_index.emplace(var, vars.size() - 1);
        assert(success);
        return pos->second;
    }
    else
    {
        return iter->second;
    }
}

template <class C>
std::ostream &print_map(std::ostream &o, const C &c, const std::string prefix = "")
{
    for (auto &it : c)
        o << prefix << it.first << " is " << it.second << "\n";
    return o;
}

template <class C>
std::ostream &print_vector(std::ostream &o, const C &c, const std::string prefix = "")
{
    if (c.empty())
        return o << prefix << "{}";
    auto it = c.begin();
    o << prefix << "{" << *it;
    while (++it != c.end())
        o << "," << *it;
    return o << "}";
}

std::ostream &operator<<(std::ostream &out, const Equation &eqn)
{
    auto it = eqn.coeffs.begin();
    if (it == eqn.coeffs.end()) // empty
        return print_vector(out, eqn.rhs, "0 = ");
    auto print_term = [&out](auto it, bool first = false)
    {
        auto [ind, val] = *it;
        if (!first)
            out << ((val < 0) ? " " : " +");
        if (val != 1.0)
            out << val;
        out << variables.at(ind);
    };
    print_term(it, true);
    while (++it != eqn.coeffs.end())
    {
        print_term(it);
    }
    return print_vector(out, eqn.rhs, " = ");
}

// ----------------------------------------------------------------------------

Equation &Equation::normalize(void)
{
    auto it = coeffs.begin();
    while (it != coeffs.end())
    {
        auto &val = it->second;
        if (std::abs(val) < EPS)
            it = coeffs.erase(it);
        else
            ++it;
    }
    if (coeffs.size() == 1)
    {
        auto &val = coeffs.begin()->second;
        for (size_t i = 0; i < rhs.size(); ++i)
        {
            rhs[i] = maybe_zero(rhs[i] / val);
        }
        val = 1;
    }
    return *this;
}

Equation &Equation::operator/=(Float val)
{
    return this->operator*=(1.0 / val);
}

Equation &Equation::operator*=(Float val)
{
    for (auto &[ind, coeff] : coeffs)
        coeff = maybe_zero(coeff * val);
    for (auto &b : rhs)
        b = maybe_zero(b * val);
    return *this;
}

Equation &Equation::operator-=(const Equation &other)
{
    for (auto [ind, val] : other.coeffs)
    {
        Float C = (coeffs.contains(ind)) ? coeffs.at(ind) : 0.0;
        coeffs[ind] = maybe_zero(C - val);
    }
    assert(nrhs() == other.nrhs());
    for (size_t i = 0; i < other.nrhs(); ++i)
    {
        rhs[i] = maybe_zero(rhs.at(i) - other.rhs.at(i));
    }
    return *this;
}

Equation &Equation::operator+=(const Equation &other)
{
    for (auto [ind, val] : other.coeffs)
    {
        Float C = (coeffs.contains(ind)) ? coeffs.at(ind) : 0.0;
        coeffs[ind] = maybe_zero(C + val);
    }
    assert(nrhs() == other.nrhs());
    for (size_t i = 0; i < other.nrhs(); ++i)
    {
        rhs[i] = maybe_zero(rhs.at(i) + other.rhs.at(i));
    }
    return *this;
}

Equation Equation::operator-(const Equation &other) const
{
    Equation ans(*this);
    ans -= other;
    return ans;
}

Equation Equation::operator+(const Equation &other) const
{
    Equation ans(*this);
    ans += other;
    return ans;
}

void easy_pivots(void)
{
    for (auto it = equations.begin(); it != equations.end();)
    {
        it->normalize();
        if (it->nvars() == 1)
        {
            auto [ind, coeff] = *(it->coeffs.begin());
            if (coeff != 1.0)
            {
                *it /= coeff;
            }
            const auto &var = variables.at(ind);
            auto [pos, success] = pivot_eqn.emplace(var, std::move(*it));
            if (success)
            {
                it = equations.erase(it);
                continue;
            }
        }
        ++it;
    }
}

bool do_eliminate(Equation &eqn, const Equation &pivot, Index eliminate_index)
{
    assert(pivot.coeffs.at(eliminate_index) == 1.0);
    if (eqn.coeffs.contains(eliminate_index))
    {
        eqn /= eqn.coeffs.at(eliminate_index);
        eqn -= pivot;
        eqn.normalize();
        return true;
    }
    else
    {
        return false;
    }
}

void forward_elimination(void)
{
    // first eliminate existing pivots
    for (const auto &[pvar, peqn] : pivot_eqn)
    {
        Index ind = variables.at(pvar);
        assert(peqn.coeffs.at(ind) == 1.0);
        for (auto &eqn : equations)
        {
            do_eliminate(eqn, peqn, ind);
        }
    }
    while (equations.empty() == false)
    {
        Equation peqn = std::move(equations.back());
        equations.pop_back();
        Index ind;
        Float coeff;
        std::tie(ind, coeff) = *peqn.coeffs.begin();
        const Name &pvar = variables.at(ind);
        assert(pivot_eqn.contains(pvar) == false);
        peqn /= coeff;
        for (auto &[var, eqn] : pivot_eqn)
        {
            do_eliminate(eqn, peqn, ind);
        }
        for (auto &eqn : equations)
        {
            do_eliminate(eqn, peqn, ind);
        }
        pivot_eqn.emplace(variables.at(ind), peqn);
    }
}
