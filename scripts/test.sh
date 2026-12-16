#!/usr/bin/env bash
# Runs the unit and integration tests inside Docker.
# The integration tests use a SEPARATE database ("<DB_NAME>_test") on the
# running PostgreSQL container, so your real data is never touched.
set -euo pipefail

# shellcheck source=scripts/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

main() {
  load_env
  require_docker

  if ! container_running "${DB_CONTAINER}" || ! db_ready; then
    log "database is not running, starting the system first"
    "${SCRIPT_DIR}/start.sh"
  fi

  local test_db="${DB_NAME}_test"
  local exists
  exists="$(docker exec "${DB_CONTAINER}" psql -h 127.0.0.1 -U "${DB_USER}" -d postgres -tAc \
    "SELECT 1 FROM pg_database WHERE datname = '${test_db}'")"
  if [[ "${exists}" != "1" ]]; then
    docker exec "${DB_CONTAINER}" psql -h 127.0.0.1 -U "${DB_USER}" -d postgres -c \
      "CREATE DATABASE ${test_db}" >/dev/null
    log "created test database ${test_db}"
  fi

  log "building the test image ..."
  docker build --target test --tag sis-project-tests "${PROJECT_ROOT}"

  log "running tests ..."
  TEST_DB_HOST="${DB_CONTAINER}" TEST_DB_PORT=5432 TEST_DB_NAME="${test_db}" \
    TEST_DB_USER="${DB_USER}" TEST_DB_PASSWORD="${DB_PASSWORD}" \
    docker run --rm --network "${NETWORK_NAME}" \
    -e TEST_DB_HOST -e TEST_DB_PORT -e TEST_DB_NAME -e TEST_DB_USER -e TEST_DB_PASSWORD \
    sis-project-tests
}

main "$@"
