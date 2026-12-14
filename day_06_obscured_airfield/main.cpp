
#include <string>
#include <sstream>
#include <fstream>
#include <iostream>
#include <iomanip>

#include <cassert>
#include <cstring>
#include <cmath>

#include <vector>
#include <array>
#include <map>
#include <set>

#include <algorithm>

bool validate_input_(const std::string &line)
{
    return !line.empty();
}

struct Grid
{
    constexpr static unsigned maxN = 100;

    // It's a square grid, size N x N, with positive integer values
    unsigned N;
    std::vector<unsigned> grid;

    Grid(unsigned n) : N(n), grid(n * n, 0) {}

    unsigned loc(unsigned i, unsigned j) const
    {
        return i + j * N;
    }

    unsigned get(unsigned i, unsigned j) const
    {
        return grid[loc(i, j)];
    }

    unsigned &set(unsigned i, unsigned j)
    {
        return grid[loc(i, j)];
    }

    std::string str(void) const
    {
        const unsigned maxVal = std::max(1u, *std::max_element(grid.begin(), grid.end()));
        const unsigned ndigits = std::log10(maxVal) + 2;
        // const unsigned ndigits = (maxVal < 100) ? 3 : (maxVal < 1000) ? 4
        //                                           : (maxVal < 10000)  ? 5
        //                                                               : 6;
        std::ostringstream oss;
        unsigned loc = 0;
        for (unsigned j = 0; j < N; ++j)
        {
            for (unsigned i = 0; i < N; ++i)
            {
                oss << std::setw(ndigits) << grid[loc++];
                if (i + 1 < N)
                    oss << " -";
            }
            oss << "\n";
            if (j + 1 < N)
            {
                for (unsigned i = 0; i < N; ++i)
                {
                    oss << std::setw(ndigits) << "|";
                    if (i + 1 < N)
                        oss << "  ";
                }
                oss << "\n";
            }
        }
        return oss.str();
    }
};

using InputMap = std::map<unsigned, std::set<unsigned>>;

unsigned find_corner(InputMap &A, unsigned n)
{
    // find a corner (2 neighbours) given one neighbor `n`
    unsigned found = 0;
    for (const auto &a : A)
    {
        if (a.second.size() != 2)
            continue;
        if ((n == 0) || a.second.contains(n))
        {
            found = a.first;
            break;
        }
    }
    if (found == 0)
    {
        std::cerr << "Corner not found (" << n << ")\n";
        exit(1);
    }
    A.erase(found);
    return found;
}

unsigned find_edge(InputMap &A, unsigned n1)
{
    unsigned found = 0;
    for (const auto &a : A)
    {
        const auto &vec = a.second;
        if ((vec.size() == 3) && vec.contains(n1))
        {
            found = a.first;
            break;
        }
    }
    if (found == 0)
    {
        std::cerr << "Edge not found (" << n1 << ")\n";
        exit(2);
    }
    A.erase(found);
    return found;
}

unsigned find_centre(InputMap &A, unsigned n1, unsigned n2)
{
    unsigned found = 0;
    for (const auto &a : A)
    {
        const auto &vec = a.second;
        if ((vec.size() == 4) && vec.contains(n1) && vec.contains(n2))
        {
            found = a.first;
            break;
        }
    }
    if (!found)
    {
        std::cerr << "Center not found (" << n1 << "," << n2 << ")\n";
        exit(2);
    }
    A.erase(found);
    return found;
}

using Coords = std::array<unsigned, 2>;

struct BilinearMap
{
    int A, B, C;
    BilinearMap(const std::array<Coords, 3> from, const std::array<unsigned, 3> to)
    {
        float M[3][3];
        float b[3];
        for (unsigned i = 0; i < 3; ++i)
        {
            M[i][0] = 1.0f;
            M[i][1] = from[i][0];
            M[i][2] = from[i][1];
            b[i] = to[i];
        }
        // Gaussian elimination: forward elimination pass
        for (unsigned r = 0; r < 3; ++r)
        {
            // using row r to eliminate elements below diagonal in column r
            const float pivot = M[r][r];
            assert(pivot != 0.0f);
            for (unsigned i = r + 1; i < 3; ++i)
            {
                const float coeff = M[i][r] / pivot;
                M[i][r] = 0.0f;
                for (unsigned j = r + 1; j < 3; ++j)
                {
                    M[i][j] -= coeff * M[r][j];
                }
                b[i] -= coeff * b[r];
            }
        }
        // Gaussian elimination: backward substitution
        for (unsigned i = 0; i < 3; ++i)
        {
            const unsigned r = 2 - i;
            for (unsigned j = 0; j < i; ++j)
            {
                const unsigned c = 2 - j;
                b[r] -= M[r][c] * b[c];
            }
            b[r] /= M[r][r];
        }
        C = b[2];
        B = b[1];
        A = b[0];
    }

    unsigned operator()(unsigned x, unsigned y) const
    {
        return A + B * x + C * y;
    }

