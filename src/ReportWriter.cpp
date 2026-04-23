#include "thermacad/ReportWriter.hpp"

#include <fstream>
#include <stdexcept>

#include "thermacad/Json.hpp"

namespace thermacad {

namespace {

JsonValue grid_to_json(const Grid& grid) {
    JsonValue::Array rows;
    rows.reserve(grid.size());
    for (const auto& row : grid) {
        JsonValue::Array values;
        values.reserve(row.size());
        for (double value : row) {
            values.emplace_back(value);
        }
        rows.emplace_back(values);
    }
    return JsonValue(rows);
}

JsonValue double_vector_to_json(const std::vector<double>& values) {
    JsonValue::Array array;
    array.reserve(values.size());
    for (double value : values) {
        array.emplace_back(value);
    }
    return JsonValue(array);
}

JsonValue strings_to_json(const std::vector<std::string>& values) {
    JsonValue::Array array;
    array.reserve(values.size());
    for (const auto& value : values) {
        array.emplace_back(value);
    }
    return JsonValue(array);
}

JsonValue hotspots_to_json(const std::vector<Hotspot>& hotspots) {
    JsonValue::Array array;
    for (const auto& hotspot : hotspots) {
        array.emplace_back(JsonValue::Object {
            {"name", hotspot.name},
            {"row", static_cast<double>(hotspot.row)},
            {"col", static_cast<double>(hotspot.col)},
            {"radius", static_cast<double>(hotspot.radius)},
            {"power", hotspot.power},
        });
    }
    return JsonValue(array);
}

JsonValue copper_to_json(const std::vector<CopperZone>& copper_zones) {
    JsonValue::Array array;
    for (const auto& zone : copper_zones) {
        array.emplace_back(JsonValue::Object {
            {"name", zone.name},
            {"row0", static_cast<double>(zone.row0)},
            {"row1", static_cast<double>(zone.row1)},
            {"col0", static_cast<double>(zone.col0)},
            {"col1", static_cast<double>(zone.col1)},
            {"conductivity_multiplier", zone.conductivity_multiplier},
        });
    }
    return JsonValue(array);
}

JsonValue components_to_json(const std::vector<Component>& components) {
    JsonValue::Array array;
    for (const auto& component : components) {
        array.emplace_back(JsonValue::Object {
            {"name", component.name},
            {"row", static_cast<double>(component.row)},
            {"col", static_cast<double>(component.col)},
            {"width", static_cast<double>(component.width)},
            {"height", static_cast<double>(component.height)},
            {"power_density", component.power_density},
            {"conductivity_multiplier", component.conductivity_multiplier},
            {"heat_capacity_multiplier", component.heat_capacity_multiplier},
            {"movable", component.movable},
        });
    }
    return JsonValue(array);
}

JsonValue fans_to_json(const std::vector<Fan>& fans) {
    JsonValue::Array array;
    for (const auto& fan : fans) {
        array.emplace_back(JsonValue::Object {
            {"name", fan.name},
            {"row", static_cast<double>(fan.row)},
            {"col", static_cast<double>(fan.col)},
            {"radius", static_cast<double>(fan.radius)},
            {"strength", fan.strength},
            {"angle_deg", fan.angle_deg},
            {"movable", fan.movable},
        });
    }
    return JsonValue(array);
}

JsonValue velocity_zones_to_json(const std::vector<VelocityZone>& velocity_zones) {
    JsonValue::Array array;
    for (const auto& zone : velocity_zones) {
        array.emplace_back(JsonValue::Object {
            {"name", zone.name},
            {"row0", static_cast<double>(zone.row0)},
            {"row1", static_cast<double>(zone.row1)},
            {"col0", static_cast<double>(zone.col0)},
            {"col1", static_cast<double>(zone.col1)},
            {"cooling_factor", zone.cooling_factor},
            {"velocity_x", zone.velocity_x},
            {"velocity_y", zone.velocity_y},
        });
    }
    return JsonValue(array);
}

JsonValue optimization_candidates_to_json(const std::vector<OptimizationCandidate>& candidates) {
    JsonValue::Array array;
    for (const auto& candidate : candidates) {
        array.emplace_back(JsonValue::Object {
            {"target_type", candidate.target_type},
            {"target_name", candidate.target_name},
            {"row", static_cast<double>(candidate.row)},
            {"col", static_cast<double>(candidate.col)},
            {"peak_temperature", candidate.peak_temperature},
        });
    }
    return JsonValue(array);
}

} // namespace

void ReportWriter::write_json(
    const std::string& output_path,
    const SimulationCase& simulation_case,
    const TransientResult& transient_result,
    const FEMResult& fem_result,
    const OptimizationResult& optimization_result,
    const BenchmarkResult& benchmark_result) const {
    JsonValue::Array snapshots;
    for (std::size_t index = 0; index < transient_result.snapshots.size(); ++index) {
        snapshots.emplace_back(JsonValue::Object {
            {"step", static_cast<double>(transient_result.snapshot_steps[index])},
            {"temperature", grid_to_json(transient_result.snapshots[index])},
        });
    }

    const JsonValue report(JsonValue::Object {
        {"name", simulation_case.name},
        {"metadata",
         JsonValue::Object {
             {"tool", "ThermaCAD"},
             {"version", "1.0.0"},
             {"source_config", simulation_case.source_config_path},
             {"components_csv", simulation_case.components_csv_path},
         }},
        {"input",
         JsonValue::Object {
             {"grid",
              JsonValue::Object {
                  {"rows", static_cast<double>(simulation_case.grid.rows)},
                  {"cols", static_cast<double>(simulation_case.grid.cols)},
                  {"base_temperature", simulation_case.grid.base_temperature},
                  {"ambient_temperature", simulation_case.grid.ambient_temperature},
                  {"time_step", simulation_case.grid.time_step},
                  {"steps", static_cast<double>(simulation_case.grid.steps)},
                  {"snapshot_interval", static_cast<double>(simulation_case.grid.snapshot_interval)},
                  {"diffusion_alpha", simulation_case.grid.diffusion_alpha},
                  {"default_conductivity", simulation_case.grid.default_conductivity},
                  {"default_heat_capacity", simulation_case.grid.default_heat_capacity},
              }},
             {"chip_hotspots", hotspots_to_json(simulation_case.chip_hotspots)},
             {"components", components_to_json(simulation_case.components)},
             {"copper_zones", copper_to_json(simulation_case.copper_zones)},
             {"cooling",
              JsonValue::Object {
                  {"boundary_coefficient", simulation_case.cooling.boundary_coefficient},
                  {"fans", fans_to_json(simulation_case.cooling.fans)},
                  {"velocity_zones", velocity_zones_to_json(simulation_case.cooling.velocity_zones)},
              }},
             {"fem",
              JsonValue::Object {
                  {"enabled", simulation_case.fem.enabled},
                  {"mesh_type", simulation_case.fem.mesh_type},
                  {"iterations", static_cast<double>(simulation_case.fem.iterations)},
                  {"relaxation", simulation_case.fem.relaxation},
              }},
             {"optimization",
              JsonValue::Object {
                  {"enabled", simulation_case.optimization.enabled},
                  {"optimize_fans", simulation_case.optimization.optimize_fans},
                  {"optimize_components", simulation_case.optimization.optimize_components},
                  {"row_stride", static_cast<double>(simulation_case.optimization.row_stride)},
                  {"col_stride", static_cast<double>(simulation_case.optimization.col_stride)},
                  {"evaluation_steps", static_cast<double>(simulation_case.optimization.evaluation_steps)},
                  {"max_candidates", static_cast<double>(simulation_case.optimization.max_candidates)},
              }},
         }},
        {"summary",
         JsonValue::Object {
             {"peak_temperature", transient_result.peak_temperature},
             {"average_temperature", transient_result.average_temperature},
             {"minimum_temperature", transient_result.min_temperature},
             {"hottest_cell",
              JsonValue::Object {
                  {"row", static_cast<double>(transient_result.hottest_row)},
                  {"col", static_cast<double>(transient_result.hottest_col)},
              }},
             {"alerts", strings_to_json(transient_result.alerts)},
         }},
        {"time_series",
         JsonValue::Object {
             {"time", double_vector_to_json(transient_result.time_series)},
             {"peak_temperature", double_vector_to_json(transient_result.peak_temperature_series)},
             {"average_temperature", double_vector_to_json(transient_result.average_temperature_series)},
         }},
        {"snapshots", JsonValue(snapshots)},
        {"fem",
         JsonValue::Object {
             {"enabled", fem_result.enabled},
             {"mesh_type", fem_result.mesh_type},
             {"iterations", static_cast<double>(fem_result.iterations)},
             {"peak_temperature", fem_result.peak_temperature},
             {"average_temperature", fem_result.average_temperature},
             {"node_temperatures", grid_to_json(fem_result.node_temperatures)},
         }},
        {"optimization",
         JsonValue::Object {
             {"enabled", optimization_result.enabled},
             {"baseline_peak", optimization_result.baseline_peak},
             {"optimized_peak", optimization_result.optimized_peak},
             {"improvement", optimization_result.improvement},
             {"evaluated_candidates", optimization_candidates_to_json(optimization_result.evaluated_candidates)},
             {"chosen_layout", optimization_candidates_to_json(optimization_result.chosen_layout)},
         }},
        {"benchmark",
         JsonValue::Object {
             {"executed", benchmark_result.executed},
             {"single_thread", static_cast<double>(benchmark_result.single_thread)},
             {"multi_thread", static_cast<double>(benchmark_result.multi_thread)},
             {"single_thread_ms", benchmark_result.single_thread_ms},
             {"multi_thread_ms", benchmark_result.multi_thread_ms},
             {"speedup", benchmark_result.speedup},
         }},
    });

    std::ofstream stream(output_path);
    if (!stream) {
        throw std::runtime_error("Unable to write report: " + output_path);
    }
    stream << report.stringify(0) << "\n";
}

} // namespace thermacad
