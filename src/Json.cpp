#include "thermacad/Json.hpp"

#include <cctype>
#include <iomanip>
#include <sstream>

namespace thermacad {

namespace {

class JsonParser {
  public:
    explicit JsonParser(const std::string& text) : text_(text) {}

    JsonValue parse() {
        skip_whitespace();
        auto value = parse_value();
        skip_whitespace();
        if (!is_end()) {
            throw std::runtime_error("Unexpected trailing characters in JSON input");
        }
        return value;
    }

  private:
    JsonValue parse_value() {
        skip_whitespace();
        if (is_end()) {
            throw std::runtime_error("Unexpected end of JSON input");
        }

        const char ch = text_[index_];
        if (ch == '{') {
            return parse_object();
        }
        if (ch == '[') {
            return parse_array();
        }
        if (ch == '"') {
            return JsonValue(parse_string());
        }
        if (ch == 't') {
            consume_literal("true");
            return JsonValue(true);
        }
        if (ch == 'f') {
            consume_literal("false");
            return JsonValue(false);
        }
        if (ch == 'n') {
            consume_literal("null");
            return JsonValue(nullptr);
        }
        if (ch == '-' || std::isdigit(static_cast<unsigned char>(ch))) {
            return JsonValue(parse_number());
        }

        throw std::runtime_error("Unexpected token while parsing JSON");
    }

    JsonValue parse_object() {
        expect('{');
        JsonValue::Object object;
        skip_whitespace();
        if (peek('}')) {
            expect('}');
            return JsonValue(object);
        }

        while (true) {
            skip_whitespace();
            const auto key = parse_string();
            skip_whitespace();
            expect(':');
            skip_whitespace();
            object.emplace(key, parse_value());
            skip_whitespace();
            if (peek('}')) {
                expect('}');
                break;
            }
            expect(',');
        }

        return JsonValue(object);
    }

    JsonValue parse_array() {
        expect('[');
        JsonValue::Array array;
        skip_whitespace();
        if (peek(']')) {
            expect(']');
            return JsonValue(array);
        }

        while (true) {
            skip_whitespace();
            array.emplace_back(parse_value());
            skip_whitespace();
            if (peek(']')) {
                expect(']');
                break;
            }
            expect(',');
        }

        return JsonValue(array);
    }

    std::string parse_string() {
        expect('"');
        std::string result;
        while (!is_end()) {
            const char ch = text_[index_++];
            if (ch == '"') {
                return result;
            }
            if (ch == '\\') {
                if (is_end()) {
                    throw std::runtime_error("Invalid escape sequence in JSON string");
                }
                const char escaped = text_[index_++];
                switch (escaped) {
                case '"':
                case '\\':
                case '/':
                    result.push_back(escaped);
                    break;
                case 'b':
                    result.push_back('\b');
                    break;
                case 'f':
                    result.push_back('\f');
                    break;
                case 'n':
                    result.push_back('\n');
                    break;
                case 'r':
                    result.push_back('\r');
                    break;
                case 't':
                    result.push_back('\t');
                    break;
                default:
                    throw std::runtime_error("Unsupported escape sequence in JSON string");
                }
            } else {
                result.push_back(ch);
            }
        }

        throw std::runtime_error("Unterminated JSON string");
    }

    double parse_number() {
        const std::size_t start = index_;
        if (text_[index_] == '-') {
            ++index_;
        }
        while (!is_end() && std::isdigit(static_cast<unsigned char>(text_[index_]))) {
            ++index_;
        }
        if (!is_end() && text_[index_] == '.') {
            ++index_;
            while (!is_end() && std::isdigit(static_cast<unsigned char>(text_[index_]))) {
                ++index_;
            }
        }
        if (!is_end() && (text_[index_] == 'e' || text_[index_] == 'E')) {
            ++index_;
            if (!is_end() && (text_[index_] == '+' || text_[index_] == '-')) {
                ++index_;
            }
            while (!is_end() && std::isdigit(static_cast<unsigned char>(text_[index_]))) {
                ++index_;
            }
        }
        return std::stod(text_.substr(start, index_ - start));
    }

    void consume_literal(const std::string& literal) {
        for (char ch : literal) {
            if (is_end() || text_[index_] != ch) {
                throw std::runtime_error("Invalid JSON literal");
            }
            ++index_;
        }
    }

    void skip_whitespace() {
        while (!is_end() && std::isspace(static_cast<unsigned char>(text_[index_]))) {
            ++index_;
        }
    }

    void expect(char expected) {
        if (is_end() || text_[index_] != expected) {
            throw std::runtime_error("Unexpected JSON character");
        }
        ++index_;
    }

    bool peek(char expected) const {
        return !is_end() && text_[index_] == expected;
    }

    bool is_end() const {
        return index_ >= text_.size();
    }