    unsigned operator()(const Coords &c) const
    {
        return this->operator()(c[0], c[1]);
    }

    std::string str(void)
    {
        std::ostringstream oss;
        oss << A << "+" << B << "*x+" << C << "*y";
        return oss.str();
    }
};

struct InverseGrid
{
    unsigned N;
    std::map<unsigned, Coords> inv_grid;
    InverseGrid(const Grid &G) : N(G.N), inv_grid()
    {
        unsigned i, j, k = 0;
        for (i = 0; i < G.N; ++i)
            for (j = 0; j < G.N; ++j, ++k)
            {
                const unsigned val = G.grid[k];
                inv_grid[val] = {j, i};
            }
    }

    Coords &operator[](unsigned i) { return inv_grid[i]; }
    const Coords &operator[](unsigned i) const { return inv_grid.at(i); }

    std::string str(void) const
    {
        const unsigned ndigits = std::log10(inv_grid.size()) + 2;
        std::ostringstream oss;
        for (unsigned val = 1; val <= N * N; ++val)
        {
            auto &coords = inv_grid.at(val);
            oss << std::setw(ndigits) << val << ": (" << coords[0] << "," << coords[1] << ")\n";
        }
        return oss.str();
    }
};

int main(int argc, char *argv[])
{
    std::vector<std::string> input_lines;
    bool debug = argc > 1;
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

    InputMap A;
    for (const auto &line : input_lines)
    {
        std::stringstream ss(line);
        unsigned n1;
        char cc = '-';
        ss >> n1;
        if (!A.contains(n1))
            A[n1] = {};
        while (!ss.eof())
        {
            unsigned n2;
            char c;
            ss >> c;
            assert(c == cc);
            cc = ',';
            ss >> n2;
            if (!A.contains(n2))
                A[n2] = {};
            A[n1].insert(n2);
            A[n2].insert(n1);
        }
    }

    if (debug)
    {
        std::cerr << "Map contains " << A.size() << " unique keys\n";
        for (const auto &a : A)
        {
            std::cerr << " " << a.first << ": (" << a.second.size() << ") ";
            for (const auto &n : a.second)
            {
                std::cerr << n << " ";
            }
            std::cerr << "\n";
        }
    }

    const unsigned N = std::sqrt(A.size());
    Grid G(N);
    // FILL THE GRID
    unsigned i, j, k, val;
    i = j = k = 0;
    // ROW 0 (i = 0 .. N-1, j = 0)
    val = find_corner(A, 0);
    G.grid[k++] = val;
    for (i = 1; i < N - 1; ++i)
    {
        val = find_edge(A, val);
        G.grid[k++] = val;
    }
    val = find_corner(A, val);
    G.grid[k++] = val;
    // ROW 1-N-2
    for (j = 1; j < N - 1; ++j)
    {
        val = find_edge(A, G.get(0, j - 1));
        G.grid[k++] = val;
        for (i = 1; i < N - 1; ++i)
        {
            val = find_centre(A, val, G.get(i, j - 1));
            G.grid[k++] = val;
        }
        val = find_edge(A, G.get(N - 1, j - 1));
        G.grid[k++] = val;
    }
    // ROW j = N-1
    val = find_corner(A, G.get(0, N - 2));
    G.grid[k++] = val;
    for (i = 1; i < N - 1; ++i)
    {
        val = find_edge(A, val);
        G.grid[k++] = val;
    }
    val = find_corner(A, val);
    G.grid[k++] = val;

    if (debug)
        std::cout << "\n"
                  << G.str() << "\n";

    const unsigned CN = N / 2;
    assert(N == 2 * CN + 1);
    std::cout << "Part 1 center at (" << CN << "," << CN << ") = " << G.get(CN, CN) << "\n";

    // ########################################################################
    //    PART 2
    // ########################################################################

    InverseGrid IG(G);
    // print coordinates
    if (debug)
        std::cerr << "\n"
                  << IG.str() << "\n";

    if (fname == "test.txt")
    {

        BilinearMap X({IG[1], IG[2], IG[3]}, {11, 10, 12});
        BilinearMap Y({IG[1], IG[2], IG[3]}, {20, 22, 20});

        std::cout << "\n"
                  << "X(x,y) = " << X.str() << "\n"
                  << "Y(x,y) = " << Y.str() << "\n"
                  << "7: (" << X(IG[7]) << "," << Y(IG[7]) << ")\n";
    }
    else if (fname == "input.txt")
    {

        BilinearMap X({IG[1], IG[2], IG[3]}, {47, 29, 56});
        BilinearMap Y({IG[1], IG[2], IG[3]}, {30, 59, 35});

        std::cout << "\n"
                  << "X(x,y) = " << X.str() << "\n"
                  << "Y(x,y) = " << Y.str() << "\n"
                  << "2026: (" << X(IG[2026]) << "," << Y(IG[2026]) << ")\n";
    }

    return 0;
}