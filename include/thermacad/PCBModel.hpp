#pragma once

#include "thermacad/Types.hpp"

namespace thermacad {

class PCBModel {
  public:
    void apply_materials(
        const SimulationCase& simulation_case,
        Grid& conductivity,
        Grid& heat_capacity,
        Grid& heat_sources) const;
};

} // namespace thermacad

