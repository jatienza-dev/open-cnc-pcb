#pragma once

#include <vector>

class StockModel {
public:
    StockModel(double widthMm = 300.0, double heightMm = 180.0, double cellMm = 0.5);
    void reset(double surfaceZ = 0.0);
    int columns() const noexcept { return columns_; }
    int rows() const noexcept { return rows_; }
    double width() const noexcept { return widthMm_; }
    double height() const noexcept { return heightMm_; }
    double cellSize() const noexcept { return cellMm_; }
    double at(int column, int row) const;
    void setMin(int column, int row, double z);
    bool cellFor(double x, double y, int& column, int& row) const;
private:
    double widthMm_, heightMm_, cellMm_;
    int columns_, rows_;
    std::vector<double> heights_;
};
