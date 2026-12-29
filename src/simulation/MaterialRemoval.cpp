#include "MaterialRemoval.h"

#include <algorithm>
#include <cmath>

void MaterialRemoval::cutSegment(StockModel& stock, double x0, double y0, double x1, double y1,
                                 double depthZ, double toolDiameterMm) {
    if (toolDiameterMm <= 0.0) return;
    const double radius = toolDiameterMm * 0.5;
    const double cell = stock.cellSize();
    const int steps = std::max(1, static_cast<int>(std::ceil(std::hypot(x1 - x0, y1 - y0) / (cell * 0.5))));
    for (int step = 0; step <= steps; ++step) {
        const double t = static_cast<double>(step) / steps;
        const double x = x0 + (x1 - x0) * t;
        const double y = y0 + (y1 - y0) * t;
        int centerX = 0, centerY = 0;
        if (!stock.cellFor(x, y, centerX, centerY)) continue;
        const int radiusCells = static_cast<int>(std::ceil(radius / cell));
        for (int row = centerY - radiusCells; row <= centerY + radiusCells; ++row)
            for (int col = centerX - radiusCells; col <= centerX + radiusCells; ++col) {
                const double cx = (col + 0.5) * cell;
                const double cy = (row + 0.5) * cell;
                if (std::hypot(cx - x, cy - y) <= radius) stock.setMin(col, row, depthZ);
            }
    }
}
