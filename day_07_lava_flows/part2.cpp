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

bool debug = false;

using Name = std::string;
using Names = std::vector<Name>;
struct Location
{
    std::string name;
    size_t index;
    unsigned X;
    unsigned Y;
    friend std::ostream &operator<<(std::ostream &out, const Location &loc)
    {
        return out << std::format("{} {} {} {}", loc.name, loc.index, loc.X, loc.Y);
    }
};
using Locations = std::map<Name, Location>;

template <typename T>
std::ostream &write_vector(std::ostream &out, const std::vector<T> &v)
{
    out << "{";
    if (!v.empty())
    {
        auto it = v.begin();
        out << *it;
        for (++it; it != v.end(); ++it)
        {
            out << "," << *it;
        }
    }
    return out << "}";
}

struct Instruction
{
    Names names;
    std::vector<size_t> inds;
    std::vector<float> coeffs;
    float rhs[2];

    size_t nloc() const
    {
        size_t n = names.size();
        assert(n == inds.size());
        assert(n == coeffs.size());
        return n;
    }

    friend std::ostream &operator<<(std::ostream &out, const Instruction &inst)
    {
        write_vector(out, inst.names) << " ";
        write_vector(out, inst.inds) << " ";
        write_vector(out, inst.coeffs) << " ";
        return write_vector(out, std::vector{inst.rhs[0], inst.rhs[1]});
    }
};
using Instructions = std::vector<Instruction>;

Names names;
Locations locations;
Instructions instructions;

size_t find_name(const std::string &name, bool add_missing = true)
{
    if (!locations.contains(name) && add_missing)
    {
        names.emplace_back(name);
        locations[name] = {name, names.size() - 1, 0, 0};
    }
    return locations.at(name).index;
}

void read_instructions(std::istream &in)
{
    while (in.eof() == false)
    {
        std::string line;
        std::getline(in, line);
        if (line.empty())
            continue;
        if (line.find("between") != std::string::npos)
        {
            char n1[128], n2[128], n3[128];
            auto ret = std::sscanf(line.c_str(), "%127s is between %127s and %127s", n1, n2, n3);
            assert(ret == 3);
            size_t i1 = find_name(n1);
            size_t i2 = find_name(n2);
            size_t i3 = find_name(n3);
            instructions.push_back({{n1, n2, n3}, {i1, i2, i3}, {2, -1, -1}, {0, 0}});
            continue;
        }
        if (line.find("at") != std::string::npos)
        {
            char n1[128];
            float X, Y;
            auto ret = std::sscanf(line.c_str(), "%127s is at %f,%f", n1, &X, &Y);
            assert(ret == 3);
            size_t i1 = find_name(n1);
            instructions.push_back({{n1}, {i1}, {1}, {X, Y}});
            continue;
        }
        if (line.find("from") != std::string::npos)
        {
            char n1[128], n2[128];
            float dX, dY;
            auto ret = std::sscanf(line.c_str(), "%127s is %f,%f from %127s", n1, &dX, &dY, n2);
            assert(ret == 4);
            size_t i1 = find_name(n1);
            size_t i2 = find_name(n2);
            instructions.push_back({{n1, n2}, {i1, i2}, {1, -1}, {dX, dY}});
            continue;
        }
        std::cerr << "Failed to parse instruction: " << line << "\n";
        exit(1);
    }
}

template <typename T>
struct Matrix
{
    using Eltype = T;
    using Rowtype = std::vector<T>;

    std::vector<Rowtype> data;

    auto begin() { return data.begin(); }
    auto end() { return data.end(); }

    Matrix() = default;

    Matrix(size_t N, const T &val = T())
    {
        for (size_t n = 0; n < N; ++n)
            data.emplace_back(N, val);
    }

    Matrix(size_t N, size_t M, const T &val = T())
    {
        for (size_t n = 0; n < N; ++n)
            data.emplace_back(M, val);
    }

    Matrix(const Matrix &other)
    {
        data = other.data;
    }

    Matrix &operator=(const Matrix &other)
    {
        if (this == &other)
            return *this;
        this->data = other.data;
        return *this;
    }

    ~Matrix() = default;

