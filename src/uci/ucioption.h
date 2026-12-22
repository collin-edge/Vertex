#pragma once

#include <variant>
#include <vector>
#include <string>
#include <algorithm>

#include "status.h"

using OptionValue = std::variant<bool, int, std::string>;

enum class OptionType
{
    CHECK,
    SPIN,
    COMBO,
    BUTTON,
    STRING
};

inline constexpr OptionType CHECK = OptionType::CHECK;
inline constexpr OptionType SPIN = OptionType::SPIN;
inline constexpr OptionType COMBO = OptionType::COMBO;
inline constexpr OptionType BUTTON = OptionType::BUTTON;
inline constexpr OptionType STRING = OptionType::STRING;

struct UCIOption
{
    std::string name;
    OptionType type;

    OptionValue defaultValue;
    OptionValue currentValue;

    int min = 0;
    int max = 0;

    std::vector<std::string> vars;

    UCIOption(std::string name, OptionType type) : name(name), type(type) {};

    UCIOption(std::string name, OptionType type, OptionValue defaultValue, int min = 0, int max = 0, std::vector<std::string> vars = {})
    : name(name), type(type), defaultValue(defaultValue), currentValue(defaultValue), min(min), max(max), vars(vars) {};

    Status updateValue(const OptionValue& value)
    {
        switch (type)
        {
            case CHECK:
                if (!std::holds_alternative<bool>(value))
                    return Status::error("Not an accepted value!");
                break;
            case SPIN:
            {
                if (!std::holds_alternative<int>(value))
                    return Status::error("Not an accepted value!");

                int number = std::get<int>(value);

                if (number < min || number > max)
                    return Status::error("Out of bounds!");

                break;
            }
            case COMBO:
            {
                if (!std::holds_alternative<std::string>(value))
                    return Status::error("Not an accepted value!");

                const std::string& selection = std::get<std::string>(value);

                if (std::find(vars.begin(), vars.end(), selection) == vars.end())
                    return Status::error("Not in accepted list!");

                break;
            }
            case STRING:
                if (!std::holds_alternative<std::string>(value))
                    return Status::error("Not an accepted value!");
                break;
            case BUTTON:
                return Status::error(""); // this shouldn't happen
        }

        currentValue = value;
        return Status::success();
    }
};