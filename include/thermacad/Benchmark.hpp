#pragma once

#include "thermacad/ThermalGrid.hpp"
#include "thermacad/Types.hpp"

namespace thermacad {

class Benchmark {
  public:
    BenchmarkResult compare(
        const SimulationCase& simulation_case,
        const ThermalGridSimulator& simulator,
        std::size_t preferred_threads) const;
};

} // namespace thermacad

