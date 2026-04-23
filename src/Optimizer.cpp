#include "thermacad/Optimizer.hpp"

#include <utility>

namespace thermacad {

namespace {

std::vector<std::pair<std::size_t, std::size_t>> generate_candidates(
    const SimulationCase& simulation_case,
    const std::size_t width,
    const std::size_t height) {
    std::vector<std::pair<std::size_t, std::size_t>> candidates;
    const auto row_stride = std::max<std::size_t>(1, simulation_case.optimization.row_stride);
    const auto col_stride = std::max<std::size_t>(1, simulation_case.optimization.col_stride);

    for (std::size_t row = 0; row + height <= simulation_case.grid.rows; row += row_stride) {
        for (std::size_t col = 0; col + width <= simulation_case.grid.cols; col += col_stride) {
            candidates.emplace_back(row, col);
            if (candidates.size() >= simulation_case.optimization.max_candidates) {
                return candidates;
            }
        }
    }

    return candidates;
}

std::size_t evaluation_steps(const SimulationCase& simulation_case) {
    if (simulation_case.optimization.evaluation_steps != 0) {
        return simulation_case.optimization.evaluation_steps;
    }
    return std::max<std::size_t>(20, simulation_case.grid.steps / 2);
}

} // namespace

OptimizationResult Optimizer::optimize(
    const SimulationCase& simulation_case,
    const ThermalGridSimulator& simulator,
    const std::size_t thread_count) const {
    OptimizationResult result;
    result.enabled = simulation_case.optimization.enabled;
    if (!simulation_case.optimization.enabled) {
        return result;
    }

    auto best_case = simulation_case;
    const auto eval_steps = evaluation_steps(simulation_case);
    const auto baseline_result = simulator.run(simulation_case, thread_count, eval_steps);
    result.baseline_peak = baseline_result.peak_temperature;
    auto best_peak = baseline_result.peak_temperature;

    if (simulation_case.optimization.optimize_fans) {
        for (std::size_t index = 0; index < best_case.cooling.fans.size(); ++index) {
            auto& fan = best_case.cooling.fans[index];
            if (!fan.movable) {
                continue;
            }

            const auto candidates = generate_candidates(best_case, 1, 1);
            Fan best_fan = fan;

            for (const auto& [row, col] : candidates) {
                auto trial_case = best_case;
                trial_case.cooling.fans[index].row = row;
                trial_case.cooling.fans[index].col = col;

                const auto trial_result = simulator.run(trial_case, thread_count, eval_steps);
                result.evaluated_candidates.push_back(
                    {"fan", fan.name, row, col, trial_result.peak_temperature});
                if (trial_result.peak_temperature < best_peak) {
                    best_peak = trial_result.peak_temperature;
                    best_fan = trial_case.cooling.fans[index];
                }
            }

            fan = best_fan;
            result.chosen_layout.push_back({"fan", fan.name, fan.row, fan.col, best_peak});
        }
    }

    if (simulation_case.optimization.optimize_components) {
        for (std::size_t index = 0; index < best_case.components.size(); ++index) {
            auto& component = best_case.components[index];
            if (!component.movable) {
                continue;
            }

            const auto candidates = generate_candidates(best_case, component.width, component.height);
            Component best_component = component;

            for (const auto& [row, col] : candidates) {
                auto trial_case = best_case;
                trial_case.components[index].row = row;
                trial_case.components[index].col = col;

                const auto trial_result = simulator.run(trial_case, thread_count, eval_steps);
                result.evaluated_candidates.push_back(
                    {"component", component.name, row, col, trial_result.peak_temperature});
                if (trial_result.peak_temperature < best_peak) {
                    best_peak = trial_result.peak_temperature;
                    best_component = trial_case.components[index];
                }
            }

            component = best_component;
            result.chosen_layout.push_back(
                {"component", component.name, component.row, component.col, best_peak});
        }
    }

    result.optimized_peak = best_peak;
    result.improvement = result.baseline_peak - result.optimized_peak;
    return result;
}

} // namespace thermacad
