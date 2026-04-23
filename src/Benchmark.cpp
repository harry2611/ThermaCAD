#include "thermacad/Benchmark.hpp"

#include <algorithm>
#include <chrono>

#include "thermacad/Parallel.hpp"

namespace thermacad {

namespace {

SimulationCase make_benchmark_case(const SimulationCase& input) {
    auto benchmark_case = input;
    const auto min_dimension = std::min(input.grid.rows, input.grid.cols);
    const auto scale =
        min_dimension >= 192 ? 1U
                             : static_cast<unsigned>(
                                   std::max<std::size_t>(2, 192 / std::max<std::size_t>(1, min_dimension)));

    if (scale > 1U) {
        benchmark_case.grid.rows *= scale;
        benchmark_case.grid.cols *= scale;

        for (auto& hotspot : benchmark_case.chip_hotspots) {
            hotspot.row *= scale;
            hotspot.col *= scale;
            hotspot.radius = std::max<std::size_t>(1, hotspot.radius * scale);
        }
        for (auto& component : benchmark_case.components) {
            component.row *= scale;
            component.col *= scale;
            component.width = std::max<std::size_t>(1, component.width * scale);
            component.height = std::max<std::size_t>(1, component.height * scale);
        }
        for (auto& zone : benchmark_case.copper_zones) {
            zone.row0 *= scale;
            zone.row1 = zone.row1 * scale + (scale - 1);
            zone.col0 *= scale;
            zone.col1 = zone.col1 * scale + (scale - 1);
        }
        for (auto& fan : benchmark_case.cooling.fans) {
            fan.row *= scale;
            fan.col *= scale;
            fan.radius = std::max<std::size_t>(1, fan.radius * scale);
        }
        for (auto& zone : benchmark_case.cooling.velocity_zones) {
            zone.row0 *= scale;
            zone.row1 = zone.row1 * scale + (scale - 1);
            zone.col0 *= scale;
            zone.col1 = zone.col1 * scale + (scale - 1);
        }
    }

    benchmark_case.grid.steps = std::max<std::size_t>(input.grid.steps, 320);
    benchmark_case.grid.snapshot_interval = benchmark_case.grid.steps;
    benchmark_case.optimization.enabled = false;
    return benchmark_case;
}

} // namespace

BenchmarkResult Benchmark::compare(
    const SimulationCase& simulation_case,
    const ThermalGridSimulator& simulator,
    const std::size_t preferred_threads) const {
    BenchmarkResult result;
    result.executed = true;
    result.single_thread = 1;
    result.multi_thread = resolve_thread_count(preferred_threads);
    const auto benchmark_case = make_benchmark_case(simulation_case);

    const auto single_start = std::chrono::steady_clock::now();
    simulator.run(benchmark_case, 1);
    const auto single_end = std::chrono::steady_clock::now();
    result.single_thread_ms =
        std::chrono::duration<double, std::milli>(single_end - single_start).count();

    const auto multi_start = std::chrono::steady_clock::now();
    simulator.run(benchmark_case, result.multi_thread);
    const auto multi_end = std::chrono::steady_clock::now();
    result.multi_thread_ms =
        std::chrono::duration<double, std::milli>(multi_end - multi_start).count();

    if (result.multi_thread_ms > 0.0) {
        result.speedup = result.single_thread_ms / result.multi_thread_ms;
    }

    return result;
}

} // namespace thermacad
