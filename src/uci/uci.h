#pragma once

// the actual uci implementation

#include <vector>
#include <unordered_map>
#include "../chess/position.h"
#include "status.h"
#include "ucioption.h"
#include "ucio.h"

struct UCI
{
private:
    Position position;
    bool initPosition = false;
    std::vector<UCIOption> options;

    using CommandHandler = Status(UCI::*)(std::istringstream&);
    std::unordered_map<std::string, CommandHandler> commands;

    Status parseCommand(const std::string& line);

    Status handleUCI(std::istringstream& args);
    Status handleIsReady(std::istringstream& args);
    Status handleSetOption(std::istringstream& args);
    Status handlePosition(std::istringstream& args);
    Status handleGo(std::istringstream& args);
    Status handleStop(std::istringstream& args);
    Status handleQuit(std::istringstream& args);

    Status handlePERFT(std::istringstream& args);

public:
    UCI(); 
    Status run();
};