    std::vector<T> &operator[](size_t r) { return data[r]; }
    const std::vector<T> &operator[](size_t r) const { return data[r]; }

    size_t nrows() const { return data.size(); };
    size_t ncols() const { return data.empty() ? 0 : data[0].size(); };
};

struct Connectivity
{
    size_t N;
    Matrix<bool> con;

    void build(const Names &names, const Instructions &instructions)
    {
        N = names.size();
        Matrix<bool> con1(N, N, false);
        for (auto &inst : instructions)
        {
            for (auto i1 : inst.inds)
                for (auto i2 : inst.inds)
                    con1[i1][i2] = true;
        }
        bool changed = true;
        con = con1;
        for (size_t z = 0; changed && (z < N); ++z)
        {
            Matrix<bool> con2 = con;
            changed = false;
            for (size_t i = 0; i < N; ++i)
            {
                con2[i][i] = true;
                auto row_i = con1[i];
                for (size_t j = i + 1; j < N; ++j)
                {
                    bool new_val = false;
                    for (size_t k = 0; (!new_val) && (k < N); ++k)
                    {
                        new_val |= row_i[k] & con[k][j];
                    }
                    if (con[i][j] != new_val)
                        changed = true;
                    con2[i][j] = new_val;
                    con2[j][i] = new_val;
                }
            }
            con = con2;
        }
    }
};

struct LocationsSolver
{

    // solve Ax = b for x given A and b by Gaussian elimination
    // A and b are constructed from instructions and connectivity
    // b is actually 2 vectors (for X and Y), so we're solving
    // two systems simultaneously

    // use directly global variables `names`, `instructions`, `locations`
    // computed locations are updated in global variable `locations`

    constexpr static size_t nb = 2;

    std::vector<std::vector<float>> A;
    std::vector<float> b[nb];
    std::vector<float> x[nb];

    Names local_names;
    std::map<Name, size_t> local_inds;

    Connectivity connectivity;

    LocationsSolver()
    {
        connectivity.build(names, instructions);
    }

    void swap_rows(size_t i, size_t j)
    {
        std::swap(A[i], A[j]);
        for (size_t z = 0; z < nb; ++z)
            std::swap(b[z][i], b[z][j]);
    }

    void init_A_b(const Name &name)
    {
        assert(locations.contains(name));
        const Location &loc = locations.at(name);

        local_names.clear();
        local_inds.clear();
        A.clear();
        b[0].clear();
        b[1].clear();
        x[0].clear();
        x[1].clear();

        // solve only the cluster containing `name`
        auto cluster = connectivity.con[loc.index];
        for (size_t i = 0; i < names.size(); ++i)
        {
            if (cluster[i] == false)
                continue;
            local_names.push_back(names[i]);
            local_inds[names[i]] = local_names.size() - 1;
        }
        size_t n = local_names.size();
        assert(n == local_inds.size());
        // fill in values from relevant instructions, allocating as we go
        for (auto &inst : instructions)
        {
            std::vector<float> row(n, 0.0);
            bool all_in = true;
            for (size_t z = 0; z < inst.nloc(); ++z)
            {
                auto ind = inst.inds[z];
                if (!cluster[ind])
                {
                    all_in = false;
                    break;
                }
                const auto &name = inst.names[z];
                row[local_inds[name]] = inst.coeffs[z];
            }
            if (!all_in)
                continue;
            A.push_back(row);
            for (size_t z = 0; z < nb; ++z)
                b[z].push_back(inst.rhs[z]);
        }

        for (size_t z = 0; z < nb; ++z)
        {
            assert(A.size() == b[z].size());
            x[z] = std::vector<float>(n, 0.0);
        }

        // if (A.size() < n)
        {
            std::cout << "init_A_b: n=" << n << ", A.size()=" << A.size() << "\n";
        }

        assert(A.size() >= n);
    }

