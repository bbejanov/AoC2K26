
#include <string>
#include <fstream>
#include <iostream>
#include <vector>
#include <sstream>

#include <algorithm>
#include <iomanip>

#include <cassert>
#include <cstring>
#include <cmath>

#include <map>
#include <set>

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

int main(int argc, char *argv[])
{
    std::vector<std::string> input_lines;
    bool debug = argc > 1;

    do
    {
        std::string fname = (debug) ? argv[1] : "input.txt";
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
        std::cout << G.str();

    const unsigned CN = N / 2;
    assert(N == 2 * CN + 1);
    std::cout << "Part 1 center at (" << CN << "," << CN << ") = " << G.get(CN, CN) << "\n";

    return 0;
}