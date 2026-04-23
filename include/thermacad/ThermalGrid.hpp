#pragma once

#include "thermacad/CoolingModel.hpp"
#include "thermacad/PCBModel.hpp"
#include "thermacad/Types.hpp"

namespace thermacad {

class ThermalGridSimulator {
  public:
    TransientResult run(
        const SimulationCase& simulation_case,
        std::size_t thread_count,
        std::size_t step_override = 0) const;

  private:
    std::vector<std::string> build_alerts(const SimulationCase& simulation_case, const TransientResult& result) const;
};

} // namespace thermacad

