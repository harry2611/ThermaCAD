#include "thermacad/CsvParser.hpp"

#include <fstream>
#include <stdexcept>

namespace thermacad {

std::vector<CsvParser::Row> CsvParser::parse_file(const std::string& path) const {
    std::ifstream stream(path);
    if (!stream) {
        throw std::runtime_error("Unable to open CSV file: " + path);
    }

    std::string header_line;
    if (!std::getline(stream, header_line)) {
        return {};
    }

    const auto headers = split_line(header_line);
    std::vector<Row> rows;

    std::string line;
    while (std::getline(stream, line)) {
        if (line.empty()) {
            continue;
        }
        const auto values = split_line(line);
        Row row;
        for (std::size_t index = 0; index < headers.size(); ++index) {
            row[headers[index]] = index < values.size() ? values[index] : "";
        }
        rows.push_back(std::move(row));
    }

    return rows;
}

std::vector<std::string> CsvParser::split_line(const std::string& line) const {
    std::vector<std::string> result;
    std::string token;
    bool in_quotes = false;

    for (char ch : line) {
        if (ch == '"') {
            in_quotes = !in_quotes;
            continue;
        }
        if (ch == ',' && !in_quotes) {
            result.push_back(token);
            token.clear();
            continue;
        }
        token.push_back(ch);
    }

    result.push_back(token);
    return result;
}

} // namespace thermacad
