#pragma once

#include "thermacad/Types.hpp"

namespace thermacad {

class CoolingModel {
  public:
    CoolingField build(const SimulationCase& simulation_case) const;
};

} // namespace thermacad

