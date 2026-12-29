#include "StockModel.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
int gridDimension(double size, double cell) {
    if (size <= 0.0 || cell <= 0.0) throw std::invalid_argument("Stock dimensions must be positive");
    return static_cast<int>(std::ceil(size / cell));
}
}

StockModel::StockModel(double widthMm, double heightMm, double cellMm)
    : widthMm_(widthMm), heightMm_(heightMm), cellMm_(cellMm),
      columns_(gridDimension(widthMm, cellMm)),
      rows_(gridDimension(heightMm, cellMm)),
      heights_(static_cast<std::size_t>(columns_) * rows_, 0.0) {
}

void StockModel::reset(double surfaceZ) { std::fill(heights_.begin(), heights_.end(), surfaceZ); }
double StockModel::at(int column, int row) const {
    if (column < 0 || row < 0 || column >= columns_ || row >= rows_) throw std::out_of_range("Stock cell");
    return heights_[static_cast<std::size_t>(row) * columns_ + column];
}
void StockModel::setMin(int column, int row, double z) {
    if (column < 0 || row < 0 || column >= columns_ || row >= rows_) return;
    auto& value = heights_[static_cast<std::size_t>(row) * columns_ + column];
    value = std::min(value, z);
}
bool StockModel::cellFor(double x, double y, int& column, int& row) const {
    column = static_cast<int>(std::floor(x / cellMm_));
    row = static_cast<int>(std::floor(y / cellMm_));
    return column >= 0 && row >= 0 && column < columns_ && row < rows_;
}
