#pragma once

#include <stdexcept>
#include <string>

namespace sis {

// Thrown for any input the user typed that is not acceptable.
class ValidationError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Each function returns the cleaned value (trimmed, email lower-cased)
// or throws ValidationError with a message that names the field.
int parse_id(const std::string& raw);
std::string validate_name(const std::string& raw, const std::string& field_label);
std::string validate_department(const std::string& raw);
std::string validate_email(const std::string& raw);

// Helpers shared with the CLI table printer.
std::string trim(const std::string& s);
std::size_t utf8_length(const std::string& s);

}  // namespace sis
