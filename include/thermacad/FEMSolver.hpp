#pragma once

#include "thermacad/Types.hpp"

namespace thermacad {

class FEMSolver {
  public:
    FEMResult solve(const SimulationCase& simulation_case) const;
};

} // namespace thermacad

