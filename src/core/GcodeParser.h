#pragma once

#include "GcodeMove.h"
#include <string>
#include <vector>

class GcodeParser {
public:
    static std::vector<GcodeMove> parse(const std::string& text);
};
