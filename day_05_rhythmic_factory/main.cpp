
#include <string>
#include <fstream>
#include <iostream>
#include <vector>
#include <stack>
#include <sstream>
#include <map>
#include <tuple>
#include <set>

#include <cassert>

bool validate_input_(const std::string &line)
{
    return !line.empty();
}

class Button
{
public:
    virtual unsigned press(unsigned display) const = 0;
    virtual ~Button(void) {};
    virtual const char *c_str() const = 0;
};

class NoPressBtn : public Button
{
public:
    unsigned press(unsigned display) const override { return display; }
    const char *c_str() const { return "[]"; }
};

class AppendBtn : public Button
{
public:
    unsigned number;
    AppendBtn(unsigned n) : number(n) {}
    unsigned press(unsigned display) const override { return display * 10 + number; }
    const char *c_str() const
    {
        static char buffer[50];
        snprintf(buffer, sizeof buffer, "[%d]", number);
        return buffer;
    }
};

class MulBtn : public Button
{
public:
    unsigned number;
    MulBtn(unsigned n) : number(n) {}
    unsigned press(unsigned display) const override { return display * number; }
    const char *c_str() const
    {
        static char buffer[50];
        snprintf(buffer, sizeof buffer, "[*%d]", number);
        return buffer;
    }
};

class DivBtn : public Button
{
public:
    unsigned number;
    DivBtn(unsigned n) : number(n) {}
    unsigned press(unsigned display) const override { return display / number; }
    const char *c_str() const
    {
        static char buffer[50];
        snprintf(buffer, sizeof buffer, "[/%d]", number);
        return buffer;
    }
};

class ReplBtn : public Button
{
public:
    unsigned from, to;
    ReplBtn(unsigned f, unsigned t) : from(f), to(t) {}
    unsigned press(unsigned display) const override
    {
        std::stack<unsigned> digits;
        do
        {
            const unsigned d = display % 10;
            digits.push(d == from ? to : d);
            display /= 10;
        } while (display > 0);
        while (!digits.empty())
        {
            display = display * 10 + digits.top();
            digits.pop();
        }
        return display;
    }
    const char *c_str() const
    {
        static char buffer[50];
        snprintf(buffer, sizeof buffer, "[%d->%d]", from, to);
        return buffer;
    }
};

class OctBtn : public Button
{
public:
    unsigned press(unsigned display) const override
    {
        std::stack<unsigned> digits;
        do
        {
            digits.push(display % 8);
            display /= 8;
        } while (display > 0);
        while (!digits.empty())
        {
            display = display * 10 + digits.top();
            digits.pop();
        }
        return display;
    }
    const char *c_str() const { return "[oct]"; }
};