    const std::string& text_;
    std::size_t index_ {0};
};

std::string indent(int depth) {
    return std::string(static_cast<std::size_t>(depth), ' ');
}

std::string escape_string(const std::string& input) {
    std::ostringstream stream;
    for (const char ch : input) {
        switch (ch) {
        case '\\':
            stream << "\\\\";
            break;
        case '"':
            stream << "\\\"";
            break;
        case '\n':
            stream << "\\n";
            break;
        case '\r':
            stream << "\\r";
            break;
        case '\t':
            stream << "\\t";
            break;
        default:
            stream << ch;
            break;
        }
    }
    return stream.str();
}

} // namespace

JsonValue::JsonValue() : value_(nullptr) {}
JsonValue::JsonValue(std::nullptr_t) : value_(nullptr) {}
JsonValue::JsonValue(bool value) : value_(value) {}
JsonValue::JsonValue(double value) : value_(value) {}
JsonValue::JsonValue(int value) : value_(static_cast<double>(value)) {}
JsonValue::JsonValue(const std::string& value) : value_(value) {}
JsonValue::JsonValue(const char* value) : value_(std::string(value)) {}
JsonValue::JsonValue(Array value) : value_(std::move(value)) {}
JsonValue::JsonValue(Object value) : value_(std::move(value)) {}

bool JsonValue::is_null() const {
    return std::holds_alternative<std::nullptr_t>(value_);
}

bool JsonValue::is_bool() const {
    return std::holds_alternative<bool>(value_);
}

bool JsonValue::is_number() const {
    return std::holds_alternative<double>(value_);
}

bool JsonValue::is_string() const {
    return std::holds_alternative<std::string>(value_);
}

bool JsonValue::is_array() const {
    return std::holds_alternative<Array>(value_);
}

bool JsonValue::is_object() const {
    return std::holds_alternative<Object>(value_);
}

bool JsonValue::as_bool() const {
    return std::get<bool>(value_);
}

double JsonValue::as_number() const {
    return std::get<double>(value_);
}

const std::string& JsonValue::as_string() const {
    return std::get<std::string>(value_);
}

const JsonValue::Array& JsonValue::as_array() const {
    return std::get<Array>(value_);
}

const JsonValue::Object& JsonValue::as_object() const {
    return std::get<Object>(value_);
}

JsonValue::Array& JsonValue::as_array() {
    return std::get<Array>(value_);
}

JsonValue::Object& JsonValue::as_object() {
    return std::get<Object>(value_);
}

bool JsonValue::contains(const std::string& key) const {
    if (!is_object()) {
        return false;
    }
    return as_object().find(key) != as_object().end();
}

const JsonValue& JsonValue::at(const std::string& key) const {
    if (!is_object()) {
        throw std::runtime_error("JSON value is not an object");
    }
    const auto iterator = as_object().find(key);
    if (iterator == as_object().end()) {
        throw std::runtime_error("Missing JSON key: " + key);
    }
    return iterator->second;
}

std::string JsonValue::stringify(int indent_level) const {
    if (is_null()) {
        return "null";
    }
    if (is_bool()) {
        return as_bool() ? "true" : "false";
    }
    if (is_number()) {
        std::ostringstream stream;
        stream << std::fixed << std::setprecision(4) << as_number();
        auto output = stream.str();
        while (output.size() > 2 && output.back() == '0') {
            output.pop_back();
        }
        if (!output.empty() && output.back() == '.') {
            output.push_back('0');
        }
        return output;
    }
    if (is_string()) {
        return "\"" + escape_string(as_string()) + "\"";
    }
    if (is_array()) {
        const auto& array = as_array();
        if (array.empty()) {
            return "[]";
        }
        std::ostringstream stream;
        stream << "[\n";
        for (std::size_t index = 0; index < array.size(); ++index) {
            stream << indent(indent_level + 2) << array[index].stringify(indent_level + 2);
            if (index + 1 != array.size()) {
                stream << ",";
            }
            stream << "\n";
        }
        stream << indent(indent_level) << "]";
        return stream.str();
    }

    const auto& object = as_object();
    if (object.empty()) {
        return "{}";
    }

    std::ostringstream stream;
    stream << "{\n";
    std::size_t index = 0;
    for (const auto& [key, value] : object) {
        stream << indent(indent_level + 2) << "\"" << escape_string(key) << "\": "
               << value.stringify(indent_level + 2);
        if (index + 1 != object.size()) {
            stream << ",";
        }
        stream << "\n";
        ++index;
    }
    stream << indent(indent_level) << "}";
    return stream.str();
}

JsonValue JsonValue::parse(const std::string& text) {
    JsonParser parser(text);
    return parser.parse();
}

double json_number_or(const JsonValue& value, double fallback) {
    return value.is_number() ? value.as_number() : fallback;
}

std::size_t json_size_t_or(const JsonValue& value, std::size_t fallback) {
    return value.is_number() ? static_cast<std::size_t>(value.as_number()) : fallback;
}

std::string json_string_or(const JsonValue& value, const std::string& fallback) {
    return value.is_string() ? value.as_string() : fallback;
}

bool json_bool_or(const JsonValue& value, bool fallback) {
    return value.is_bool() ? value.as_bool() : fallback;
}

} // namespace thermacad
