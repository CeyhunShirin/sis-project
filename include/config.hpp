#pragma once

#include <string>

namespace sis {

// Database settings. In Docker they come from environment variables that
// the Bash scripts set from the .env file.
struct DbConfig {
    std::string host = "localhost";
    std::string port = "5432";
    std::string dbname = "sisdb";
    std::string user = "sis";
    std::string password;
    int connect_retries = 5;      // total attempts when the database is not ready yet
    int retry_delay_seconds = 1;  // pause between attempts

    // Reads DB_HOST, DB_PORT, DB_NAME, DB_USER, DB_PASSWORD, DB_CONNECT_RETRIES.
    // Uses the given prefix (default "DB_"); tests use "TEST_DB_".
    static DbConfig from_env(const std::string& prefix = "DB_");

    // libpq key=value connection string with the values quoted safely.
    std::string connection_string() const;
};

// Path of the log file (SIS_LOG_FILE, default /var/log/sis/sis.log).
std::string log_file_path();

}  // namespace sis
