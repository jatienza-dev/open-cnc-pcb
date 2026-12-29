#pragma once

#include "GcodeMove.h"
#include <string>
#include <vector>

class GcodeWriter {
public:
    static std::string write(const std::vector<GcodeMove>& moves);
    static std::string writeMove(const GcodeMove& move);
};
