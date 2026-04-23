#pragma once

#include <map>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace thermacad {

class JsonValue {
  public:
    using Array = std::vector<JsonValue>;
    using Object = std::map<std::string, JsonValue>;

    JsonValue();
    JsonValue(std::nullptr_t);
    JsonValue(bool value);
    JsonValue(double value);
    JsonValue(int value);
    JsonValue(const std::string& value);
    JsonValue(const char* value);
    JsonValue(Array value);
    JsonValue(Object value);

    bool is_null() const;
    bool is_bool() const;
    bool is_number() const;
    bool is_string() const;
    bool is_array() const;
    bool is_object() const;

    bool as_bool() const;
    double as_number() const;
    const std::string& as_string() const;
    const Array& as_array() const;
    const Object& as_object() const;
    Array& as_array();
    Object& as_object();

    bool contains(const std::string& key) const;
    const JsonValue& at(const std::string& key) const;

    std::string stringify(int indent = 0) const;

    static JsonValue parse(const std::string& text);

  private:
    using Storage = std::variant<std::nullptr_t, bool, double, std::string, Array, Object>;
    Storage value_;
};

double json_number_or(const JsonValue& value, double fallback);
std::size_t json_size_t_or(const JsonValue& value, std::size_t fallback);
std::string json_string_or(const JsonValue& value, const std::string& fallback);
bool json_bool_or(const JsonValue& value, bool fallback);

} // namespace thermacad

