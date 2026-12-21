#pragma once

#include <string>

struct Status
{
    enum class Code
    {
        SUCCESS,
        QUIT, // if it should shut down the program normally with no error
        ERROR,
        FATAL
    };

    Code code = Code::SUCCESS;
    std::string message;

    static Status success()
    {
        return {};
    }

    static Status quit()
    {
        return {Code::QUIT, ""};
    }

    static Status error(std::string message)
    {
        return {Code::ERROR, std::move(message)};
    }

    static Status fatal(std::string message)
    {
        return {Code::FATAL, std::move(message)};
    }

    bool successful() const
    {
        return code == Code::SUCCESS;
    }

    bool shutdown() const
    {
        return code == Code::QUIT;
    }

    bool fatal() const
    {
        return code == Code::FATAL;
    }
};