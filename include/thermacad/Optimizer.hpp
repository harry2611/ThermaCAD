#pragma once

#include "thermacad/ThermalGrid.hpp"
#include "thermacad/Types.hpp"

namespace thermacad {

class Optimizer {
  public:
    OptimizationResult optimize(
        const SimulationCase& simulation_case,
        const ThermalGridSimulator& simulator,
        std::size_t thread_count) const;
};

} // namespace thermacad

