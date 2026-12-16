#!/usr/bin/env bash
# Builds the application image and pushes it to Docker Hub as
#   <DOCKERHUB_USER>/<IMAGE_NAME>:<IMAGE_TAG>   and   :latest
#
# Login: run "docker login" once yourself, or export DOCKERHUB_TOKEN (a Docker
# Hub access token) in your shell and this script logs in for you.
# The token is read from the environment only and is never printed or stored.
set -euo pipefail

# shellcheck source=scripts/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

main() {
  load_env
  require_docker

  local user
  user="$(image_user)"
  [[ "${user}" != "local" ]] || die "set DOCKERHUB_USER in .env to your Docker Hub user name first"

  local image latest
  image="$(app_image)"
  latest="${user}/${IMAGE_NAME}:latest"

  log "building ${image} ..."
  docker build --tag "${image}" --tag "${latest}" "${PROJECT_ROOT}"

  if [[ -n "${DOCKERHUB_TOKEN:-}" ]]; then
    log "logging in to Docker Hub as ${user} (token from environment)"
    printf '%s' "${DOCKERHUB_TOKEN}" | docker login --username "${user}" --password-stdin >/dev/null
  fi

  log "pushing ${image} ..."
  if ! docker push "${image}"; then
    die "push failed - are you logged in? run: docker login"
  fi
  docker push "${latest}"

  log "done: https://hub.docker.com/r/${user}/${IMAGE_NAME}"
  log "remember: the repository must be PUBLIC (Docker Hub > Settings) and linked in README.md"
}

main "$@"
