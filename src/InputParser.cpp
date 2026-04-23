#include "thermacad/InputParser.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

#include "thermacad/CsvParser.hpp"
#include "thermacad/Json.hpp"

namespace thermacad {

namespace {

std::string read_file(const std::string& path) {
    std::ifstream stream(path);
    if (!stream) {
        throw std::runtime_error("Unable to open input file: " + path);
    }

    std::ostringstream buffer;
    buffer << stream.rdbuf();
    return buffer.str();
}

const JsonValue* find_value(const JsonValue& value, const std::string& key) {
    if (!value.is_object()) {
        return nullptr;
    }
    const auto& object = value.as_object();
    const auto iterator = object.find(key);
    return iterator == object.end() ? nullptr : &iterator->second;
}

std::string parent_path(const std::string& path) {
    const auto position = path.find_last_of("/\\");
    return position == std::string::npos ? "." : path.substr(0, position);
}

std::string resolve_relative_path(const std::string& base_path, const std::string& maybe_relative) {
    if (maybe_relative.empty()) {
        return maybe_relative;
    }
    if (maybe_relative.front() == '/' || maybe_relative.find(':') != std::string::npos) {
        return maybe_relative;
    }
    return parent_path(base_path) + "/" + maybe_relative;
}

bool parse_string_bool(const std::string& text) {
    return text == "true" || text == "TRUE" || text == "True" || text == "1" || text == "yes" ||
           text == "YES";
}

double number_or(const JsonValue* value, double fallback) {
    return value == nullptr ? fallback : json_number_or(*value, fallback);
}

std::size_t size_t_or(const JsonValue* value, std::size_t fallback) {
    return value == nullptr ? fallback : json_size_t_or(*value, fallback);
}

std::string string_or(const JsonValue* value, const std::string& fallback) {
    return value == nullptr ? fallback : json_string_or(*value, fallback);
}

bool bool_or(const JsonValue* value, bool fallback) {
    return value == nullptr ? fallback : json_bool_or(*value, fallback);
}

Hotspot parse_hotspot(const JsonValue& value) {
    Hotspot hotspot;
    hotspot.name = string_or(find_value(value, "name"), "hotspot");
    hotspot.row = size_t_or(find_value(value, "row"), hotspot.row);
    hotspot.col = size_t_or(find_value(value, "col"), hotspot.col);
    hotspot.radius = size_t_or(find_value(value, "radius"), hotspot.radius);
    hotspot.power = number_or(find_value(value, "power"), hotspot.power);
    return hotspot;
}

CopperZone parse_copper_zone(const JsonValue& value) {
    CopperZone zone;
    zone.name = string_or(find_value(value, "name"), "copper_zone");
    zone.row0 = size_t_or(find_value(value, "row0"), zone.row0);
    zone.row1 = size_t_or(find_value(value, "row1"), zone.row1);
    zone.col0 = size_t_or(find_value(value, "col0"), zone.col0);
    zone.col1 = size_t_or(find_value(value, "col1"), zone.col1);
    zone.conductivity_multiplier =
        number_or(find_value(value, "conductivity_multiplier"), zone.conductivity_multiplier);
    return zone;
}

Component parse_component_json(const JsonValue& value) {
    Component component;
    component.name = string_or(find_value(value, "name"), "component");
    component.row = size_t_or(find_value(value, "row"), component.row);
    component.col = size_t_or(find_value(value, "col"), component.col);
    component.width = size_t_or(find_value(value, "width"), component.width);
    component.height = size_t_or(find_value(value, "height"), component.height);
    component.power_density = number_or(find_value(value, "power_density"), component.power_density);
    component.conductivity_multiplier =
        number_or(find_value(value, "conductivity_multiplier"), component.conductivity_multiplier);
    component.heat_capacity_multiplier =
        number_or(find_value(value, "heat_capacity_multiplier"), component.heat_capacity_multiplier);
    const auto* movable = find_value(value, "movable");
    component.movable = bool_or(movable, component.movable);
    return component;
}

Fan parse_fan(const JsonValue& value) {
    Fan fan;
    fan.name = string_or(find_value(value, "name"), "fan");
    fan.row = size_t_or(find_value(value, "row"), fan.row);
    fan.col = size_t_or(find_value(value, "col"), fan.col);
    fan.radius = size_t_or(find_value(value, "radius"), fan.radius);
    fan.strength = number_or(find_value(value, "strength"), fan.strength);
    fan.angle_deg = number_or(find_value(value, "angle_deg"), fan.angle_deg);
    const auto* movable = find_value(value, "movable");
    fan.movable = bool_or(movable, fan.movable);
    return fan;
}

VelocityZone parse_velocity_zone(const JsonValue& value) {
    VelocityZone zone;
    zone.name = string_or(find_value(value, "name"), "velocity_zone");
    zone.row0 = size_t_or(find_value(value, "row0"), zone.row0);
    zone.row1 = size_t_or(find_value(value, "row1"), zone.row1);
    zone.col0 = size_t_or(find_value(value, "col0"), zone.col0);
    zone.col1 = size_t_or(find_value(value, "col1"), zone.col1);
    zone.cooling_factor = number_or(find_value(value, "cooling_factor"), zone.cooling_factor);
    zone.velocity_x = number_or(find_value(value, "velocity_x"), zone.velocity_x);
    zone.velocity_y = number_or(find_value(value, "velocity_y"), zone.velocity_y);
    return zone;
}

Component parse_component_csv(const CsvParser::Row& row) {
    Component component;
    const auto get = [&](const std::string& key, const std::string& fallback = "") -> std::string {
        const auto iterator = row.find(key);
        return iterator == row.end() ? fallback : iterator->second;
    };

    component.name = get("name", "component");
    component.row = static_cast<std::size_t>(std::stoul(get("row", "0")));
    component.col = static_cast<std::size_t>(std::stoul(get("col", "0")));
    component.width = static_cast<std::size_t>(std::stoul(get("width", "1")));
    component.height = static_cast<std::size_t>(std::stoul(get("height", "1")));
    component.power_density = std::stod(get("power_density", "0"));
    component.conductivity_multiplier = std::stod(get("conductivity_multiplier", "1"));
    component.heat_capacity_multiplier = std::stod(get("heat_capacity_multiplier", "1"));
    component.movable = parse_string_bool(get("movable", "false"));
    return component;
}

JsonValue empty_object() {
    return JsonValue(JsonValue::Object {});
}

} // namespace

SimulationCase InputParser::load_case(const std::string& config_path) const {
    const auto root = JsonValue::parse(read_file(config_path));
    if (!root.is_object()) {
        throw std::runtime_error("Root config must be a JSON object");
    }

    SimulationCase simulation_case;
    simulation_case.source_config_path = config_path;
    if (const auto* name = find_value(root, "name")) {
        simulation_case.name = json_string_or(*name, simulation_case.name);
    }

    const auto grid = find_value(root, "grid") ? *find_value(root, "grid") : empty_object();
    simulation_case.grid.rows = size_t_or(find_value(grid, "rows"), simulation_case.grid.rows);
    simulation_case.grid.cols = size_t_or(find_value(grid, "cols"), simulation_case.grid.cols);
    simulation_case.grid.base_temperature =
        number_or(find_value(grid, "base_temperature"), simulation_case.grid.base_temperature);
    simulation_case.grid.ambient_temperature =
        number_or(find_value(grid, "ambient_temperature"), simulation_case.grid.ambient_temperature);
    simulation_case.grid.time_step = number_or(find_value(grid, "time_step"), simulation_case.grid.time_step);
    simulation_case.grid.steps = size_t_or(find_value(grid, "steps"), simulation_case.grid.steps);
    simulation_case.grid.snapshot_interval =
        size_t_or(find_value(grid, "snapshot_interval"), simulation_case.grid.snapshot_interval);
    simulation_case.grid.diffusion_alpha =
        number_or(find_value(grid, "diffusion_alpha"), simulation_case.grid.diffusion_alpha);
    simulation_case.grid.default_conductivity =
        number_or(find_value(grid, "default_conductivity"), simulation_case.grid.default_conductivity);
    simulation_case.grid.default_heat_capacity =
        number_or(find_value(grid, "default_heat_capacity"), simulation_case.grid.default_heat_capacity);

    if (const auto* hotspots = find_value(root, "chip_hotspots"); hotspots != nullptr && hotspots->is_array()) {
        for (const auto& value : hotspots->as_array()) {
            simulation_case.chip_hotspots.push_back(parse_hotspot(value));
        }
    }

    const auto pcb = find_value(root, "pcb") ? *find_value(root, "pcb") : empty_object();
    if (const auto* copper_zones = find_value(pcb, "copper_zones"); copper_zones != nullptr &&
                                                             copper_zones->is_array()) {
        for (const auto& value : copper_zones->as_array()) {
            simulation_case.copper_zones.push_back(parse_copper_zone(value));
        }
    }
    if (const auto* inline_components = find_value(pcb, "components"); inline_components != nullptr &&
                                                                  inline_components->is_array()) {
        for (const auto& value : inline_components->as_array()) {
            simulation_case.components.push_back(parse_component_json(value));
        }
    }
    if (const auto* inline_components = find_value(root, "components"); inline_components != nullptr &&
                                                                  inline_components->is_array()) {
        for (const auto& value : inline_components->as_array()) {
            simulation_case.components.push_back(parse_component_json(value));
        }
    }

    if (const auto* components_csv = find_value(pcb, "components_csv"); components_csv != nullptr &&
                                                                       components_csv->is_string()) {
        simulation_case.components_csv_path = resolve_relative_path(config_path, components_csv->as_string());
        CsvParser csv_parser;
        for (const auto& row : csv_parser.parse_file(simulation_case.components_csv_path)) {
            simulation_case.components.push_back(parse_component_csv(row));
        }
    }

    const auto cooling = find_value(root, "cooling") ? *find_value(root, "cooling") : empty_object();
    simulation_case.cooling.boundary_coefficient =
        number_or(find_value(cooling, "boundary_coefficient"), simulation_case.cooling.boundary_coefficient);
    if (const auto* fans = find_value(cooling, "fans"); fans != nullptr && fans->is_array()) {
        for (const auto& value : fans->as_array()) {
            simulation_case.cooling.fans.push_back(parse_fan(value));
        }
    }
    if (const auto* velocity_zones = find_value(cooling, "velocity_zones");
        velocity_zones != nullptr && velocity_zones->is_array()) {
        for (const auto& value : velocity_zones->as_array()) {
            simulation_case.cooling.velocity_zones.push_back(parse_velocity_zone(value));
        }
    }

    const auto fem = find_value(root, "fem") ? *find_value(root, "fem") : empty_object();
    if (const auto* enabled = find_value(fem, "enabled")) {
        simulation_case.fem.enabled = json_bool_or(*enabled, simulation_case.fem.enabled);
    }
    simulation_case.fem.mesh_type = string_or(find_value(fem, "mesh_type"), simulation_case.fem.mesh_type);
    simulation_case.fem.iterations = size_t_or(find_value(fem, "iterations"), simulation_case.fem.iterations);
    simulation_case.fem.relaxation = number_or(find_value(fem, "relaxation"), simulation_case.fem.relaxation);

    const auto optimization = find_value(root, "optimization") ? *find_value(root, "optimization") : empty_object();
    if (const auto* enabled = find_value(optimization, "enabled")) {
        simulation_case.optimization.enabled = json_bool_or(*enabled, simulation_case.optimization.enabled);
    }
    if (const auto* optimize_fans = find_value(optimization, "optimize_fans")) {
        simulation_case.optimization.optimize_fans =
            json_bool_or(*optimize_fans, simulation_case.optimization.optimize_fans);
    }
    if (const auto* optimize_components = find_value(optimization, "optimize_components")) {
        simulation_case.optimization.optimize_components =
            json_bool_or(*optimize_components, simulation_case.optimization.optimize_components);
    }
    simulation_case.optimization.row_stride =
        size_t_or(find_value(optimization, "row_stride"), simulation_case.optimization.row_stride);
    simulation_case.optimization.col_stride =
        size_t_or(find_value(optimization, "col_stride"), simulation_case.optimization.col_stride);
    simulation_case.optimization.evaluation_steps =
        size_t_or(find_value(optimization, "evaluation_steps"), simulation_case.optimization.evaluation_steps);
    simulation_case.optimization.max_candidates =
        size_t_or(find_value(optimization, "max_candidates"), simulation_case.optimization.max_candidates);

    const auto threading = find_value(root, "threading") ? *find_value(root, "threading") : empty_object();
    simulation_case.threading.requested_threads =
        size_t_or(find_value(threading, "threads"), simulation_case.threading.requested_threads);

    if (simulation_case.grid.snapshot_interval == 0) {
        simulation_case.grid.snapshot_interval = 1;
    }

    return simulation_case;
}

} // namespace thermacad
