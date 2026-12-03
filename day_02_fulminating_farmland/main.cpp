#include <iostream>
#include <fstream>
#include <string>
#include <map>
#include <algorithm>

constexpr char waypoints_pattern[] = "roygbvroygbv";

int main(int argc, char *argv[])
{
    std::string program;

    {
        std::ifstream input;
        std::string input_fname{"input.txt"};
        if (argc > 1)
        {
            input_fname = argv[1];
        };
        input.open(input_fname);
        if (!input.is_open())
        {
            std::cerr << "Failed to open program " << input_fname << "\n";
            return 1;
        }
        else
        {
            while (!input.eof())
            {
                std::string line;
                std::getline(input, line);
                program += line;
            }
            input.close();
        }
    }

    unsigned distance = 0;
    unsigned position = 0;
    unsigned program_length = 0;

    for (char next_waypoint : program)
    {
        program_length += 1;
        do
        {
            ++position;
            ++distance;
            if (!waypoints_pattern[position])
            {
                std::cerr << "Invalid waypoint in program `" << next_waypoint
                          << "` at position " << program_length << "\n";
                return 2;
            }
        } while (next_waypoint != waypoints_pattern[position]);
        position = position % 6;
    }

    std::cout << "Read and executed program with "
              << program_length << " waypoints\n"
              << "Total distance traveled is " << distance << "\n";

    // ******************************************************************* //
    // Part 2 //

    std::map<char, unsigned> waypoint_positions;
    std::map<char, unsigned> waypoint_counts;
    for (char waypoint : waypoints_pattern)
    {
        if (waypoint_positions.contains(waypoint))
        {
            break;
        }
        waypoint_positions[waypoint] = waypoint_positions.size() + 1;
        waypoint_counts[waypoint] = 0;
    }

    program_length = 0;
    distance = 0;
    position = waypoint_positions['r']; // starting at red;
    for (char waypoint : program)
    {
        ++program_length;
        if (!waypoint_positions.contains(waypoint))
        {
            std::cerr << "Invalid waypoint in program `" << waypoint
                      << "` at position " << program_length << "\n";
            return 2;
        }
        ++waypoint_counts[waypoint];
        const unsigned next_position = waypoint_positions[waypoint];
        const unsigned next_distance = next_position > position ? (next_position - position) : (next_position + 6 - position);
        distance += next_distance;
        position = next_position;
    }
    std::cout << "Total distance traveled (take two) is " << distance << "\n";

    std::string reverse_waypoints;
    for (unsigned i = 6; i > 0; --i)
    {
        reverse_waypoints.push_back(waypoints_pattern[i]);
    }

    // std::cout << "reverse pattern: " << reverse_waypoints << "\n";
    // std::cout << "Counts: \n";
    // for(char waypoint : reverse_waypoints)
    // {
    //     std::cout << "    " << waypoint << ": " << waypoint_counts[waypoint] << "\n";
    // }

    distance = 0;
    position = waypoint_positions['r'];
    for (char waypoint : reverse_waypoints)
    {
        const unsigned count = waypoint_counts[waypoint];
        if (count == 0)
        {
            continue;
        }
        const unsigned next_position = waypoint_positions[waypoint];
        const unsigned next_distance = next_position > position ? (next_position - position) : (next_position + 6 - position);
        distance += next_distance + 6 * (count - 1);
        position = next_position;
    }
    std::cout << "Maximum distance with this program rearranged is " << distance << "\n";

    return 0;
}
