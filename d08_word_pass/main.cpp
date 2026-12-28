
#include <string>
#include <fstream>
#include <iostream>
#include <iomanip>

#include <vector>

#include <utility>
#include <memory>

#include <cassert>
#include <cmath>
#include <cstring>

bool debug = false;
std::string input_fname = "input.txt";


int main(int argc, char *argv[])
{
    if (argc > 1)
    {
        debug = true;
        input_fname = std::string(argv[1]);
    }

    std::string seed;
    size_t password_start, password_length;

    do
    {
        std::ifstream input(input_fname);
        if (input.is_open() == false)
        {
            std::cerr << "Failed to open input file: " << input_fname << "\n";
            exit(1);
        }
        std::string line;
        std::getline(input, line);
        assert(line.length() < 128);
        char _seed[128];
        assert(1 == sscanf(line.c_str(), "Seed: %127s", _seed));
        seed.assign(_seed);

        std::getline(input, line);
        assert(1 == sscanf(line.c_str(), "Password start: %zu", &password_start));

        std::getline(input, line);
        assert(1 == sscanf(line.c_str(), "Password length: %zu", &password_length));

        input.close();

    } while (false);

    std::cout << "Read input from file " << input_fname << "\n";
    std::cout << "  Seed: " << seed << "\n";
    std::cout << "  Password start: " << password_start << "\n";
    std::cout << "  Password length: " << password_length << "\n";
    std::cout << "\n";

    // each step adds N characters
    // k steps add 1 + 2 + 3 + ... + k = k*(k+1) / 2 characters
    // we start with IL = seed.length() characters
    // we need at least FL = password_start + password_length - 1 characters
    // ==> IL + K * (K + 1) / 2 >= FL
    // K * K + K - 2(FL-IL) >= 0
    // K >= (-1 + sqrt(1+8*(FL-IL))) / 2

    // const size_t add_start = 100'000'000'000'000ul;

    // password_start += add_start;

    size_t nsteps = std::ceilf(.5 * std::sqrt(1.0 + 8.0 * (password_start + password_length - 1 - seed.length())) - 0.5);
    size_t final_length = seed.length() + nsteps * (nsteps + 1) / 2;

    std::cout << "New Password start: " << password_start << "\n";
    std::cout << "Number of steps needed: " << nsteps << "\n";
    std::cout << "Final length of password string: " << final_length << "\n";

    assert(final_length > password_start);

// return 0;

    std::unique_ptr<char> buffer = std::make_unique<char>(final_length + 10);
    char *pb = buffer.get();
    strncpy(pb, seed.c_str(), final_length + 1);
    if (debug)
        std::cerr << "\nBuffer after 0 steps: " << pb << "\n";

    char *pend = pb + seed.length();
    assert(*pend == '\0' && pend[-1] != '\0');

    // N.B.: my N is 0 based, theirs is 1-based
    for (size_t N = 0; N < nsteps; ++N)
    {
        char *pr = pb + 2 * N;
        for (size_t i = 0; i <= N; ++i)
        {
            *pend++ = *pr--;
        }
        if (debug)
            std::cerr << "Buffer after " << std::setw(3) << N + 1 << " steps: " << pb << "\n";
    }
    if (debug)
        std::cerr << "\n";

    std::string password;
    password.resize(password_length + 1, 0);
    char *ps = pb + password_start - 1;
    for (size_t i = 0; i < password_length; ++i, ++ps)
    {
        password[i] = *ps;
    }
    std::cout << "Password: " << password << "\n";

    return 0;
}

