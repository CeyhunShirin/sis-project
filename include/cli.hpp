#pragma once

#include <istream>
#include <map>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "repository.hpp"

namespace sis {

// Exit codes returned by the program.
constexpr int kExitOk = 0;
constexpr int kExitUserError = 1;  // wrong usage, invalid input, not found, duplicate
constexpr int kExitDbError = 2;    // database or connection problem

// Wrong command line (unknown option, missing value...).
class UsageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct ParsedArgs {
    std::string command;                          // e.g. "add"
    std::map<std::string, std::string> options;   // e.g. {"id": "1001"}
};

// Accepts "--key value" and "--key=value". Throws UsageError on bad input.
ParsedArgs parse_args(const std::vector<std::string>& args);

// Returns true for commands that need a database connection.
bool command_needs_database(const std::string& command);

// Runs one command and writes to the given streams. Never lets a known
// exception escape: it converts it to a message and an exit code.
int run_command(const ParsedArgs& parsed, StudentRepository& repo, std::istream& in,
                std::ostream& out, std::ostream& err);

// Text of the help screen.
std::string usage_text();

// Parses the CSV used by "import": id,name,surname,department,email
// (a first line starting with "id," is treated as a header and skipped).
std::vector<Student> parse_csv(std::istream& in);

}  // namespace sis
