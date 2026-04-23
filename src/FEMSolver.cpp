#include "thermacad/FEMSolver.hpp"

#include <algorithm>

#include "thermacad/CoolingModel.hpp"
#include "thermacad/PCBModel.hpp"

namespace thermacad {

namespace {

double grid_average(const Grid& grid) {
    double total = 0.0;
    std::size_t cells = 0;
    for (const auto& row : grid) {
        for (double value : row) {
            total += value;
            ++cells;
        }
    }
    return cells == 0 ? 0.0 : total / static_cast<double>(cells);
}

double grid_peak(const Grid& grid) {
    double peak = 0.0;
    for (const auto& row : grid) {
        for (double value : row) {
            peak = std::max(peak, value);
        }
    }
    return peak;
}

} // namespace

FEMResult FEMSolver::solve(const SimulationCase& simulation_case) const {
    FEMResult result;
    result.enabled = simulation_case.fem.enabled;
    result.mesh_type = simulation_case.fem.mesh_type;
    result.iterations = simulation_case.fem.iterations;

    if (!simulation_case.fem.enabled) {
        return result;
    }

    const auto rows = simulation_case.grid.rows;
    const auto cols = simulation_case.grid.cols;
    const auto ambient = simulation_case.grid.ambient_temperature;

    Grid conductivity = make_grid(rows, cols, simulation_case.grid.default_conductivity);
    Grid heat_capacity = make_grid(rows, cols, simulation_case.grid.default_heat_capacity);
    Grid heat_sources = make_grid(rows, cols, 0.0);

    PCBModel pcb_model;
    pcb_model.apply_materials(simulation_case, conductivity, heat_capacity, heat_sources);

    CoolingModel cooling_model;
    const auto cooling_field = cooling_model.build(simulation_case);

    Grid nodes = make_grid(rows, cols, ambient);

    for (std::size_t iteration = 0; iteration < simulation_case.fem.iterations; ++iteration) {
        for (std::size_t row = 0; row < rows; ++row) {
            for (std::size_t col = 0; col < cols; ++col) {
                double weighted_sum = 0.0;
                double total_weight = 0.0;

                const auto visit_neighbor = [&](std::size_t neighbor_row, std::size_t neighbor_col, double weight) {
                    weighted_sum += nodes[neighbor_row][neighbor_col] * weight;
                    total_weight += weight;
                };

                if (row > 0) {
                    visit_neighbor(row - 1, col, conductivity[row][col]);
                }
                if (row + 1 < rows) {
                    visit_neighbor(row + 1, col, conductivity[row][col]);
                }
                if (col > 0) {
                    visit_neighbor(row, col - 1, conductivity[row][col]);
                }
                if (col + 1 < cols) {
                    visit_neighbor(row, col + 1, conductivity[row][col]);
                }

                if (simulation_case.fem.mesh_type == "triangular") {
                    if (row > 0 && col > 0) {
                        visit_neighbor(row - 1, col - 1, 0.5 * conductivity[row][col]);
                    }
                    if (row + 1 < rows && col + 1 < cols) {
                        visit_neighbor(row + 1, col + 1, 0.5 * conductivity[row][col]);
                    }
                }

                const auto cooling = cooling_field.cooling_coeff[row][col];
                const auto source = heat_sources[row][col] * 4.0;
                const auto denominator = std::max(0.1, total_weight + cooling);
                const auto relaxed =
                    (weighted_sum + cooling * ambient + source) / denominator;

                nodes[row][col] = nodes[row][col] * (1.0 - simulation_case.fem.relaxation) +
                                  relaxed * simulation_case.fem.relaxation;
            }
        }
    }

    result.node_temperatures = nodes;
    result.average_temperature = grid_average(nodes);
    result.peak_temperature = grid_peak(nodes);
    return result;
}

} // namespace thermacad
