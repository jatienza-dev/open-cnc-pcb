#include "../src/core/GcodeTransform.h"

#include <QtTest>
#include <cmath>

class GcodeTransformTests final : public QObject {
    Q_OBJECT
private slots:
    void transformsXYAndRotatesArcOffsetsOnly() {
        GcodeMove move;
        move.command = GcodeCommand::ClockwiseArc;
        move.x = 2.0; move.y = 3.0; move.z = -0.8; move.feed = 150.0; move.i = 1.0; move.j = 0.0;
        const auto transformed = GcodeTransform::fromComponents(3.141592653589793 / 2.0, 10.0, 20.0)
            .apply(move);
        QVERIFY(std::abs(*transformed.x - 7.0) < 1e-8);
        QVERIFY(std::abs(*transformed.y - 22.0) < 1e-8);
        QVERIFY(std::abs(*transformed.i) < 1e-8);
        QVERIFY(std::abs(*transformed.j - 1.0) < 1e-8);
        QCOMPARE(transformed.z.value(), -0.8);
        QCOMPARE(transformed.feed.value(), 150.0);
    }
};

QTEST_APPLESS_MAIN(GcodeTransformTests)
#include "test_transform.moc"
