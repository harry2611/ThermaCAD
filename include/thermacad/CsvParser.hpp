#pragma once

#include <map>
#include <string>
#include <vector>

namespace thermacad {

class CsvParser {
  public:
    using Row = std::map<std::string, std::string>;

    std::vector<Row> parse_file(const std::string& path) const;

  private:
    std::vector<std::string> split_line(const std::string& line) const;
};

} // namespace thermacad

