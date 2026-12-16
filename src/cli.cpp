#include "cli.hpp"

#include <algorithm>
#include <iomanip>
#include <set>
#include <sstream>

#include "logger.hpp"
#include "validator.hpp"

namespace sis {

namespace {

const std::set<std::string> kCommands = {"add",   "list",  "get",  "update", "delete",
                                         "count", "import", "init", "help"};

const std::set<std::string> kAllowedOptions = {"id", "name", "surname", "dept", "email", "format"};

std::string require_option(const ParsedArgs& p, const std::string& key) {
    const auto it = p.options.find(key);
    if (it == p.options.end()) {
        throw UsageError("missing required option --" + key + " for '" + p.command + "'");
    }
    return it->second;
}

std::optional<std::string> optional_option(const ParsedArgs& p, const std::string& key) {
    const auto it = p.options.find(key);
    if (it == p.options.end()) {
        return std::nullopt;
    }
    return it->second;
}

// Reject options that the command does not use, so typos are caught early.
void expect_only(const ParsedArgs& p, const std::set<std::string>& allowed) {
    for (const auto& entry : p.options) {
        if (allowed.count(entry.first) == 0) {
            throw UsageError("option --" + entry.first + " is not valid for '" + p.command + "'");
        }
    }
}

std::string pad(const std::string& text, std::size_t width) {
    const std::size_t len = utf8_length(text);
    return len >= width ? text : text + std::string(width - len, ' ');
}

void print_table(const std::vector<Student>& students, std::ostream& out) {
    const std::vector<std::string> headers = {"ID", "NAME", "SURNAME", "DEPARTMENT", "EMAIL"};
    std::vector<std::size_t> widths;
    for (const auto& h : headers) {
        widths.push_back(h.size());
    }
    for (const auto& s : students) {
        widths[0] = std::max(widths[0], std::to_string(s.id).size());
        widths[1] = std::max(widths[1], utf8_length(s.name));
        widths[2] = std::max(widths[2], utf8_length(s.surname));
        widths[3] = std::max(widths[3], utf8_length(s.department));
        widths[4] = std::max(widths[4], utf8_length(s.email));
    }
    const auto line = [&](const std::vector<std::string>& cells) {
        for (std::size_t i = 0; i < cells.size(); ++i) {
            out << pad(cells[i], widths[i]) << (i + 1 < cells.size() ? "  " : "\n");
        }
    };
    line(headers);
    for (const auto& s : students) {
        line({std::to_string(s.id), s.name, s.surname, s.department, s.email});
    }
}

std::string csv_field(const std::string& value) {
    if (value.find_first_of(",\"\n") == std::string::npos) {
        return value;
    }
    std::string quoted = "\"";
    for (char c : value) {
        quoted += (c == '"') ? "\"\"" : std::string(1, c);
    }
    return quoted + "\"";
}

void print_csv(const std::vector<Student>& students, std::ostream& out) {
    out << "id,name,surname,department,email\n";
    for (const auto& s : students) {
        out << s.id << ',' << csv_field(s.name) << ',' << csv_field(s.surname) << ','
            << csv_field(s.department) << ',' << csv_field(s.email) << '\n';
    }
}

// Splits one CSV line; supports "quoted, fields" and "" as an escaped quote.
std::vector<std::string> split_csv_line(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool quoted = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (quoted) {
            if (c == '"' && i + 1 < line.size() && line[i + 1] == '"') {
                current += '"';
                ++i;
            } else if (c == '"') {
                quoted = false;
            } else {
                current += c;
            }
        } else if (c == '"') {
            quoted = true;
        } else if (c == ',') {
            fields.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    fields.push_back(current);
    return fields;
}

Student build_student(const ParsedArgs& p) {
    Student s;
    s.id = parse_id(require_option(p, "id"));
    s.name = validate_name(require_option(p, "name"), "name");
    s.surname = validate_name(require_option(p, "surname"), "surname");
    s.department = validate_department(require_option(p, "dept"));
    s.email = validate_email(require_option(p, "email"));
    return s;
}

int cmd_add(const ParsedArgs& p, StudentRepository& repo, std::ostream& out) {
    expect_only(p, {"id", "name", "surname", "dept", "email"});
    const Student s = build_student(p);
    repo.add(s);
    out << "Student " << s.id << " added: " << s.name << " " << s.surname << "\n";
    return kExitOk;
}

int cmd_list(const ParsedArgs& p, StudentRepository& repo, std::ostream& out) {
    expect_only(p, {"dept", "format"});
    std::string dept;
    if (const auto raw = optional_option(p, "dept")) {
        dept = validate_department(*raw);
    }
    const std::string format = optional_option(p, "format").value_or("table");
    if (format != "table" && format != "csv") {
        throw UsageError("--format must be 'table' or 'csv'");
    }
    const auto students = repo.list(dept);
    if (format == "csv") {
        print_csv(students, out);
    } else if (students.empty()) {
        out << "No students found.\n";
    } else {
        print_table(students, out);
        out << students.size() << " student(s)\n";
    }
    return kExitOk;
}

int cmd_get(const ParsedArgs& p, StudentRepository& repo, std::ostream& out, std::ostream& err) {
    expect_only(p, {"id"});
    const int id = parse_id(require_option(p, "id"));
    const auto student = repo.get(id);
    if (!student) {
        err << "Error: student " << id << " not found\n";
        return kExitUserError;
    }
    print_table({*student}, out);
    return kExitOk;
}

int cmd_update(const ParsedArgs& p, StudentRepository& repo, std::ostream& out,
               std::ostream& err) {
    expect_only(p, {"id", "name", "surname", "dept", "email"});
    const int id = parse_id(require_option(p, "id"));
    StudentUpdate changes;
    if (const auto v = optional_option(p, "name")) changes.name = validate_name(*v, "name");
    if (const auto v = optional_option(p, "surname")) changes.surname = validate_name(*v, "surname");
    if (const auto v = optional_option(p, "dept")) changes.department = validate_department(*v);
    if (const auto v = optional_option(p, "email")) changes.email = validate_email(*v);
    if (changes.empty()) {
        throw UsageError("update needs at least one of --name, --surname, --dept, --email");
    }
    if (!repo.update(id, changes)) {
        err << "Error: student " << id << " not found\n";
        return kExitUserError;
    }
    out << "Student " << id << " updated\n";
    return kExitOk;
}

int cmd_delete(const ParsedArgs& p, StudentRepository& repo, std::ostream& out,
               std::ostream& err) {
    expect_only(p, {"id"});
    const int id = parse_id(require_option(p, "id"));
    if (!repo.remove(id)) {
        err << "Error: student " << id << " not found\n";
        return kExitUserError;
    }
    out << "Student " << id << " deleted\n";
    return kExitOk;
}

int cmd_import(const ParsedArgs& p, StudentRepository& repo, std::istream& in,
               std::ostream& out) {
    expect_only(p, {});
    const std::vector<Student> students = parse_csv(in);
    if (students.empty()) {
        throw UsageError("import received no rows (send CSV on standard input)");
    }
    const std::size_t n = repo.import_all(students);
    out << "Imported " << n << " student(s) in one transaction\n";
    return kExitOk;
}

}  // namespace

std::string usage_text() {
    return
        "Student Information System (sis)\n"
        "\n"
        "Usage: sis <command> [options]\n"
        "\n"
        "Commands:\n"
        "  add     --id N --name X --surname X --dept X --email X   add a student\n"
        "  list    [--dept X] [--format table|csv]                  list students\n"
        "  get     --id N                                           show one student\n"
        "  update  --id N [--name X] [--surname X] [--dept X] [--email X]\n"
        "                                                           change a student\n"
        "  delete  --id N                                           delete a student\n"
        "  count                                                    number of students\n"
        "  import                                                   read CSV from stdin,\n"
        "                                                           all rows or none\n"
        "  init                                                     create the table\n"
        "  help                                                     this text\n"
        "\n"
        "Exit codes: 0 ok, 1 input/usage error or not found, 2 database error\n";
}

ParsedArgs parse_args(const std::vector<std::string>& args) {
    ParsedArgs parsed;
    if (args.empty()) {
        parsed.command = "help";
        return parsed;
    }
    parsed.command = args[0];
    if (parsed.command == "--help" || parsed.command == "-h") {
        parsed.command = "help";
        return parsed;
    }
    if (kCommands.count(parsed.command) == 0) {
        throw UsageError("unknown command '" + parsed.command + "' (try: sis help)");
    }

    for (std::size_t i = 1; i < args.size(); ++i) {
        const std::string& token = args[i];
        if (token.rfind("--", 0) != 0 || token.size() <= 2) {
            throw UsageError("unexpected argument '" + token + "' (options start with --)");
        }
        std::string key;
        std::string value;
        const std::size_t eq = token.find('=');
        if (eq != std::string::npos) {
            key = token.substr(2, eq - 2);
            value = token.substr(eq + 1);
        } else {
            key = token.substr(2);
            if (i + 1 >= args.size()) {
                throw UsageError("option --" + key + " needs a value");
            }
            value = args[++i];
        }
        if (kAllowedOptions.count(key) == 0) {
            throw UsageError("unknown option --" + key);
        }
        if (parsed.options.count(key) != 0) {
            throw UsageError("option --" + key + " was given twice");
        }
        parsed.options[key] = value;
    }
    return parsed;
}

bool command_needs_database(const std::string& command) {
    return command != "help";
}

std::vector<Student> parse_csv(std::istream& in) {
    std::vector<Student> students;
    std::string line;
    std::size_t line_number = 0;
    while (std::getline(in, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (trim(line).empty()) {
            continue;
        }
        if (line_number == 1 && line.rfind("id,", 0) == 0) {
            continue;  // header row
        }
        const auto fields = split_csv_line(line);
        if (fields.size() != 5) {
            throw ValidationError("CSV line " + std::to_string(line_number) +
                                  ": expected 5 columns (id,name,surname,department,email)");
        }
        try {
            Student s;
            s.id = parse_id(fields[0]);
            s.name = validate_name(fields[1], "name");
            s.surname = validate_name(fields[2], "surname");
            s.department = validate_department(fields[3]);
            s.email = validate_email(fields[4]);
            students.push_back(std::move(s));
        } catch (const ValidationError& e) {
            throw ValidationError("CSV line " + std::to_string(line_number) + ": " + e.what());
        }
    }
    return students;
}

int run_command(const ParsedArgs& parsed, StudentRepository& repo, std::istream& in,
                std::ostream& out, std::ostream& err) {
    Logger& log = Logger::instance();
    try {
        const std::string& c = parsed.command;
        if (c == "help") {
            out << usage_text();
            return kExitOk;
        }
        if (c == "init") {
            repo.ensure_schema();
            log.info("database initialised (table students is ready)");
            out << "Database is ready\n";
            return kExitOk;
        }
        repo.ensure_schema();
        if (c == "add") return cmd_add(parsed, repo, out);
        if (c == "list") return cmd_list(parsed, repo, out);
        if (c == "get") return cmd_get(parsed, repo, out, err);
        if (c == "update") return cmd_update(parsed, repo, out, err);
        if (c == "delete") return cmd_delete(parsed, repo, out, err);
        if (c == "import") return cmd_import(parsed, repo, in, out);
        if (c == "count") {
            expect_only(parsed, {});
            out << repo.count() << "\n";
            return kExitOk;
        }
        throw UsageError("unknown command '" + c + "'");
    } catch (const ValidationError& e) {
        log.warn(std::string("validation failed: ") + e.what());
        err << "Invalid input: " << e.what() << "\n";
        return kExitUserError;
    } catch (const UsageError& e) {
        log.warn(std::string("usage error: ") + e.what());
        err << "Usage error: " << e.what() << "\n";
        return kExitUserError;
    } catch (const DuplicateError& e) {
        err << "Error: " << e.what() << "\n";
        return kExitUserError;
    } catch (const pqxx::broken_connection& e) {
        log.error(std::string("database connection lost: ") + e.what());
        err << "Database error: connection problem\n";
        return kExitDbError;
    } catch (const pqxx::sql_error& e) {
        log.error(std::string("database error: ") + e.what());
        err << "Database error: the operation failed and was rolled back (see the log)\n";
        return kExitDbError;
    } catch (const std::exception& e) {
        log.error(std::string("unexpected error: ") + e.what());
        err << "Unexpected error: " << e.what() << "\n";
        return kExitDbError;
    }
}

}  // namespace sis
