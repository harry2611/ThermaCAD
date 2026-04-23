#pragma once

#include <string>

#include "thermacad/Types.hpp"

namespace thermacad {

class InputParser {
  public:
    SimulationCase load_case(const std::string& config_path) const;
};

} // namespace thermacad

