
#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>

#include <vector>
#include <map>

const std::string colours = "roygbv?";

// return `true` if valid input, `false` if empty, exits process if non-empty invalid input
bool validate_input_(const std::string &line)
{
    if (line.empty())
        return false;
    for (auto ch : line)
    {
        if (std::string::npos == colours.find(ch))
        {
            std::cerr << "Invalid input line: >>>" << line << "<<<\n";
            std::exit(2);
        }
    }
    return true;
}

std::string try_length(const std::string &barcode, unsigned len)
{
    std::string command = "";
    while (command.length() < len)
        command += "?";

    for (unsigned i = 0, j = 0; i < barcode.length(); ++i, ++j)
    {
        if (j >= len)
            j -= len;
        const char bc = barcode[i];
        if (bc == '?')
            continue;
        const char cc = command[j];
        if (bc == cc)
            continue;
        if (cc != '?')
            return "";
        command[j] = bc;
    }
    return command;
}

std::string print_command(const std::string &barcode)
{
    for (unsigned i = 1; i <= barcode.size(); ++i)
    {
        std::string command = try_length(barcode, i);
        if (command.length() == i)
            return command;
    }
    return "";
}

int main(int argc, char *argv[])
{
    std::vector<std::string> barcodes;
    bool debug = argc > 1;

    do
    {
        std::ifstream in;
        std::string fname = (debug) ? argv[1] : "input.txt";
        in.open(fname);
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
                barcodes.push_back(line);
        }
        std::cout << "Barcodes read from " << fname << ": " << barcodes.size() << "\n";
    } while (false);

    unsigned total_cost = 0;
    for (const auto &barcode : barcodes)
    {
        const std::string command = print_command(barcode);
        const unsigned cost = command.length();
        if (debug)
            std::cout << barcode << " => " << cost << " >" << command << "<\n";
        total_cost += cost;
    }

    std::cout << "Total cost = " << total_cost << "\n";

    return 0;
}