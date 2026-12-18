# Student Information System (SIS) in Docker

A command-line **Student Information System** written in **C++17**. It stores
students in **PostgreSQL** and runs in **Docker containers** that are managed
with plain **Bash scripts** (no Docker Compose).

Course: System Programming - individual term project.

| | |
|---|---|
| Language | C++17 (CMake, libpqxx) |
| Database | PostgreSQL 16 (official image, named volume) |
| Orchestration | Bash: `scripts/start.sh`, `stop.sh`, `reset.sh`, `status.sh`, `push.sh` |
| Tests | GoogleTest: unit tests + integration tests against a real PostgreSQL |
| CI | GitHub Actions (`.github/workflows/ci.yml`) |
| **Docker Hub image** | **https://hub.docker.com/r/ceyhunsirin/sis-project-app** |

**PostgreSQL version:** the course text says `postgres:latest`. This project uses `postgres:16` on purpose, so the
database version does not change under a running project. To use `latest`, set `POSTGRES_IMAGE=postgres:latest` in `.env`.

Pull and run the published image: `docker pull ceyhunsirin/sis-project-app:v1.0`
(the image only contains the C++ program; use `./scripts/start.sh` for the full system).

## What it does

```text
$ ./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
Student 1001 added: Ali Yilmaz
$ ./sis list
ID    NAME  SURNAME  DEPARTMENT  EMAIL
1001  Ali   Yilmaz   CSE         ali@school.edu
1 student(s)
```

Features: add, list (with department filter, table or CSV output), get,
update, delete, count, and an **all-or-nothing CSV import** that shows
transaction commit and rollback. Every input is validated, every error gives
a clear message, and every action is written to a log file.

## Architecture

```text
 your terminal                     Docker (private bridge network "sis-net")
 ┌────────────┐   docker exec   ┌─────────────────────┐        ┌──────────────────┐
 │  ./sis ... │ ──────────────► │ sis-app             │  TCP   │ sis-db           │
 └────────────┘                 │ C++ program (libpqxx)│ ─────► │ PostgreSQL 16    │
                                │ log: /var/log/sis    │ :5432  │ data: sis-pgdata │
                                └─────────────────────┘        └──────────────────┘
                                   volume sis-logs                 (volume)
```

* **Container 1 - `sis-db`**: official `postgres` image. Data lives in the
  named volume `sis-pgdata`, so it survives `stop.sh`.
* **Container 2 - `sis-app`**: built from our own `Dockerfile` (multi-stage,
  runs as a non-root user). It stays running; `./sis` runs the program inside
  it with `docker exec`.
* The database is **not published** to the host. Only the app container can
  reach it, over the private network.

## Quick start

Requirements: Ubuntu (or any Linux) with Docker. Details are in [INSTALL.md](INSTALL.md).

```bash
git clone https://github.com/CeyhunShirin/sis-project.git
cd sis-project
./scripts/start.sh          # creates network + volumes, starts PostgreSQL,
                            # waits for it, builds the C++ image, starts the app
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./scripts/status.sh
./scripts/stop.sh           # remove containers + network, KEEP the data
./scripts/reset.sh --yes    # remove everything including the data
```

`start.sh` is **idempotent**: running it twice is safe. The full list of
commands is in [MANUAL.md](MANUAL.md).

## Bash scripts

| Script | Purpose |
|---|---|
| `scripts/start.sh` | Network, volumes, PostgreSQL, readiness check (`pg_isready`), image build, app container |
| `scripts/stop.sh` | Stops and removes containers and network, keeps data |
| `scripts/reset.sh` | Removes containers, network **and volumes** (asks first; `--image` also removes the image) |
| `scripts/status.sh` | Shows containers, network, volumes, database state; exit code 1 if not healthy |
| `scripts/push.sh` | Builds and pushes the image to Docker Hub (`:v1.0` and `:latest`) |
| `scripts/test.sh` | Runs unit + integration tests in Docker against a separate `sisdb_test` database |
| `scripts/common.sh` | Shared helper functions (sourced by the others) |

All scripts use `set -euo pipefail`, clean up after themselves on failure
(`trap`), read their settings from `.env`, and pass `shellcheck` without
warnings.

## Project layout

```text
.
├── CMakeLists.txt        build definition
├── Dockerfile            multi-stage image (build / test / runtime)
├── sis                   wrapper: runs the program in the app container
├── .env.example          settings template (copy to .env)
├── include/  src/        C++ source (validator, repository, cli, logger, config)
├── tests/                unit and integration tests
├── scripts/              Bash orchestration
├── docs/                 demo script, Q&A, GitHub work plan
├── .github/              CI workflow, PR and issue templates
├── README.md  INSTALL.md  MANUAL.md
└── LICENSE
```

## Code overview

| File | Responsibility |
|---|---|
| `src/validator.cpp` | Checks id, name, surname, department, email. Rejects anything unexpected. |
| `src/repository.cpp` | All SQL. Parameterised queries only (no string-built SQL). Each write is one transaction: commit on success, automatic rollback on any exception. |
| `src/cli.cpp` | Argument parsing, commands, output formatting, error-to-exit-code mapping |
| `src/logger.cpp` | Timestamped log file (`INFO` / `WARN` / `ERROR`) |
| `src/config.cpp` | Database settings from environment variables |
| `src/main.cpp` | Connects (with retries) and dispatches |

## Tests

```bash
./scripts/test.sh                       # in Docker, own test database
# or natively (needs cmake, g++, libpqxx-dev, libgtest-dev and a PostgreSQL):
cmake -S . -B build && cmake --build build
TEST_DB_HOST=localhost TEST_DB_NAME=sis_test TEST_DB_USER=sis TEST_DB_PASSWORD=... ctest --test-dir build --output-on-failure
```

Without `TEST_DB_HOST` the integration tests are skipped and only the unit
tests run. The integration tests drop and recreate the `students` table of
the test database, so never point them at real data.

## CI/CD

`.github/workflows/ci.yml` runs on every push and pull request:
ShellCheck → build + tests with a PostgreSQL service container → Docker image
build and smoke test. On a version tag (`v1.0`) it also pushes the image to
Docker Hub (repository secrets `DOCKERHUB_USERNAME` and `DOCKERHUB_TOKEN`).

## Git workflow

Git Flow style: `main` (stable), `develop` (integration), `feature/*`. All
changes go through a pull request with the self-review checklist. See
the [Git-Workflow wiki page](https://github.com/CeyhunShirin/sis-project/wiki/Git-Workflow).

## License

MIT, see [LICENSE](LICENSE).
