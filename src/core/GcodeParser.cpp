#include "GcodeParser.h"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <utility>

namespace {
std::string trim(std::string value) {
    const auto first = std::find_if_not(value.begin(), value.end(),
        [](unsigned char ch) { return std::isspace(ch) != 0; });
    const auto last = std::find_if_not(value.rbegin(), value.rend(),
        [](unsigned char ch) { return std::isspace(ch) != 0; }).base();
    return first < last ? std::string(first, last) : std::string{};
}

bool parseNumber(const std::string& line, std::size_t& pos, double& value) {
    const std::size_t begin = pos;
    if (pos < line.size() && (line[pos] == '+' || line[pos] == '-')) ++pos;
    bool digit = false;
    while (pos < line.size() && std::isdigit(static_cast<unsigned char>(line[pos]))) {
        digit = true;
        ++pos;
    }
    if (pos < line.size() && line[pos] == '.') {
        ++pos;
        while (pos < line.size() && std::isdigit(static_cast<unsigned char>(line[pos]))) {
            digit = true;
            ++pos;
        }
    }
    if (!digit) {
        pos = begin;
        return false;
    }
    try {
        value = std::stod(line.substr(begin, pos - begin));
        return true;
    } catch (const std::exception&) {
        pos = begin;
        return false;
    }
}
}

std::vector<GcodeMove> GcodeParser::parse(const std::string& text) {
    std::vector<GcodeMove> result;
    std::istringstream input(text);
    std::string line;
    while (std::getline(input, line)) {
        GcodeMove move;
        move.originalLine = line;
        std::string code = line;
        const auto semicolon = code.find(';');
        if (semicolon != std::string::npos) {
            move.rawComment = code.substr(semicolon);
            code.erase(semicolon);
        }
        std::string parenthesized;
        bool inComment = false;
        std::string executable;
        for (char ch : code) {
            if (ch == '(') inComment = true;
            if (inComment) parenthesized += ch;
            else executable += ch;
            if (ch == ')' && inComment) inComment = false;
        }
        if (!parenthesized.empty()) {
            if (!move.rawComment.empty()) move.rawComment += ' ';
            move.rawComment += parenthesized;
        }
        code = std::move(executable);
        code = trim(code);
        if (code.empty()) {
            move.command = GcodeCommand::Other;
            result.push_back(std::move(move));
            continue;
        }

        bool hasMotion = false;
        std::size_t pos = 0;
        while (pos < code.size()) {
            while (pos < code.size() &&
                   (std::isspace(static_cast<unsigned char>(code[pos])) || code[pos] == '*')) ++pos;
            if (pos >= code.size()) break;
            if (!std::isalpha(static_cast<unsigned char>(code[pos]))) {
                ++pos;
                continue;
            }
            const char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(code[pos++])));
            const std::size_t numberStart = pos;
            double value = 0.0;
            if (!parseNumber(code, pos, value)) {
                while (pos < code.size() && !std::isspace(static_cast<unsigned char>(code[pos]))) ++pos;
                continue;
            }
            if (letter == 'G' && (value == 0.0 || value == 1.0 || value == 2.0 || value == 3.0)) {
                move.command = value == 0.0 ? GcodeCommand::Rapid :
                    value == 1.0 ? GcodeCommand::Linear :
                    value == 2.0 ? GcodeCommand::ClockwiseArc : GcodeCommand::CounterClockwiseArc;
                move.commandText = "G" + std::to_string(value);
                hasMotion = true;
            } else if (letter == 'X') move.x = value;
            else if (letter == 'Y') move.y = value;
            else if (letter == 'Z') move.z = value;
            else if (letter == 'F') move.feed = value;
            else if (letter == 'I') move.i = value;
            else if (letter == 'J') move.j = value;
            else {
                if (!move.rawUnrecognized.empty()) move.rawUnrecognized += ' ';
                move.rawUnrecognized += letter + code.substr(numberStart, pos - numberStart);
            }
        }
        if (!hasMotion) {
            move.command = GcodeCommand::Other;
            move.commandText.clear();
        }
        result.push_back(std::move(move));
    }
    return result;
}
