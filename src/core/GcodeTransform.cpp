#include "GcodeTransform.h"

#include <cmath>

GcodeTransform::GcodeTransform(const cv::Matx23d& affine) : affine_(affine) {}

GcodeTransform GcodeTransform::fromComponents(double rotationRadians, double tx, double ty, double scale) {
    const double c = std::cos(rotationRadians) * scale;
    const double s = std::sin(rotationRadians) * scale;
    return GcodeTransform(cv::Matx23d(c, -s, tx, s, c, ty));
}

GcodeMove GcodeTransform::apply(const GcodeMove& source) const {
    GcodeMove result = source;
    if (!source.isMotion()) return result;
    const double x = source.x.value_or(0.0);
    const double y = source.y.value_or(0.0);
    const double transformedX = affine_(0, 0) * x + affine_(0, 1) * y + affine_(0, 2);
    const double transformedY = affine_(1, 0) * x + affine_(1, 1) * y + affine_(1, 2);
    if (source.x) result.x = transformedX;
    if (source.y) result.y = transformedY;
    if (source.i || source.j) {
        const double i = source.i.value_or(0.0);
        const double j = source.j.value_or(0.0);
        if (source.i) result.i = affine_(0, 0) * i + affine_(0, 1) * j;
        if (source.j) result.j = affine_(1, 0) * i + affine_(1, 1) * j;
    }
    return result;
}

std::vector<GcodeMove> GcodeTransform::apply(const std::vector<GcodeMove>& moves) const {
    std::vector<GcodeMove> result;
    result.reserve(moves.size());
    for (const auto& move : moves) result.push_back(apply(move));
    return result;
}
