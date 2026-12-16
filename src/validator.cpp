#include "validator.hpp"

#include <algorithm>
#include <cctype>
#include <limits>
#include <regex>

namespace sis {

namespace {

constexpr std::size_t kMaxNameLength = 50;
constexpr std::size_t kMinDepartmentLength = 2;
constexpr std::size_t kMaxDepartmentLength = 20;
constexpr std::size_t kMaxEmailLength = 100;

bool is_ascii_letter(unsigned char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

bool is_ascii_digit(unsigned char c) {
    return c >= '0' && c <= '9';
}

// Bytes >= 0x80 belong to multi-byte UTF-8 characters (for example the
// Turkish letters in "Çağla" or "Yılmaz"). We accept them as letters.
bool is_utf8_part(unsigned char c) {
    return c >= 0x80;
}

}  // namespace

std::string trim(const std::string& s) {
    const auto not_space = [](unsigned char c) { return !std::isspace(c); };
    const auto first = std::find_if(s.begin(), s.end(), not_space);
    const auto last = std::find_if(s.rbegin(), s.rend(), not_space).base();
    return first < last ? std::string(first, last) : std::string();
}

std::size_t utf8_length(const std::string& s) {
    std::size_t count = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) {  // skip continuation bytes
            ++count;
        }
    }
    return count;
}

int parse_id(const std::string& raw) {
    const std::string value = trim(raw);
    if (value.empty()) {
        throw ValidationError("id must not be empty");
    }
    if (!std::all_of(value.begin(), value.end(),
                     [](unsigned char c) { return is_ascii_digit(c); })) {
        throw ValidationError("id must be a positive whole number, got '" + value + "'");
    }
    if (value.size() > 9) {  // keeps us safely inside int range
        throw ValidationError("id is too large (maximum 9 digits)");
    }
    const int id = std::stoi(value);
    if (id <= 0) {
        throw ValidationError("id must be greater than zero");
    }
    return id;
}

std::string validate_name(const std::string& raw, const std::string& field_label) {
    const std::string value = trim(raw);
    if (value.empty()) {
        throw ValidationError(field_label + " must not be empty");
    }
    if (utf8_length(value) > kMaxNameLength) {
        throw ValidationError(field_label + " is too long (maximum " +
                              std::to_string(kMaxNameLength) + " characters)");
    }
    for (unsigned char c : value) {
        const bool allowed = is_ascii_letter(c) || is_utf8_part(c) || c == ' ' ||
                             c == '-' || c == '\'' || c == '.';
        if (!allowed) {
            throw ValidationError(field_label +
                                  " may only contain letters, spaces, '-', '.' and '''");
        }
    }
    return value;
}

std::string validate_department(const std::string& raw) {
    const std::string value = trim(raw);
    const std::size_t length = utf8_length(value);
    if (length < kMinDepartmentLength || length > kMaxDepartmentLength) {
        throw ValidationError("department must be between " +
                              std::to_string(kMinDepartmentLength) + " and " +
                              std::to_string(kMaxDepartmentLength) + " characters");
    }
    for (unsigned char c : value) {
        const bool allowed = is_ascii_letter(c) || is_ascii_digit(c) || is_utf8_part(c) ||
                             c == ' ' || c == '-' || c == '&' || c == '.';
        if (!allowed) {
            throw ValidationError(
                "department may only contain letters, digits, spaces, '-', '&' and '.'");
        }
    }
    return value;
}

std::string validate_email(const std::string& raw) {
    std::string value = trim(raw);
    if (value.empty()) {
        throw ValidationError("email must not be empty");
    }
    if (value.size() > kMaxEmailLength) {
        throw ValidationError("email is too long (maximum " + std::to_string(kMaxEmailLength) +
                              " characters)");
    }
    static const std::regex pattern(
        R"(^[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)+$)");
    if (!std::regex_match(value, pattern)) {
        throw ValidationError("email '" + value + "' is not a valid address");
    }
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

}  // namespace sis
