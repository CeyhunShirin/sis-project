#!/usr/bin/env bash
# Starts the whole system:
#   network + volumes -> PostgreSQL container -> wait for the database ->
#   build the C++ image -> application container -> create the table.
#
# Idempotent: you can run it as many times as you like. Things that already
# exist and are healthy are left alone. If a step fails, only the resources
# created by THIS run are removed again (your old data is never touched).
set -euo pipefail

# shellcheck source=scripts/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

CREATED_CONTAINERS=()
CREATED_NETWORK=""
CREATED_VOLUMES=()

cleanup() {
  local status=$?
  if ((status != 0)); then
    warn "start.sh failed (exit code ${status}); undoing what this run created"
    local name
    for name in ${CREATED_CONTAINERS[@]+"${CREATED_CONTAINERS[@]}"}; do
      docker rm -f "${name}" >/dev/null 2>&1 || true
    done
    if [[ -n "${CREATED_NETWORK}" ]]; then
      docker network rm "${CREATED_NETWORK}" >/dev/null 2>&1 || true
    fi
    for name in ${CREATED_VOLUMES[@]+"${CREATED_VOLUMES[@]}"}; do
      docker volume rm "${name}" >/dev/null 2>&1 || true
    done
  fi
}
trap cleanup EXIT
trap 'exit 130' INT TERM

ensure_network() {
  if network_exists "${NETWORK_NAME}"; then
    log "network ${NETWORK_NAME}: already exists"
  else
    docker network create --driver bridge "${NETWORK_NAME}" >/dev/null
    CREATED_NETWORK="${NETWORK_NAME}"
    log "network ${NETWORK_NAME}: created"
  fi
}

ensure_volume() {
  local name="$1"
  if volume_exists "${name}"; then
    log "volume ${name}: already exists"
  else
    docker volume create "${name}" >/dev/null
    CREATED_VOLUMES+=("${name}")
    log "volume ${name}: created"
  fi
}

ensure_database() {
  if container_running "${DB_CONTAINER}"; then
    log "database container ${DB_CONTAINER}: already running"
  elif container_exists "${DB_CONTAINER}"; then
    docker start "${DB_CONTAINER}" >/dev/null
    log "database container ${DB_CONTAINER}: started"
  else
    log "pulling/starting ${POSTGRES_IMAGE} ..."
    # The password is passed by name (-e POSTGRES_PASSWORD) so it does not
    # show up in the process list.
    POSTGRES_PASSWORD="${DB_PASSWORD}" docker run -d \
      --name "${DB_CONTAINER}" \
      --network "${NETWORK_NAME}" \
      -v "${VOLUME_NAME}:/var/lib/postgresql/data" \
      -e POSTGRES_DB="${DB_NAME}" \
      -e POSTGRES_USER="${DB_USER}" \
      -e POSTGRES_PASSWORD \
      "${POSTGRES_IMAGE}" >/dev/null
    CREATED_CONTAINERS+=("${DB_CONTAINER}")
    log "database container ${DB_CONTAINER}: created"
  fi
}

wait_for_database() {
  log "waiting for the database (up to ${DB_WAIT_TIMEOUT}s) ..."
  local waited=0
  until db_ready; do
    if ! container_running "${DB_CONTAINER}"; then
      docker logs --tail 20 "${DB_CONTAINER}" >&2 || true
      die "database container stopped unexpectedly"
    fi
    if ((waited >= DB_WAIT_TIMEOUT)); then
      docker logs --tail 20 "${DB_CONTAINER}" >&2 || true
      die "database not ready after ${DB_WAIT_TIMEOUT}s"
    fi
    sleep 1
    waited=$((waited + 1))
  done
  log "database is ready (after ${waited}s)"
}

build_image() {
  local image
  image="$(app_image)"
  log "building image ${image} (cached layers make this fast) ..."
  # No attestation manifest: it embeds a timestamp, which would change the image id on every
  # build and make the next start replace a perfectly good container.
  BUILDX_NO_DEFAULT_ATTESTATIONS=1 docker build --tag "${image}" "${PROJECT_ROOT}"
}

ensure_application() {
  local image wanted_id current_id
  image="$(app_image)"
  wanted_id="$(docker image inspect --format '{{.Id}}' "${image}")"

  if container_exists "${APP_CONTAINER}"; then
    current_id="$(docker container inspect --format '{{.Image}}' "${APP_CONTAINER}")"
    if [[ "${current_id}" == "${wanted_id}" ]] && container_running "${APP_CONTAINER}"; then
      log "application container ${APP_CONTAINER}: already running the current image"
      return
    fi
    log "application container ${APP_CONTAINER}: replacing (image changed or stopped)"
    docker rm -f "${APP_CONTAINER}" >/dev/null
  fi

  DB_HOST="${DB_CONTAINER}" DB_PORT=5432 docker run -d --init \
    --name "${APP_CONTAINER}" \
    --network "${NETWORK_NAME}" \
    -v "${LOG_VOLUME_NAME}:/var/log/sis" \
    -e DB_HOST -e DB_PORT -e DB_NAME -e DB_USER -e DB_PASSWORD \
    "${image}" >/dev/null
  CREATED_CONTAINERS+=("${APP_CONTAINER}")
  log "application container ${APP_CONTAINER}: created"
}

main() {
  load_env
  warn_default_password
  require_docker

  ensure_network
  ensure_volume "${VOLUME_NAME}"
  ensure_volume "${LOG_VOLUME_NAME}"
  ensure_database
  wait_for_database
  build_image
  ensure_application

  docker exec "${APP_CONTAINER}" sis init >/dev/null
  log "database table is ready"

  cat <<EOF

System is up. Try:
  ./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
  ./sis list
  ./sis help
Other scripts: scripts/status.sh  scripts/stop.sh  scripts/reset.sh  scripts/test.sh  scripts/push.sh
EOF
}

main "$@"
