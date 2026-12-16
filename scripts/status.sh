#!/usr/bin/env bash
# Shows the state of containers, network, volumes and the database.
# Exit code: 0 when everything is up and the database answers, 1 otherwise
# (handy in scripts and in the demo).
set -euo pipefail

# shellcheck source=scripts/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

HEALTHY=1

show_container() {
  local name="$1" state
  if container_exists "${name}"; then
    state="$(docker container inspect --format '{{.State.Status}}' "${name}")"
    printf '  %-14s %-10s %s\n' "${name}" "${state}" \
      "$(docker container inspect --format '{{.Config.Image}}' "${name}")"
    [[ "${state}" == "running" ]] || HEALTHY=0
  else
    printf '  %-14s %s\n' "${name}" "missing"
    HEALTHY=0
  fi
}

show_resource() {
  local kind="$1" name="$2"
  if "${kind}_exists" "${name}"; then
    printf '  %-14s %s\n' "${name}" "present"
  else
    printf '  %-14s %s\n' "${name}" "missing"
    HEALTHY=0
  fi
}

main() {
  load_env
  require_docker

  echo "Containers:"
  show_container "${DB_CONTAINER}"
  show_container "${APP_CONTAINER}"

  echo "Network:"
  show_resource network "${NETWORK_NAME}"

  echo "Volumes:"
  show_resource volume "${VOLUME_NAME}"
  show_resource volume "${LOG_VOLUME_NAME}"

  echo "Image:"
  local image
  image="$(app_image)"
  if docker image inspect "${image}" >/dev/null 2>&1; then
    printf '  %s (present)\n' "${image}"
  else
    printf '  %s (not built yet)\n' "${image}"
  fi

  echo "Database:"
  if container_running "${DB_CONTAINER}" && db_ready; then
    echo "  accepting connections"
    if container_running "${APP_CONTAINER}"; then
      local count
      count="$(docker exec "${APP_CONTAINER}" sis count 2>/dev/null || echo '?')"
      echo "  students stored: ${count}"
    fi
  else
    echo "  NOT ready"
    HEALTHY=0
  fi

  if ((HEALTHY == 1)); then
    echo "Overall: OK"
  else
    echo "Overall: NOT running (start it with ./scripts/start.sh)"
    return 1
  fi
}

main "$@"
