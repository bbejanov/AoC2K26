#include <iostream>
#include <fstream>
#include <string>
#include <vector>

constexpr char TREE = '#';
constexpr char GROUND = '.';

struct ForestMap
{
    std::vector<std::string> forest;
    unsigned rows, cols;
    ForestMap(void) : forest{}, rows(0), cols(0) {};

    void read(std::istream &input);
    // bool check_square(unsigned r, unsigned c, unsigned s) const;
};

void ForestMap::read(std::istream &input)
{
    rows = cols = 0;
    forest.clear();
    do
    {
        std::string line;
        std::getline(input, line);
        if (line.empty())
        {
            // std::cerr << "EMPTY LINE\n";
            continue;
        }

        ++rows;
        if (false)
        {
            std::cerr << line << "\n";
        }

        if (line.size() != cols)
        {
            if (cols == 0)
            {
                cols = line.size();
            }
            else
            {
                std::cerr << "Number of columns does not match in row " << rows << "\n";
                exit(2);
            }
        }
        forest.push_back(line);
    } while (!input.eof());
    std::cerr << "Read a " << rows << "x" << cols << " map of the forest\n";
}

// bool ForestMap::check_square(unsigned r, unsigned c, unsigned s) const
// {
//     if (r + s >= rows)
//         return false;
//     if (c + s >= cols)
//         return false;
//     if (forest[r][c] == GROUND)
//         return false;
//     if (forest[r + s][c] == GROUND)
//         return false;
//     if (forest[r][c + s] == GROUND)
//         return false;
//     if (forest[r + s][c + s] == GROUND)
//         return false;
//     return true;
// }

int main(int argc, char *argv[])
{

    ForestMap F;

    {
        std::string fname = (argc > 1) ? argv[1] : "input.txt";
        std::ifstream input(fname);
        if (input.is_open())
        {
            F.read(input);
        }
        else
        {
            std::cerr << "Failed to open input file " << fname << "\n";
            return 1;
        }
    }

    unsigned nsquares = 0;
    for (unsigned row = 0; row < F.rows; ++row)
    {
        const std::string &R = F.forest[row];
        for (unsigned col = 0; col < F.cols; ++col)
        {
            if (R[col] == GROUND)
                continue;
            for (unsigned s = 1; s + col < F.cols && s + row < F.rows; ++s)
            {
                if (R[col + s] == GROUND)
                    continue;
                const auto &Rs = F.forest[row + s];
                if (Rs[col] == GROUND)
                    continue;
                if (Rs[col + s] == GROUND)
                    continue;
                ++nsquares;
            }
        }
    }
    std::cout << "Number of squares found is " << nsquares << "\n";

    // ********** PART 2 ****************** //

    nsquares = 0;
    for (unsigned r = 0; r < F.rows; ++r)
        for (unsigned c = 0; c < F.cols; ++c)
        {
            if (F.forest[r][c] == GROUND)
                continue;
            // search for corner to the right and down
            for (unsigned sr = 0; r + sr < F.rows; ++sr)
                for (unsigned sc = 1; c + sc < F.cols; ++sc)
                {
                    if (r + sr + sc >= F.rows)
                        continue;
                    if (c < sr)
                        continue;
                    if (F.forest[r + sr][c + sc] == GROUND)
                        continue;
                    if (F.forest[r + sr + sc][c + sc - sr] == GROUND)
                        continue;
                    if (F.forest[r + sc][c - sr] == GROUND)
                        continue;
                    if (false)
                    {
                        std::cout << "Found square at "
                                  << "r = " << r << " c = " << c
                                  << " sr = " << sr << " sc = " << sc << "\n";
                    }
                    ++nsquares;
                }
        }
    std::cout << "Number of squares (possibly rotated) found is " << nsquares << "\n";

    return 0;
}
