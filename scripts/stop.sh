#!/usr/bin/env bash
# Stops and removes the application container, the database container and the
# network. The data volumes are KEPT, so your students are still there after
# the next ./scripts/start.sh. Use ./scripts/reset.sh to delete the data.
# Safe to run when nothing is running.
set -euo pipefail

# shellcheck source=scripts/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

main() {
  load_env
  require_docker
  teardown_runtime
  log "stopped (data volumes ${VOLUME_NAME} and ${LOG_VOLUME_NAME} are kept)"
}

main "$@"
