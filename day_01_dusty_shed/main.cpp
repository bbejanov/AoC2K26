#include <iostream>
#include <fstream>
#include <string>
#include <map>
#include <algorithm>

int main(void)
{
    // read input file and count the number of times each value appears
    const char input_fname[] = "input.txt";

    std::ifstream input{input_fname};
    if (!input.is_open())
    {
        std::cerr << "Failed to open input file: " << input_fname << "\n";
        return 1;
    }

    using MyMap = std::map<unsigned, unsigned>;
    MyMap id_counts;

    while (!input.eof())
    {
        std::string line;
        std::getline(input, line);
        line.erase(0, line.find_first_not_of(' '));
        if (line.empty())
            continue;

        const unsigned ID = std::stoul(line);
        auto it = id_counts.find(ID);
        if (it == id_counts.end())
        {
            id_counts[ID] = 1;
        }
        else
        {
            it->second++;
        }
    }

    constexpr size_t NTOP = 5;
    std::pair<MyMap::key_type, MyMap::mapped_type> top[NTOP];
    for (unsigned i = 0; i < NTOP; ++i)
    {
        top[i] = {0, 0};
    }

    constexpr size_t NBOTTOM = 5;
    std::pair<MyMap::key_type, MyMap::mapped_type> bottom[NBOTTOM];
    for (unsigned i = 0; i < NBOTTOM; ++i)
    {
        bottom[i] = {0, 999};
    }

    unsigned total = 0;

    for (const auto p : id_counts)
    {
        total += p.second;

        if (p.second > top[0].second)
        {
            top[0] = p;
            // bubble up to maintain order
            for (unsigned i = 1, k = 0; i < NTOP; ++i, ++k)
            {
                if (top[i].second < top[k].second)
                {
                    std::swap(top[i], top[k]);
                }
            }
        }

        if (p.second < bottom[0].second)
        {
            bottom[0] = p;
            for (unsigned i = 1, k = 0; i < NBOTTOM; ++i, ++k)
            {
                if (bottom[i].second > bottom[k].second)
                {
                    std::swap(bottom[i], bottom[k]);
                }
            }
        }
    }

    // std::cout << "total = " << total << "\n";

    std::cout << "TOP: \n";
    for (unsigned i = 0; i < NTOP; ++i)
    {
        std::cout << top[i].first << ": " << top[i].second << "\n";
    }

    unsigned long answer1 = 1;
    for (unsigned i = 1; i <= 3; i++)
    {
        answer1 *= top[NTOP - i].first;
    }
    std::cout << "part 1 answer: " << answer1 << "\n";

    // ********************************************************************

    std::cout << "BOTTOM: \n";
    for (unsigned i = 0; i < NTOP; ++i)
    {
        std::cout << bottom[i].first << ": " << bottom[i].second << "\n";
    }

    unsigned long answer2 = 1;
    for (unsigned i = 1; i <= 3; i++)
    {
        answer2 *= bottom[NBOTTOM - i].first;
    }
    std::cout << "part 2 answer: " << answer2 << "\n";

    return 0;
}
