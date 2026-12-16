#pragma once

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <pqxx/pqxx>

#include "student.hpp"

namespace sis {

// A rule of the data was broken: same id or same email already exists.
class DuplicateError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// All SQL lives here. Every public method that writes opens its own
// transaction and commits only when everything succeeded. If an exception
// leaves the method, the transaction is rolled back automatically.
class StudentRepository {
public:
    explicit StudentRepository(pqxx::connection& connection);

    // Creates the table if it does not exist (safe to call repeatedly).
    void ensure_schema();

    // Throws DuplicateError when id or email already exist.
    void add(const Student& student);

    std::optional<Student> get(int id);

    // Sorted by id. An empty filter returns everyone; otherwise only the
    // given department (case-insensitive).
    std::vector<Student> list(const std::string& department_filter = "");

    // Returns false when the student does not exist.
    // Throws DuplicateError when the new email belongs to someone else.
    bool update(int id, const StudentUpdate& changes);

    // Returns false when the student does not exist.
    bool remove(int id);

    std::size_t count();

    // All-or-nothing: inserts every student in ONE transaction. If any row
    // fails (for example a duplicate), nothing is stored.
    std::size_t import_all(const std::vector<Student>& students);

private:
    pqxx::connection& conn_;
};

// Opens a connection, retrying a few times because the database container
// may still be starting. Throws pqxx::broken_connection when all attempts fail.
pqxx::connection connect_with_retry(const std::string& connection_string, int attempts,
                                    int delay_seconds);

}  // namespace sis
