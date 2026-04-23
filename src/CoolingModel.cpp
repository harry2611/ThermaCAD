#include "thermacad/CoolingModel.hpp"

#include <algorithm>

namespace thermacad {

CoolingField CoolingModel::build(const SimulationCase& simulation_case) const {
    const auto rows = simulation_case.grid.rows;
    const auto cols = simulation_case.grid.cols;

    CoolingField field {
        make_grid(rows, cols, 0.0),
        make_grid(rows, cols, 0.0),
        make_grid(rows, cols, 0.0),
    };

    for (std::size_t row = 0; row < rows; ++row) {
        for (std::size_t col = 0; col < cols; ++col) {
            const bool is_boundary = row == 0 || col == 0 || row + 1 == rows || col + 1 == cols;
            if (is_boundary) {
                field.cooling_coeff[row][col] += simulation_case.cooling.boundary_coefficient;
            }
        }
    }

    for (const auto& zone : simulation_case.cooling.velocity_zones) {
        const auto row_end = std::min(rows, zone.row1 + 1);
        const auto col_end = std::min(cols, zone.col1 + 1);
        for (std::size_t row = zone.row0; row < row_end; ++row) {
            for (std::size_t col = zone.col0; col < col_end; ++col) {
                field.cooling_coeff[row][col] += zone.cooling_factor;
                field.velocity_x[row][col] += zone.velocity_x;
                field.velocity_y[row][col] += zone.velocity_y;
            }
        }
    }

    for (const auto& fan : simulation_case.cooling.fans) {
        const auto row_start = fan.row > fan.radius ? fan.row - fan.radius : 0U;
        const auto col_start = fan.col > fan.radius ? fan.col - fan.radius : 0U;
        const auto row_end = std::min(rows, fan.row + fan.radius + 1);
        const auto col_end = std::min(cols, fan.col + fan.radius + 1);

        const auto angle_radians = fan.angle_deg * 3.14159265358979323846 / 180.0;
        const auto direction_x = std::cos(angle_radians);
        const auto direction_y = std::sin(angle_radians);

        for (std::size_t row = row_start; row < row_end; ++row) {
            for (std::size_t col = col_start; col < col_end; ++col) {
                const auto radial_distance = distance(row, col, fan.row, fan.col);
                if (radial_distance > static_cast<double>(fan.radius)) {
                    continue;
                }
                const auto influence =
                    1.0 - radial_distance / static_cast<double>(std::max<std::size_t>(1, fan.radius));
                field.cooling_coeff[row][col] += fan.strength * std::max(0.1, influence);
                field.velocity_x[row][col] += direction_x * fan.strength * influence;
                field.velocity_y[row][col] += direction_y * fan.strength * influence;
            }
        }
    }

    return field;
}

} // namespace thermacad
