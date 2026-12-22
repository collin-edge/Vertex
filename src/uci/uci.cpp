#include "uci.h"

#include "../chess/move_generation/attacks.h"
#include "../chess/perft.h"
#include "../chess/move_generation/movegen.h"
#include <iostream>
#include <string>
#include <sstream>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <iomanip>

UCI::UCI() : options
{
    {"Hash", SPIN, 32, 16, 4096},
    {"Clear Hash", BUTTON},
    {"Threads", SPIN, 1, 1, 16},
    {"MultiPV", SPIN, 1, 1, 16},

    {"UCI_Chess960", CHECK, false},
    {"UCI_ShowWDL", CHECK, false},
}
{
    Zobrist::generate_keys();
    buildBetweenTables();
    buildDiagonals();
    generateKingAttacks();

    commands = {
        // standard UCI commands
        {"uci", &UCI::handleUCI},
        {"isready", &UCI::handleIsReady},
        {"setoption", &UCI::handleSetOption},
        {"position", &UCI::handlePosition},
        {"go", &UCI::handleGo},
        {"stop", &UCI::handleStop},
        {"quit", &UCI::handleQuit},

        // custom stuff
        {"perft", &UCI::handlePERFT},
    };
}

Status UCI::run()
{
    std::string line;

    while (std::getline(std::cin, line))
    {
        Status status = parseCommand(line);

        if (status.fatal())
            return status;

        if (status.shutdown())
            break;

        if (!status.successful())
        {
            std::cerr << "[ERROR]: " << status.message << "\n";
            continue;
        }
    }

    return Status::success();
}

// command parsing

Status UCI::parseCommand(const std::string& line)
{
    std::istringstream stream(line);

    std::string keyword;

    if (!(stream >> keyword))
        return Status::success();

    auto it = commands.find(keyword);

    if (it == commands.end())
    {
        return Status::error("Unknown command: " + keyword);
    }

    return (this->*(it->second))(stream);
}

Status UCI::handleUCI(std::istringstream& args)
{
    UCIO::handshake(options);
    return Status::success();
}

Status UCI::handleIsReady(std::istringstream& args)
{
    return Status::success();
}

Status UCI::handleSetOption(std::istringstream& args)
{
    return Status::success();
}

constexpr std::string_view START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"; 

Status UCI::handlePosition(std::istringstream& args)
{
    Status build;
    Position fakePos;

    std::string keyword;
    std::string fen;

    initPosition = false;

    if (!(args >> keyword))
        return Status::error("Missing position argument");

    if (keyword == "startpos")
    {
        build = fakePos.constructPosition(START_FEN);
    }
    else if (keyword == "fen")
    {
        std::string field;

        for (int i = 0; i < 6; i++)
        {
            if (!(args >> field))
                return Status::error("Incomplete FEN");

            if (i > 0)
                fen += ' ';

            fen += field;
        }

        build = fakePos.constructPosition(fen);
    }
    else
    {
        return Status::error("Unknown position type");
    }

    if (!build.successful())
        return build;

    if (args >> keyword)
    {
        if (keyword != "moves")
            return Status::error("Expected moves keyword");

        std::string moveString;

        while (args >> moveString)
        {
            Move move = UCINotation::stringToMove(moveString);

            MoveList candidates;
            MoveGenerator::generateLegalMoves(candidates, fakePos, {});

            bool legal = false;

            for (Move m : candidates)
            {
                if (UCINotation::moveToString(move) == UCINotation::moveToString(m))
                {
                    fakePos.makeMove(move);
                    legal = true;
                    break;
                }
            }

            if (!legal) return Status::error("Invalid move: " + UCINotation::moveToString(move));
        }
    }

    position = fakePos;
    initPosition = true;
    return Status::success();
}

Status UCI::handleGo(std::istringstream& args)
{
    return Status::success();
}

Status UCI::handleStop(std::istringstream& args)
{
    return Status::success();
}

Status UCI::handleQuit(std::istringstream& args)
{
    return Status::quit();
}

// custom stuff

Status UCI::handlePERFT(std::istringstream& args)
{
    if (!initPosition)
        return Status::error("Position isn't initialized!");
    
    std::string keyword;

    if (!(args >> keyword))
        return Status::error("Missing depth argument!");

    int depth;
    auto[ptr, ec] = std::from_chars(keyword.data(), keyword.data() + keyword.size(), depth);

    if (!(ec == std::errc{} && ptr == keyword.data() + keyword.size()))
    {
        return Status::error("Invalid depth argument!");
    }

    if (depth < 0)
        return Status::error("Negative depth!");

    auto start = std::chrono::steady_clock::now();

    uint64_t nodes = perft(position, depth);

    auto end = std::chrono::steady_clock::now();

    double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

    double nps = elapsed > 0.0 ? nodes / (elapsed / 1000.0) : 0.0;

    std::cerr << "-------------------------\n";
    std::cerr << "Depth: " << depth << '\n';
    std::cerr << "Nodes: " << nodes << '\n';
    std::cerr << "Time:  " << std::fixed << std::setprecision(3) << elapsed << " ms\n";
    std::cerr << "NPS: " << std::fixed << std::setprecision(0) << nps << '\n';
    std::cerr << "-------------------------\n";

    return Status::success();
}