#pragma once

#include "StockModel.h"

class MaterialRemoval {
public:
    static void cutSegment(StockModel& stock, double x0, double y0, double x1, double y1,
                           double depthZ, double toolDiameterMm);
};
