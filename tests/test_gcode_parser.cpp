#include "../src/core/GcodeParser.h"
#include "../src/core/GcodeWriter.h"

#include <QtTest>

class GcodeParserTests final : public QObject {
    Q_OBJECT
private slots:
    void parsesMotionCommentsAndArcs() {
        const auto moves = GcodeParser::parse("G1 X1.25 Y-2 Z-0.1 F120 ; trace\nG2 X3 Y4 I1 J0 (arc)\nG90\n");
        QCOMPARE(moves.size(), std::size_t(3));
        QCOMPARE(moves[0].command, GcodeCommand::Linear);
        QCOMPARE(moves[0].x.value(), 1.25);
        QCOMPARE(moves[0].y.value(), -2.0);
        QCOMPARE(QString::fromStdString(moves[0].rawComment), QStringLiteral("; trace"));
        QCOMPARE(moves[1].command, GcodeCommand::ClockwiseArc);
        QCOMPARE(moves[1].i.value(), 1.0);
        QCOMPARE(QString::fromStdString(moves[1].rawComment), QStringLiteral("(arc)"));
        QCOMPARE(moves[2].command, GcodeCommand::Other);
        QCOMPARE(QString::fromStdString(GcodeWriter::writeMove(moves[2])), QStringLiteral("G90"));
    }

    void roundTripsCommentsAndUnrecognizedCodes() {
        const auto moves = GcodeParser::parse("(setup)\nM3 S800\nG1 X10 Y5 M7 ; keep\n");
        QCOMPARE(moves.size(), std::size_t(3));
        const std::string output = GcodeWriter::write(moves);
        QVERIFY(output.find("(setup)") != std::string::npos);
        QVERIFY(output.find("M3 S800") != std::string::npos);
        QVERIFY(output.find("; keep") != std::string::npos);
        QVERIFY(output.find("M7") != std::string::npos);
    }
};

QTEST_APPLESS_MAIN(GcodeParserTests)
#include "test_gcode_parser.moc"
