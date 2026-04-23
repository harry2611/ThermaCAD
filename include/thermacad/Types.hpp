#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace thermacad {

using Grid = std::vector<std::vector<double>>;

inline Grid make_grid(std::size_t rows, std::size_t cols, double value) {
    return Grid(rows, std::vector<double>(cols, value));
}

inline double clamp(double value, double lower, double upper) {
    return std::max(lower, std::min(value, upper));
}

struct Hotspot {
    std::string name;
    std::size_t row {};
    std::size_t col {};
    std::size_t radius {1};
    double power {0.0};
};

struct CopperZone {
    std::string name;
    std::size_t row0 {};
    std::size_t row1 {};
    std::size_t col0 {};
    std::size_t col1 {};
    double conductivity_multiplier {1.0};
};

struct Component {
    std::string name;
    std::size_t row {};
    std::size_t col {};
    std::size_t width {1};
    std::size_t height {1};
    double power_density {0.0};
    double conductivity_multiplier {1.0};
    double heat_capacity_multiplier {1.0};
    bool movable {false};
};

struct Fan {
    std::string name;
    std::size_t row {};
    std::size_t col {};
    std::size_t radius {1};
    double strength {0.0};
    double angle_deg {0.0};
    bool movable {false};
};

struct VelocityZone {
    std::string name;
    std::size_t row0 {};
    std::size_t row1 {};
    std::size_t col0 {};
    std::size_t col1 {};
    double cooling_factor {0.0};
    double velocity_x {0.0};
    double velocity_y {0.0};
};

struct GridConfig {
    std::size_t rows {32};
    std::size_t cols {32};
    double base_temperature {25.0};
    double ambient_temperature {22.0};
    double time_step {0.08};
    std::size_t steps {100};
    std::size_t snapshot_interval {10};
    double diffusion_alpha {0.18};
    double default_conductivity {1.0};
    double default_heat_capacity {1.0};
};

struct CoolingConfig {
    double boundary_coefficient {0.08};
    std::vector<Fan> fans;
    std::vector<VelocityZone> velocity_zones;
};

struct FEMConfig {
    bool enabled {true};
    std::string mesh_type {"square"};
    std::size_t iterations {180};
    double relaxation {1.0};
};

struct OptimizationConfig {
    bool enabled {false};
    bool optimize_fans {true};
    bool optimize_components {true};
    std::size_t row_stride {8};
    std::size_t col_stride {8};
    std::size_t evaluation_steps {60};
    std::size_t max_candidates {64};
};

struct ThreadingConfig {
    std::size_t requested_threads {0};
};

struct SimulationCase {
    std::string name {"unnamed_case"};
    GridConfig grid;
    std::vector<Hotspot> chip_hotspots;
    std::vector<Component> components;
    std::vector<CopperZone> copper_zones;
    CoolingConfig cooling;
    FEMConfig fem;
    OptimizationConfig optimization;
    ThreadingConfig threading;
    std::string source_config_path;
    std::string components_csv_path;
};

struct TransientResult {
    Grid final_temperature;
    std::vector<Grid> snapshots;
    std::vector<std::size_t> snapshot_steps;
    std::vector<double> peak_temperature_series;
    std::vector<double> average_temperature_series;
    std::vector<double> time_series;
    double peak_temperature {0.0};
    double average_temperature {0.0};
    double min_temperature {0.0};
    std::size_t hottest_row {0};
    std::size_t hottest_col {0};
    std::vector<std::string> alerts;
};

struct FEMResult {
    bool enabled {false};
    Grid node_temperatures;
    double peak_temperature {0.0};
    double average_temperature {0.0};
    std::string mesh_type {"square"};
    std::size_t iterations {0};
};

struct OptimizationCandidate {
    std::string target_type;
    std::string target_name;
    std::size_t row {};
    std::size_t col {};
    double peak_temperature {0.0};
};

struct OptimizationResult {
    bool enabled {false};
    double baseline_peak {0.0};
    double optimized_peak {0.0};
    double improvement {0.0};
    std::vector<OptimizationCandidate> evaluated_candidates;
    std::vector<OptimizationCandidate> chosen_layout;
};

struct BenchmarkResult {
    bool executed {false};
    double single_thread_ms {0.0};
    double multi_thread_ms {0.0};
    double speedup {1.0};
    std::size_t single_thread {1};
    std::size_t multi_thread {1};
};

struct CoolingField {
    Grid cooling_coeff;
    Grid velocity_x;
    Grid velocity_y;
};

inline bool in_bounds(std::size_t row, std::size_t col, std::size_t rows, std::size_t cols) {
    return row < rows && col < cols;
}

inline double distance(std::size_t row_a, std::size_t col_a, std::size_t row_b, std::size_t col_b) {
    const auto dr = static_cast<double>(row_a) - static_cast<double>(row_b);
    const auto dc = static_cast<double>(col_a) - static_cast<double>(col_b);
    return std::sqrt(dr * dr + dc * dc);
}

} // namespace thermacad

