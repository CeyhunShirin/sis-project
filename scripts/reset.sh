#!/usr/bin/env bash
# Removes EVERYTHING this project created: containers, network and the data
# volumes (all students are deleted!). Optionally the built image too.
#
# Usage: scripts/reset.sh [--yes] [--image]
#   --yes    do not ask for confirmation (needed when not run in a terminal)
#   --image  also remove the application image
set -euo pipefail

# shellcheck source=scripts/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

ASSUME_YES=0
REMOVE_IMAGE=0

usage() {
  sed -n '2,9p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
}

parse_args() {
  local arg
  for arg in "$@"; do
    case "${arg}" in
      -y | --yes) ASSUME_YES=1 ;;
      --image) REMOVE_IMAGE=1 ;;
      -h | --help)
        usage
        exit 0
        ;;
      *) die "unknown option '${arg}' (try --help)" ;;
    esac
  done
}

confirm() {
  ((ASSUME_YES == 1)) && return 0
  [[ -t 0 ]] || die "not a terminal: add --yes to confirm the reset"
  local answer
  read -r -p "This DELETES all students and logs. Type 'yes' to continue: " answer
  [[ "${answer}" == "yes" ]] || die "reset cancelled"
}

remove_volume() {
  if volume_exists "$1"; then
    docker volume rm "$1" >/dev/null
    log "removed volume $1"
  fi
}

main() {
  parse_args "$@"
  load_env
  require_docker
  confirm

  teardown_runtime
  remove_volume "${VOLUME_NAME}"
  remove_volume "${LOG_VOLUME_NAME}"

  if ((REMOVE_IMAGE == 1)); then
    local image
    image="$(app_image)"
    if docker image inspect "${image}" >/dev/null 2>&1; then
      docker image rm "${image}" >/dev/null
      log "removed image ${image}"
    fi
  fi
  log "reset complete"
}

main "$@"
