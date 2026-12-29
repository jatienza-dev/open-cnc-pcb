#pragma once

#include <optional>
#include <string>

enum class GcodeCommand { Rapid, Linear, ClockwiseArc, CounterClockwiseArc, Other };

struct GcodeMove {
    GcodeCommand command = GcodeCommand::Other;
    std::optional<double> x;
    std::optional<double> y;
    std::optional<double> z;
    std::optional<double> feed;
    std::optional<double> i;
    std::optional<double> j;
    std::string rawComment;
    std::string rawUnrecognized;
    std::string originalLine;
    std::string commandText;

    bool isMotion() const noexcept { return command != GcodeCommand::Other; }
};