    void forward_elimination()
    {
        const size_t n = A[0].size();
        for (size_t r = 0; r < n - 1; ++r)
        {
            // partial pivoting
            if (A[r][r] == 0.0)
            {
                for (size_t r1 = r + 1; r1 < n; ++r1)
                {
                    if (A[r1][r] != 0.0)
                    {
                        swap_rows(r, r1);
                        break;
                    }
                }
                if (A[r][r] == 0.0)
                {
                    std::cerr << "Partial pivoting failed at row " << r << "\n";
                    exit(1);
                }
            }
            // use row r to eliminate column below A[r][r]
            for (size_t s = r + 1; s < n; ++s)
            {
                // row s <- row s - A[s][r] / A[r][r] * row r
                auto coeff = A[s][r] / A[r][r];
                A[s][r] = 0.0;
                for (size_t c = r + 1; c < n; ++c)
                {
                    A[s][c] -= coeff * A[r][c];
                }
                for (size_t z = 0; z < nb; ++z)
                {
                    b[z][s] -= coeff * b[z][r];
                }
            }
        }
    }

    void backward_substitution()
    {
        const size_t n = A[0].size();
        for (size_t ir = 1; ir <= n; ++ir)
        {
            const size_t r = n - ir;
            for (size_t z = 0; z < nb; ++z)
            {
                float val = b[z][r];
                for (size_t c = r + 1; c < n; ++c)
                {
                    val -= A[r][c] * x[z][c];
                }
                x[z][r] = val / A[r][r];
            }
        }
        for (auto &n : local_names)
        {
            auto li = local_inds[n];
            Location &loc = locations.at(n);
            loc.X = x[0][li];
            loc.Y = x[1][li];
        }
    }
};

std::ostream &operator<<(std::ostream &o, const LocationsSolver &S)
{
    for (size_t z = 0; z < S.A.size(); ++z)
    {
        o << z << ": ";
        write_vector(o, S.A[z]) << " ";
        for (size_t x = 0; x < S.nb; ++x)
            o << S.b[x][z] << " ";
        o << "\n";
    }
    return o;
}

int main(int argc, char *argv[])
{
    debug = argc > 1;
    std::string input_fname = argc > 1 ? argv[1] : "input.txt";

    {
        std::ifstream in(input_fname);
        assert(in.is_open());
        read_instructions(in);
    }

    std::cout << "Input file: " << input_fname << "\n"
              << instructions.size() << " instructions\n"
              << names.size() << " unique names\n";

    if (debug)
    {
        std::cerr << "\nInstructions: \n";
        for (auto &inst : instructions)
        {
            std::cerr << inst << "\n";
        }
        std::cerr << "\nLocations: \n";
        for (auto &nl : locations)
        {
            const Location &loc = nl.second;
            assert(nl.first == loc.name);
            assert(names[loc.index] == loc.name);
            std::cerr << loc << "\n";
        }
        std::cerr << "\n";
    }

    LocationsSolver S;

    std::cout << "Connectivity for SHOVEL: \n";
    write_vector(std::cout, S.connectivity.con[locations.at("SHOVEL").index]) << "\n";

    S.init_A_b("SHOVEL");

    Connectivity &connectivity = S.connectivity;
    if (debug)
    {
        std::cerr << "\nConnectivity:\n";
        for (auto &v : connectivity.con.data)
        {
            write_vector(std::cerr, v) << "\n";
        }
        std::cerr << "\n";
    }

    if (debug)
    {
        std::cerr << "\nSolver data after init_A_b:\n";
        std::cerr << S << "\n";
    }

    S.forward_elimination();
    if (debug)
    {
        std::cerr << "\nSolver data after forward_elimination:\n";
        std::cerr << S << "\n";
    }

    S.backward_substitution();
    if (debug)
    {
        std::cerr << "\nLocations: \n";
        for (auto &nl : locations)
        {
            const Location &loc = nl.second;
            assert(nl.first == loc.name);
            assert(names[loc.index] == loc.name);
            std::cerr << loc << "\n";
        }
        std::cerr << "\n";
    }

    std::cout << locations.at("SHOVEL") << "\n";

    std::cout << "Connectivity for X: \n";
    write_vector(std::cout, S.connectivity.con[locations.at("X").index]) << "\n";

    S.init_A_b("X");
    S.forward_elimination();
    S.backward_substitution();

    std::cout << locations.at("X") << "\n";

    return 0;
}
