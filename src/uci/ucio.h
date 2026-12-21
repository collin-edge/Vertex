#pragma once

// UCI OUTPUT

#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>
#include <variant>
#include <utility>

#include "../chess/types.h"
#include "../chess/moves.h"

#include "ucioption.h"

/*
    Use cases for UCIO::send() would be like:
    UCIO::send("info", {
        {"depth", 12},
        {"pv", "e2e4", "e7e5", "g1f3", "b8c6"}
    });
*/

namespace UCIO
{
    using OValue = std::variant<std::string, int, double>;

    struct OArg
    {
        std::string name;
        std::vector<OValue> values;

        template<typename... Args>
        OArg(std::string name, Args&&... args) : name(std::move(name))
        {
            (values.emplace_back(std::forward<Args>(args)), ...);
        }
    };

    inline void send(std::string_view keyword, const std::vector<OArg>& arguments = {})
    {
        std::ostringstream output;

        output << keyword;

        for (const auto& arg : arguments)
        {
            if (!arg.name.empty())
                output << ' ' << arg.name;

            for (const auto& value : arg.values)
            {
                output << ' ';

                std::visit(
                    [&output](const auto& v)
                    {
                        output << v;
                    },
                    value
                );
            }
        }

        std::cout << output.str() << '\n' << std::flush;
    }

    inline void sendOption(const UCIOption& option)
    {
        std::vector<OArg> arguments;

        arguments.emplace_back("name", option.name);

        switch (option.type)
        {
            case OptionType::CHECK:
                arguments.emplace_back("type", "check");
                arguments.emplace_back("default", std::get<bool>(option.defaultValue) ? "true" : "false");
                break;

            case OptionType::SPIN:
                arguments.emplace_back("type", "spin");
                arguments.emplace_back("default", std::get<int>(option.defaultValue));
                arguments.emplace_back("min", option.min);
                arguments.emplace_back("max", option.max);
                break;

            case OptionType::COMBO:
                arguments.emplace_back("type", "combo");
                arguments.emplace_back("default", std::get<std::string>(option.defaultValue));

                for (const auto& var : option.vars)
                    arguments.emplace_back("var", var);

                break;

            case OptionType::BUTTON:
                arguments.emplace_back("type", "button");
                break;

            case OptionType::STRING:
                arguments.emplace_back("type", "string");
                arguments.emplace_back("default", std::get<std::string>(option.defaultValue));
                break;
        }

        send("option", arguments);
    }

    // functions that corresspond to the possible Engine-to-GUI responses

    inline void handshake(const std::vector<UCIOption>& options)
    {
        send("id", {{"name", "Vertex 2"}});
        send("id", {{"author", "Collin Edge"}});

        for (const auto& option : options)
            sendOption(option);

        send("uciok");
    }

    inline void bestMove(std::string_view move)
    {
        send("bestmove", {{"", std::string(move)}});
    }

    inline void bestMove(std::string_view move, std::string_view ponder)
    {
        send("bestmove", {{"", std::string(move)}, {"ponder", std::string(ponder)}});
    }
}

// for converting squares and moves to coordinate notation that UCI requires

namespace UCINotation
{
    inline std::string squareToString(Square square)
    {
        char file = 'a' + (static_cast<int>(square) % 8);
        char rank = '1' + (static_cast<int>(square) / 8);

        return {file, rank};
    }

    inline Square stringToSquare(std::string_view square)
    {
        int file = square[0] - 'a';
        int rank = square[1] - '1';

        return static_cast<Square>(rank * 8 + file);
    }

    inline std::string moveToString(Move move)
    {
        Square from = MovePacker::getStart(move);
        Square to = MovePacker::getEnd(move);

        std::string result = squareToString(from) + squareToString(to);

        auto flag = MovePacker::getFlag(move);

        if (MovePacker::isPromotion(flag))
        {
            switch (MovePacker::promotedPiece(flag))
            {
                case PType::KNIGHT: result += 'n'; break;
                case PType::BISHOP: result += 'b'; break;
                case PType::ROOK: result += 'r'; break;
                case PType::QUEEN: result += 'q'; break;
                default: break;
            }
        }

        return result;
    }

    inline Move stringToMove(std::string m)
    {
        Square from = stringToSquare(m.substr(0, 2));
        Square end = stringToSquare(m.substr(2, 2));
        auto flag = MovePacker::Flag::NONE;

        if (m.size() == 5)
        {
            if (m[4] == 'n') flag == MovePacker::Flag::KNIGHT;
            if (m[4] == 'b') flag == MovePacker::Flag::BISHOP;
            if (m[4] == 'r') flag == MovePacker::Flag::ROOK;
            if (m[4] == 'q') flag == MovePacker::Flag::QUEEN;
        }

        return MovePacker::encodeMove(from, end, flag);
    }
}