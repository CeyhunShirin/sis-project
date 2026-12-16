#include "repository.hpp"

#include <chrono>
#include <thread>

#include "logger.hpp"

namespace sis {

namespace {

Student row_to_student(const pqxx::row& row) {
    Student s;
    s.id = row["id"].as<int>();
    s.name = row["name"].as<std::string>();
    s.surname = row["surname"].as<std::string>();
    s.department = row["department"].as<std::string>();
    s.email = row["email"].as<std::string>();
    return s;
}

// Turns a unique-constraint failure into a message the user can understand.
[[noreturn]] void throw_duplicate(const pqxx::unique_violation& e, const Student* student) {
    const std::string detail = e.what();
    if (detail.find("email") != std::string::npos) {
        throw DuplicateError("email is already used by another student" +
                             (student ? " ('" + student->email + "')" : std::string()));
    }
    throw DuplicateError("a student with this id already exists" +
                         (student ? " (id " + std::to_string(student->id) + ")" : std::string()));
}

void insert_student(pqxx::work& tx, const Student& s) {
    tx.exec_params(
        "INSERT INTO students (id, name, surname, department, email) "
        "VALUES ($1, $2, $3, $4, $5)",
        s.id, s.name, s.surname, s.department, s.email);
}

}  // namespace

StudentRepository::StudentRepository(pqxx::connection& connection) : conn_(connection) {}

void StudentRepository::ensure_schema() {
    pqxx::work tx(conn_);
    tx.exec(
        "CREATE TABLE IF NOT EXISTS students ("
        "  id         INTEGER PRIMARY KEY CHECK (id > 0),"
        "  name       VARCHAR(100) NOT NULL,"
        "  surname    VARCHAR(100) NOT NULL,"
        "  department VARCHAR(60)  NOT NULL,"
        "  email      VARCHAR(100) NOT NULL UNIQUE,"
        "  created_at TIMESTAMPTZ  NOT NULL DEFAULT now()"
        ")");
    tx.commit();
}

void StudentRepository::add(const Student& student) {
    try {
        pqxx::work tx(conn_);
        insert_student(tx, student);
        tx.commit();
    } catch (const pqxx::unique_violation& e) {
        Logger::instance().warn("add rejected for id " + std::to_string(student.id) +
                                ": duplicate");
        throw_duplicate(e, &student);
    }
    Logger::instance().info("student added: id " + std::to_string(student.id));
}

std::optional<Student> StudentRepository::get(int id) {
    pqxx::work tx(conn_);
    const pqxx::result res = tx.exec_params(
        "SELECT id, name, surname, department, email FROM students WHERE id = $1", id);
    tx.commit();
    if (res.empty()) {
        return std::nullopt;
    }
    return row_to_student(res[0]);
}

std::vector<Student> StudentRepository::list(const std::string& department_filter) {
    pqxx::work tx(conn_);
    pqxx::result res;
    if (department_filter.empty()) {
        res = tx.exec("SELECT id, name, surname, department, email FROM students ORDER BY id");
    } else {
        res = tx.exec_params(
            "SELECT id, name, surname, department, email FROM students "
            "WHERE lower(department) = lower($1) ORDER BY id",
            department_filter);
    }
    tx.commit();

    std::vector<Student> students;
    students.reserve(res.size());
    for (const auto& row : res) {
        students.push_back(row_to_student(row));
    }
    return students;
}

bool StudentRepository::update(int id, const StudentUpdate& changes) {
    if (changes.empty()) {
        throw std::invalid_argument("update needs at least one field to change");
    }
    try {
        pqxx::work tx(conn_);
        // COALESCE keeps the old value for fields that were not given.
        const pqxx::result res = tx.exec_params(
            "UPDATE students SET "
            "  name       = COALESCE($2, name),"
            "  surname    = COALESCE($3, surname),"
            "  department = COALESCE($4, department),"
            "  email      = COALESCE($5, email) "
            "WHERE id = $1",
            id, changes.name, changes.surname, changes.department, changes.email);
        const bool found = res.affected_rows() > 0;
        tx.commit();
        Logger::instance().info(std::string(found ? "student updated" : "update: not found") +
                                ": id " + std::to_string(id));
        return found;
    } catch (const pqxx::unique_violation& e) {
        Logger::instance().warn("update rejected for id " + std::to_string(id) + ": duplicate");
        throw_duplicate(e, nullptr);
    }
}

bool StudentRepository::remove(int id) {
    pqxx::work tx(conn_);
    const pqxx::result res = tx.exec_params("DELETE FROM students WHERE id = $1", id);
    const bool found = res.affected_rows() > 0;
    tx.commit();
    Logger::instance().info(std::string(found ? "student deleted" : "delete: not found") +
                            ": id " + std::to_string(id));
    return found;
}

std::size_t StudentRepository::count() {
    pqxx::work tx(conn_);
    const pqxx::row row = tx.exec1("SELECT count(*) FROM students");
    tx.commit();
    return row[0].as<std::size_t>();
}

std::size_t StudentRepository::import_all(const std::vector<Student>& students) {
    std::size_t done = 0;
    try {
        pqxx::work tx(conn_);
        for (const auto& s : students) {
            insert_student(tx, s);
            ++done;
        }
        tx.commit();
    } catch (const pqxx::unique_violation& e) {
        // The work object went out of scope without commit(): full rollback.
        Logger::instance().warn("import rolled back after " + std::to_string(done) +
                                " rows: duplicate");
        const Student* failed = done < students.size() ? &students[done] : nullptr;
        throw_duplicate(e, failed);
    }
    Logger::instance().info("import committed: " + std::to_string(done) + " students");
    return done;
}

pqxx::connection connect_with_retry(const std::string& connection_string, int attempts,
                                    int delay_seconds) {
    for (int attempt = 1;; ++attempt) {
        try {
            return pqxx::connection(connection_string);
        } catch (const pqxx::broken_connection& e) {
            Logger::instance().warn("database connection attempt " + std::to_string(attempt) +
                                    "/" + std::to_string(attempts) + " failed");
            if (attempt >= attempts) {
                throw;
            }
            std::this_thread::sleep_for(std::chrono::seconds(delay_seconds));
        }
    }
}

}  // namespace sis
