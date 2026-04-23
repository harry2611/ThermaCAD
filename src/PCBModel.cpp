#include "thermacad/PCBModel.hpp"

#include <algorithm>

namespace thermacad {

void PCBModel::apply_materials(
    const SimulationCase& simulation_case,
    Grid& conductivity,
    Grid& heat_capacity,
    Grid& heat_sources) const {
    const auto rows = simulation_case.grid.rows;
    const auto cols = simulation_case.grid.cols;

    for (const auto& copper_zone : simulation_case.copper_zones) {
        const auto row_end = std::min(rows, copper_zone.row1 + 1);
        const auto col_end = std::min(cols, copper_zone.col1 + 1);
        for (std::size_t row = copper_zone.row0; row < row_end; ++row) {
            for (std::size_t col = copper_zone.col0; col < col_end; ++col) {
                conductivity[row][col] *= copper_zone.conductivity_multiplier;
            }
        }
    }

    for (const auto& component : simulation_case.components) {
        const auto row_end = std::min(rows, component.row + component.height);
        const auto col_end = std::min(cols, component.col + component.width);
        for (std::size_t row = component.row; row < row_end; ++row) {
            for (std::size_t col = component.col; col < col_end; ++col) {
                heat_sources[row][col] += component.power_density;
                conductivity[row][col] *= component.conductivity_multiplier;
                heat_capacity[row][col] *= component.heat_capacity_multiplier;
            }
        }
    }

    for (const auto& hotspot : simulation_case.chip_hotspots) {
        const auto row_start = hotspot.row > hotspot.radius ? hotspot.row - hotspot.radius : 0U;
        const auto col_start = hotspot.col > hotspot.radius ? hotspot.col - hotspot.radius : 0U;
        const auto row_end = std::min(rows, hotspot.row + hotspot.radius + 1);
        const auto col_end = std::min(cols, hotspot.col + hotspot.radius + 1);
        for (std::size_t row = row_start; row < row_end; ++row) {
            for (std::size_t col = col_start; col < col_end; ++col) {
                const auto radial_distance = distance(row, col, hotspot.row, hotspot.col);
                if (radial_distance > static_cast<double>(hotspot.radius)) {
                    continue;
                }
                const auto normalized = 1.0 - radial_distance / static_cast<double>(std::max<std::size_t>(1, hotspot.radius));
                heat_sources[row][col] += hotspot.power * std::max(0.15, normalized);
                conductivity[row][col] *= 1.08;
            }
        }
    }
}

} // namespace thermacad
