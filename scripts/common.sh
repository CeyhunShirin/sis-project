#!/usr/bin/env bash
# Shared helpers for the scripts in this folder.
# This file is sourced by the other scripts; it is not meant to be run alone.

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

log() { printf '[%s] %s\n' "$(date +%H:%M:%S)" "$*"; }
warn() { printf '[%s] WARNING: %s\n' "$(date +%H:%M:%S)" "$*" >&2; }
die() {
  printf 'ERROR: %s\n' "$*" >&2
  exit 1
}

# Reads KEY=VALUE lines from .env and exports them. The file is parsed, not
# executed, so a stray "$(...)" in it can never run as a command.
load_env() {
  local env_file="${PROJECT_ROOT}/.env"
  if [[ ! -f "${env_file}" ]]; then
    [[ -f "${PROJECT_ROOT}/.env.example" ]] || die ".env.example is missing"
    cp "${PROJECT_ROOT}/.env.example" "${env_file}"
    warn "created .env from .env.example - please change DB_PASSWORD and DOCKERHUB_USER"
  fi

  local line key value
  while IFS= read -r line || [[ -n "${line}" ]]; do
    line="${line%$'\r'}"
    [[ -z "${line}" || "${line}" == \#* ]] && continue
    [[ "${line}" == *=* ]] || continue
    key="${line%%=*}"
    value="${line#*=}"
    [[ "${key}" =~ ^[A-Za-z_][A-Za-z0-9_]*$ ]] || die "bad variable name in .env: ${key}"
    # remove one pair of surrounding quotes
    if [[ "${value}" =~ ^\"(.*)\"$ || "${value}" =~ ^\'(.*)\'$ ]]; then
      value="${BASH_REMATCH[1]}"
    fi
    export "${key}=${value}"
  done <"${env_file}"

  : "${DB_NAME:=sisdb}"
  : "${DB_USER:=sis}"
  : "${DB_PASSWORD:?DB_PASSWORD must be set in .env}"
  : "${POSTGRES_IMAGE:=postgres:16}"
  : "${DB_WAIT_TIMEOUT:=60}"
  : "${NETWORK_NAME:=sis-net}"
  : "${VOLUME_NAME:=sis-pgdata}"
  : "${LOG_VOLUME_NAME:=sis-logs}"
  : "${DB_CONTAINER:=sis-db}"
  : "${APP_CONTAINER:=sis-app}"
  : "${DOCKERHUB_USER:=}"
  : "${IMAGE_NAME:=sis-project-app}"
  : "${IMAGE_TAG:=v1.0}"

  [[ "${DB_WAIT_TIMEOUT}" =~ ^[0-9]+$ ]] || die "DB_WAIT_TIMEOUT must be a number"
  [[ "${DB_NAME}" =~ ^[A-Za-z_][A-Za-z0-9_]*$ ]] || die "DB_NAME may only use letters, digits and _"
  [[ "${DB_USER}" =~ ^[A-Za-z_][A-Za-z0-9_]*$ ]] || die "DB_USER may only use letters, digits and _"
}

# Called by start.sh only, so ./sis and status.sh stay quiet.
warn_default_password() {
  if [[ "${DB_PASSWORD}" == "change_me_please" ]]; then
    warn "DB_PASSWORD still has the example value; change it in .env (before the first start)"
  fi
}

# Docker Hub user name, lower-case, or "local" when none is configured yet.
image_user() {
  local user="${DOCKERHUB_USER,,}"
  if [[ -z "${user}" || "${user}" == "your_dockerhub_user" ]]; then
    printf 'local'
  else
    printf '%s' "${user}"
  fi
}

# Full image name, e.g. itu20240001/sis-project-app:v1.0
app_image() {
  printf '%s/%s:%s' "$(image_user)" "${IMAGE_NAME}" "${IMAGE_TAG}"
}

require_docker() {
  command -v docker >/dev/null 2>&1 || die "docker is not installed (see INSTALL.md)"
  docker info >/dev/null 2>&1 || die "cannot talk to the Docker daemon (is it running? are you in the docker group?)"
}

container_exists() { docker container inspect "$1" >/dev/null 2>&1; }
network_exists() { docker network inspect "$1" >/dev/null 2>&1; }
volume_exists() { docker volume inspect "$1" >/dev/null 2>&1; }

container_running() {
  [[ "$(docker container inspect -f '{{.State.Running}}' "$1" 2>/dev/null || true)" == "true" ]]
}

# True when the database accepts TCP connections. We use 127.0.0.1 on
# purpose: during first start the official image runs a temporary server that
# listens only on a unix socket, and that one must not count as "ready".
db_ready() {
  docker exec "${DB_CONTAINER}" pg_isready -q -h 127.0.0.1 -U "${DB_USER}" -d "${DB_NAME}" >/dev/null 2>&1
}

# Stops and removes both containers and the network. Volumes are kept.
# Safe to run when nothing exists.
teardown_runtime() {
  local name
  for name in "${APP_CONTAINER}" "${DB_CONTAINER}"; do
    if container_exists "${name}"; then
      log "removing container ${name}"
      docker rm -f "${name}" >/dev/null
    fi
  done
  if network_exists "${NETWORK_NAME}"; then
    log "removing network ${NETWORK_NAME}"
    docker network rm "${NETWORK_NAME}" >/dev/null
  fi
}
