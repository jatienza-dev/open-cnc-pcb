#include "GcodeWriter.h"

#include <iomanip>
#include <sstream>

namespace {
void appendWord(std::ostringstream& out, char letter, const std::optional<double>& value) {
    if (value) out << ' ' << letter << std::fixed << std::setprecision(4) << *value;
}
}

std::string GcodeWriter::writeMove(const GcodeMove& move) {
    if (!move.isMotion()) return move.originalLine;
    std::ostringstream out;
    switch (move.command) {
    case GcodeCommand::Rapid: out << "G0"; break;
    case GcodeCommand::Linear: out << "G1"; break;
    case GcodeCommand::ClockwiseArc: out << "G2"; break;
    case GcodeCommand::CounterClockwiseArc: out << "G3"; break;
    case GcodeCommand::Other: return move.originalLine;
    }
    if (!move.rawUnrecognized.empty()) out << ' ' << move.rawUnrecognized;
    appendWord(out, 'X', move.x);
    appendWord(out, 'Y', move.y);
    appendWord(out, 'Z', move.z);
    appendWord(out, 'I', move.i);
    appendWord(out, 'J', move.j);
    appendWord(out, 'F', move.feed);
    if (!move.rawComment.empty()) out << ' ' << move.rawComment;
    return out.str();
}

std::string GcodeWriter::write(const std::vector<GcodeMove>& moves) {
    std::ostringstream out;
    for (std::size_t i = 0; i < moves.size(); ++i) {
        out << writeMove(moves[i]);
        if (i + 1 < moves.size()) out << '\n';
    }
    return out.str();
}
