#include "config.hpp"

#include <cstdlib>

namespace sis {

namespace {

std::string env_or(const std::string& name, const std::string& fallback) {
    const char* value = std::getenv(name.c_str());
    return (value != nullptr && *value != '\0') ? std::string(value) : fallback;
}

// libpq wants values with spaces, quotes or backslashes wrapped in single
// quotes, with ' and \ escaped by a backslash.
std::string quote(const std::string& value) {
    std::string out = "'";
    for (char c : value) {
        if (c == '\'' || c == '\\') {
            out += '\\';
        }
        out += c;
    }
    out += '\'';
    return out;
}

}  // namespace

DbConfig DbConfig::from_env(const std::string& prefix) {
    DbConfig cfg;
    cfg.host = env_or(prefix + "HOST", cfg.host);
    cfg.port = env_or(prefix + "PORT", cfg.port);
    cfg.dbname = env_or(prefix + "NAME", cfg.dbname);
    cfg.user = env_or(prefix + "USER", cfg.user);
    cfg.password = env_or(prefix + "PASSWORD", cfg.password);
    const std::string retries = env_or(prefix + "CONNECT_RETRIES", "");
    if (!retries.empty()) {
        try {
            const int parsed = std::stoi(retries);
            if (parsed >= 1 && parsed <= 60) {
                cfg.connect_retries = parsed;
            }
        } catch (const std::exception&) {
            // keep the default when the value is not a number
        }
    }
    return cfg;
}

std::string DbConfig::connection_string() const {
    std::string s = "host=" + quote(host) + " port=" + quote(port) + " dbname=" + quote(dbname) +
                    " user=" + quote(user);
    if (!password.empty()) {
        s += " password=" + quote(password);
    }
    s += " connect_timeout=5";
    return s;
}

std::string log_file_path() {
    return env_or("SIS_LOG_FILE", "/var/log/sis/sis.log");
}

}  // namespace sis
