
#include <string>
#include <fstream>
#include <iostream>
#include <vector>

bool validate_input_(const std::string &line)
{
    return !line.empty();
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

    return 0;
}