# Installation Guide

These steps were written for **Ubuntu 22.04 / 24.04**. Any Linux with Docker
works the same way. On Windows use WSL2 with Ubuntu and Docker Desktop (WSL
integration turned on).

## 1. What you need

| Tool | Why | Check |
|---|---|---|
| Docker Engine 20.10+ | runs the containers | `docker --version` |
| Git | get the code | `git --version` |
| Bash 4+ | the scripts | `bash --version` |
| ShellCheck (optional) | lint the scripts | `shellcheck --version` |
| CMake, g++, libpqxx-dev, libgtest-dev (optional) | build and test **without** Docker | `cmake --version` |

You do **not** need a C++ compiler or PostgreSQL on your computer to run the
project; both live inside Docker.

## 2. Install Docker and Git (Ubuntu)

```bash
sudo apt-get update
sudo apt-get install -y docker.io git shellcheck
sudo systemctl enable --now docker
sudo usermod -aG docker "$USER"    # lets you run docker without sudo
newgrp docker                      # or log out and log in again
docker run --rm hello-world        # must print "Hello from Docker!"
```

## 3. Get the project

```bash
git clone https://github.com/CeyhunShirin/sis-project.git
cd sis-project
```

## 4. Configure

```bash
cp .env.example .env
nano .env        # set DB_PASSWORD; set DOCKERHUB_USER to your Docker Hub name
```

`scripts/start.sh` creates `.env` from `.env.example` by itself if it is
missing, but then the example password is used, so change it. The `.env` file
is ignored by Git and must never be committed.

| Variable | Meaning | Default |
|---|---|---|
| `DB_NAME`, `DB_USER`, `DB_PASSWORD` | database name, user, password | `sisdb`, `sis`, *(set it)* |
| `POSTGRES_IMAGE` | official PostgreSQL image | `postgres:16` |
| `DB_WAIT_TIMEOUT` | seconds to wait for the database | `60` |
| `NETWORK_NAME`, `VOLUME_NAME`, `LOG_VOLUME_NAME` | Docker network / data volume / log volume | `sis-net`, `sis-pgdata`, `sis-logs` |
| `DB_CONTAINER`, `APP_CONTAINER` | container names | `sis-db`, `sis-app` |
| `DOCKERHUB_USER`, `IMAGE_NAME`, `IMAGE_TAG` | image name `user/name:tag` | *(set user)*, `sis-project-app`, `v1.0` |

## 5. Start and verify

```bash
./scripts/start.sh       # first run pulls postgres and builds the image (a few minutes)
./scripts/status.sh      # everything should say running / present, "Overall: OK"
./sis add --id 1 --name Test --surname User --dept CSE --email test@school.edu
./sis list
```

Run `./scripts/start.sh` a second time to check that nothing breaks
(it is idempotent).

## 6. Run the tests

```bash
./scripts/test.sh
```

This builds a test image and runs all tests against a separate database
(`<DB_NAME>_test`) inside the running PostgreSQL container.

To build and test **without** Docker (optional):

```bash
sudo apt-get install -y cmake g++ make pkg-config libpqxx-dev libgtest-dev
cmake -S . -B build && cmake --build build -j"$(nproc)"
# needs a PostgreSQL you can connect to; this database's students table is dropped!
TEST_DB_HOST=localhost TEST_DB_PORT=5432 TEST_DB_NAME=sis_test \
TEST_DB_USER=sis TEST_DB_PASSWORD=secret ctest --test-dir build --output-on-failure
```

## 7. Publish the image (Docker Hub)

1. Create a Docker Hub account with the **school e-mail**.
2. Log in: `docker login` (or `export DOCKERHUB_TOKEN=<access token>` and the script logs in for you).
3. Set `DOCKERHUB_USER` in `.env`, then run `./scripts/push.sh`.
4. On hub.docker.com open the repository → *Settings* → make it **Public**.
5. Put the link in `README.md`.

## 8. Stop and clean up

```bash
./scripts/stop.sh            # containers + network removed, data kept
./scripts/reset.sh           # also deletes the data volumes (asks first)
./scripts/reset.sh --yes --image   # no question, also removes the image
```

## Troubleshooting

| Problem | Cause and fix |
|---|---|
| `cannot talk to the Docker daemon` | Docker is not running (`sudo systemctl start docker`) or you are not in the `docker` group (step 2). |
| `permission denied ... docker.sock` | Same: add yourself to the `docker` group and log in again. |
| `database not ready after 60s` | Slow disk or first start. Look at `docker logs sis-db`. Raise `DB_WAIT_TIMEOUT` in `.env`. |
| `password authentication failed` after changing `DB_PASSWORD` | The database was created with the old password and keeps it in the volume. Run `./scripts/reset.sh` and start again. |
| `port ... already allocated` | The scripts do not publish ports, so this comes from another program. Check `docker ps`. |
| `the application is not running` | Run `./scripts/start.sh`. |
| `push failed` | Run `docker login`; make sure `DOCKERHUB_USER` is your exact Docker Hub user name. |
| Turkish characters look wrong | Use a UTF-8 terminal (`locale` should show `UTF-8`). |
