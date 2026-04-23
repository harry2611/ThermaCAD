#pragma once

#include <string>

#include "thermacad/Benchmark.hpp"
#include "thermacad/FEMSolver.hpp"
#include "thermacad/Optimizer.hpp"
#include "thermacad/Types.hpp"

namespace thermacad {

class ReportWriter {
  public:
    void write_json(
        const std::string& output_path,
        const SimulationCase& simulation_case,
        const TransientResult& transient_result,
        const FEMResult& fem_result,
        const OptimizationResult& optimization_result,
        const BenchmarkResult& benchmark_result) const;
};

} // namespace thermacad
