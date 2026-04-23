#include "thermacad/ThermalGrid.hpp"

#include <limits>
#include <numeric>

#include "thermacad/Parallel.hpp"

namespace thermacad {

namespace {

struct GridStats {
    double peak {0.0};
    double average {0.0};
    double minimum {0.0};
    std::size_t hottest_row {0};
    std::size_t hottest_col {0};
};

GridStats compute_stats(const Grid& grid) {
    GridStats stats;
    stats.minimum = std::numeric_limits<double>::max();

    double total = 0.0;
    std::size_t cells = 0;
    for (std::size_t row = 0; row < grid.size(); ++row) {
        for (std::size_t col = 0; col < grid[row].size(); ++col) {
            const auto value = grid[row][col];
            total += value;
            ++cells;
            if (value > stats.peak) {
                stats.peak = value;
                stats.hottest_row = row;
                stats.hottest_col = col;
            }
            if (value < stats.minimum) {
                stats.minimum = value;
            }
        }
    }

    stats.average = cells == 0 ? 0.0 : total / static_cast<double>(cells);
    if (stats.minimum == std::numeric_limits<double>::max()) {
        stats.minimum = 0.0;
    }
    return stats;
}

void append_snapshot(TransientResult& result, const Grid& grid, std::size_t step) {
    result.snapshots.push_back(grid);
    result.snapshot_steps.push_back(step);
}

} // namespace

TransientResult ThermalGridSimulator::run(
    const SimulationCase& simulation_case,
    const std::size_t thread_count,
    const std::size_t step_override) const {
    const auto rows = simulation_case.grid.rows;
    const auto cols = simulation_case.grid.cols;
    const auto steps = step_override == 0 ? simulation_case.grid.steps : step_override;
    const auto dt = simulation_case.grid.time_step;
    const auto ambient = simulation_case.grid.ambient_temperature;

    Grid current = make_grid(rows, cols, simulation_case.grid.base_temperature);
    Grid next = current;
    Grid conductivity = make_grid(rows, cols, simulation_case.grid.default_conductivity);
    Grid heat_capacity = make_grid(rows, cols, simulation_case.grid.default_heat_capacity);
    Grid heat_sources = make_grid(rows, cols, 0.0);

    PCBModel pcb_model;
    pcb_model.apply_materials(simulation_case, conductivity, heat_capacity, heat_sources);

    CoolingModel cooling_model;
    const auto cooling_field = cooling_model.build(simulation_case);

    TransientResult result;
    append_snapshot(result, current, 0);

    const auto initial_stats = compute_stats(current);
    result.peak_temperature_series.push_back(initial_stats.peak);
    result.average_temperature_series.push_back(initial_stats.average);
    result.time_series.push_back(0.0);

    for (std::size_t step = 1; step <= steps; ++step) {
        parallel_for_rows(rows, thread_count, [&](const std::size_t start_row, const std::size_t end_row) {
            for (std::size_t row = start_row; row < end_row; ++row) {
                for (std::size_t col = 0; col < cols; ++col) {
                    const auto temp = current[row][col];
                    const auto north = current[row == 0 ? row : row - 1][col];
                    const auto south = current[row + 1 == rows ? row : row + 1][col];
                    const auto west = current[row][col == 0 ? col : col - 1];
                    const auto east = current[row][col + 1 == cols ? col : col + 1];

                    const auto laplacian = north + south + west + east - 4.0 * temp;
                    const auto capacity = std::max(0.2, heat_capacity[row][col]);
                    const auto alpha = simulation_case.grid.diffusion_alpha * conductivity[row][col] / capacity;
                    const auto source_term = heat_sources[row][col] / capacity;

                    const auto velocity_x = cooling_field.velocity_x[row][col];
                    const auto velocity_y = cooling_field.velocity_y[row][col];
                    const auto advection_x = velocity_x >= 0.0 ? (temp - west) : (east - temp);
                    const auto advection_y = velocity_y >= 0.0 ? (temp - north) : (south - temp);
                    const auto advection = -0.22 * (velocity_x * advection_x + velocity_y * advection_y);
                    const auto cooling = cooling_field.cooling_coeff[row][col] * (temp - ambient);

                    const auto updated = temp + dt * (alpha * laplacian + source_term + advection - cooling);
                    next[row][col] = std::max(ambient, updated);
                }
            }
        });

        current.swap(next);
        const auto stats = compute_stats(current);
        result.peak_temperature_series.push_back(stats.peak);
        result.average_temperature_series.push_back(stats.average);
        result.time_series.push_back(static_cast<double>(step) * dt);

        if (step % simulation_case.grid.snapshot_interval == 0 || step == steps) {
            append_snapshot(result, current, step);
        }
    }

    const auto final_stats = compute_stats(current);
    result.final_temperature = current;
    result.peak_temperature = final_stats.peak;
    result.average_temperature = final_stats.average;
    result.min_temperature = final_stats.minimum;
    result.hottest_row = final_stats.hottest_row;
    result.hottest_col = final_stats.hottest_col;
    result.alerts = build_alerts(simulation_case, result);
    return result;
}

std::vector<std::string> ThermalGridSimulator::build_alerts(
    const SimulationCase& simulation_case,
    const TransientResult& result) const {
    std::vector<std::string> alerts;
    const auto ambient = simulation_case.grid.ambient_temperature;

    if (result.peak_temperature >= ambient + 55.0) {
        alerts.push_back("Critical hotspot threshold exceeded: peak temperature is more than 55 C above ambient.");
    } else if (result.peak_temperature >= ambient + 40.0) {
        alerts.push_back("Warning: localized hotspot is more than 40 C above ambient.");
    }

    if (result.average_temperature >= ambient + 20.0) {
        alerts.push_back("Board-wide thermal loading is elevated; average temperature is more than 20 C above ambient.");
    }

    if (!result.peak_temperature_series.empty()) {
        const auto start_peak = result.peak_temperature_series.front();
        const auto end_peak = result.peak_temperature_series.back();
        if (end_peak - start_peak > 25.0) {
            alerts.push_back("Thermal ramp is steep; peak temperature rose by more than 25 C during the transient.");
        }
    }

    if (result.hottest_row == 0 || result.hottest_col == 0 || result.hottest_row + 1 == simulation_case.grid.rows ||
        result.hottest_col + 1 == simulation_case.grid.cols) {
        alerts.push_back("The hottest cell is touching a boundary, suggesting enclosure or airflow constraints near the edge.");
    }

    if (alerts.empty()) {
        alerts.push_back("No critical thermal alerts detected for the current scenario.");
    }

    return alerts;
}

} // namespace thermacad