class BkspBtn : public Button
{
public:
    unsigned press(unsigned display) const override { return display / 10; }
    const char *c_str() const { return "[bksp]"; }
};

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

    // TESTS
    do
    {
        assert(NoPressBtn().press(1234321) == 1234321);
        assert(NoPressBtn().press(1234321) == 1234321);
        assert(NoPressBtn().press(1234321) == 1234321);
        assert(NoPressBtn().press(1234321) == 1234321);
        assert(AppendBtn(3).press(0) == 3);
        assert(AppendBtn(3).press(3) == 33);
        assert(MulBtn(11).press(0) == 0);
        assert(MulBtn(11).press(123) == 1353);
        assert(DivBtn(7).press(118) == 16);
        assert(DivBtn(7).press(16) == 2);
        assert(DivBtn(7).press(2) == 0);
        assert(ReplBtn(1, 8).press(101) == 808);
        assert(ReplBtn(0, 8).press(0) == 8);
        assert(OctBtn().press(123) == 173);
        assert(OctBtn().press(173) == 255);
        assert(BkspBtn().press(26) == 2);
        assert(BkspBtn().press(2) == 0);
        assert(BkspBtn().press(0) == 0);
    } while (false);

    // PARSE INPUT BUTTONS
    std::vector<Button *> buttons;
    buttons.push_back(new NoPressBtn());
    for (const auto &line : input_lines)
    {
        if (!validate_input_(line))
            continue;
        if (debug)
            std::cerr << "Parsing line: " << line << "\n";
        std::istringstream ss(line);
        do
        {
            std::string btn;
            ss >> btn;
            assert(btn.starts_with('[') && btn.ends_with(']'));
            if (btn == "[oct]")
            {
                buttons.push_back(new OctBtn());
                continue;
            }
            if (btn == "[bksp]")
            {
                buttons.push_back(new BkspBtn());
                continue;
            }
            if (btn[1] == '*')
            {
                unsigned num;
                assert(1 == sscanf(btn.c_str(), "[*%u]", &num));
                buttons.push_back(new MulBtn(num));
                continue;
            }
            if (btn[1] == '/')
            {
                unsigned num;
                assert(1 == sscanf(btn.c_str(), "[/%u]", &num));
                buttons.push_back(new DivBtn(num));
                continue;
            }
            if (btn.find("->") == std::string::npos)
            {
                unsigned num;
                assert(1 == sscanf(btn.c_str(), "[%u]", &num));
                buttons.push_back(new AppendBtn(num));
                continue;
            }
            else
            {
                unsigned from, to;
                assert(2 == sscanf(btn.c_str(), "[%u->%u]", &from, &to));
                buttons.push_back(new ReplBtn(from, to));
                continue;
            }
            std::cerr << "Button: " << btn << "\n";
        } while (!ss.eof());
    }

    std::map<unsigned, std::vector<std::tuple<const Button *, const Button *, const Button *>>> A;

    for (const Button *b1 : buttons)
    {
        const unsigned d1 = b1->press(0);
        for (const Button *b2 : buttons)
        {
            const unsigned d2 = b2->press(d1);
            for (const Button *b3 : buttons)
            {
                const unsigned d3 = b3->press(d2);
                if (A.contains(d3))
                {
                    A[d3].push_back(std::make_tuple(b1, b2, b3));
                }
                else
                {
                    A[d3] = {std::make_tuple(b1, b2, b3)};
                }
            }
        }
    }

    unsigned long long sum_1 = 0;
    for (const auto &a : A)
    {
        unsigned val = a.first;
        auto &vec = a.second;
        std::cout << val << ": " << vec.size();
        if (vec.size() < 5)
        {
            for (auto &btns : vec)
            {
                auto &[b1, b2, b3] = btns;
                std::cout << " " << b1->c_str() << b2->c_str() << b3->c_str();
            }
        }
        std::cout << "\n";
        sum_1 += val;
    }

    std::cout << "Sum part 1 = " << sum_1 << "\n";

    // =======================================================================
    // PART 2
    // =======================================================================

    // Will keep track of only values that can be reached, but not the specific
    // button sequences
    std::set<unsigned> B;
    // init B with number we already know from part 1
    for (const auto &a : A)
    {
        B.insert(a.first);
    }
    // init running sum to already known sum from part 1
    unsigned old_sum_2;
    unsigned sum_2 = sum_1;
    unsigned nbtns = 3;
    do
    {
        old_sum_2 = sum_2;
        ++nbtns;
        // iterate over the buttons and push it after each known number
        // if the resulting number is new, add it to the list and update the sum
        for (const auto *b : buttons)
        {
            for (unsigned d : B)
            {
                const unsigned d1 = b->press(d);
                if (d1 > 9999)
                    continue;
                if (B.contains(d1))
                    continue;
                B.insert(d1);
                sum_2 += d1;
            }
        }
        std::cout << "Sum part 2 after " << nbtns << " pressed = " << sum_2 << " (" << B.size() << " numbers reachable)\n";
        // stop when we have not added any new numbers to the list
    } while ((sum_2 > old_sum_2) && (nbtns < 15));

    std::cout << "Sum part 2 = " << sum_2 << " with " << B.size() << " reachable numbers\n\n";

    // FREE MEMORY
    for (const Button *btn : buttons)
    {
        if (btn)
        {
            if (debug)
                std::cerr << "Delete " << btn->c_str() << "\n";
            delete btn;
        }
    }
    return 0;
}