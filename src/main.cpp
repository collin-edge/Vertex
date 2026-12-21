#include <iostream>
#include <string>
#include <chrono>
#include <cstdint>
#include <iomanip>

#include "chess/position.h"
#include "chess/move_generation/attacks.h"
#include "chess/perft.h"

void init()
{
    Zobrist::generate_keys();
    buildBetweenTables();
    buildDiagonals();
    generateKingAttacks();
}

Position position;

int main()
{
    init();

    std::string line;

    bool constructed = position.constructPosition("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

    if (!constructed)
    {
        std::cout << "Failed to construct position\n";
        return 1;
    }

    std::cout << "Successfully constructed position\n";
    std::cout << "Press ENTER to run the next depth. Type 'quit' to exit.\n";

    int depth = 0;

    while (std::getline(std::cin, line))
    {
        if (line == "quit")
            break;

        ++depth;

        auto start = std::chrono::steady_clock::now();

        uint64_t nodes = perft(position, depth);

        auto end = std::chrono::steady_clock::now();

        double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

        double nps = elapsed > 0.0 ? nodes / (elapsed / 1000.0) : 0.0;

        std::cout << "Depth: " << depth << '\n';
        std::cout << "Nodes: " << nodes << '\n';
        std::cout << "Time:  " << std::fixed << std::setprecision(3) << elapsed << " ms\n";
        std::cout << "NPS: " << std::fixed << std::setprecision(0) << nps << '\n';
        std::cout << "-------------------------\n";
    }

    return 0;
}