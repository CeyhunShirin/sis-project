#include <iostream>
#include <string>
#include <vector>

#include "cli.hpp"
#include "config.hpp"
#include "logger.hpp"
#include "repository.hpp"

int main(int argc, char* argv[]) {
    using namespace sis;

    Logger::instance().open(log_file_path());

    const std::vector<std::string> args(argv + 1, argv + argc);

    ParsedArgs parsed;
    try {
        parsed = parse_args(args);
    } catch (const UsageError& e) {
        Logger::instance().warn(std::string("usage error: ") + e.what());
        std::cerr << "Usage error: " << e.what() << "\n";
        return kExitUserError;
    }

    if (!command_needs_database(parsed.command)) {
        std::cout << usage_text();
        return kExitOk;
    }

    try {
        const DbConfig config = DbConfig::from_env();
        pqxx::connection connection =
            connect_with_retry(config.connection_string(), config.connect_retries,
                               config.retry_delay_seconds);
        StudentRepository repo(connection);
        return run_command(parsed, repo, std::cin, std::cout, std::cerr);
    } catch (const pqxx::broken_connection&) {
        // Never print the raw libpq message: it can contain connection details.
        Logger::instance().error("could not connect to the database");
        std::cerr << "Database error: cannot connect to the database. "
                     "Is it running? (./scripts/status.sh)\n";
        return kExitDbError;
    } catch (const std::exception& e) {
        Logger::instance().error(std::string("fatal: ") + e.what());
        std::cerr << "Fatal error: " << e.what() << "\n";
        return kExitDbError;
    }
}
