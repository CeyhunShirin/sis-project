# Presentation: demo script and Q&A preparation

The presentation is 30 of the 100 points. Rubric: demo + explanation + Q&A +
slides. Practise this script twice on the computer you will present with.

## Before you walk in (5 minutes)

- [ ] Docker is running; `docker ps` works without sudo
- [ ] Repository cloned, `.env` set, you are in the project folder
- [ ] **Start from clean:** `./scripts/reset.sh --yes` (so the demo shows a real first start)
- [ ] The Docker image for `postgres:16` is already pulled (`docker pull postgres:16`), so Wi-Fi does not slow you down
- [ ] Slides open in a second window; GitHub repository, Actions page and Docker Hub page open in browser tabs

## Demo script (about 6 minutes)

| # | Say | Type / show |
|---|---|---|
| 1 | "The system has two containers, a PostgreSQL database and my C++ application, on a private network. No Docker Compose; Bash scripts do the orchestration." | Slide: architecture picture |
| 2 | "First start from nothing." | `./scripts/start.sh` while explaining the log lines: network, volumes, DB container, **wait for `pg_isready`**, image build, app container |
| 3 | "Idempotent: second run changes nothing." | `./scripts/start.sh` again. Point at the "already exists / already running" lines |
| 4 | "Status of everything." | `./scripts/status.sh` |
| 5 | "One full CRUD cycle." | `./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu` then `./sis list`, `./sis update --id 1001 --dept EEE`, `./sis get --id 1001`, `./sis delete --id 1001` |
| 6 | "Validation and errors." | `./sis add --id 1 --name Ali --surname Y --dept CSE --email wrong` (invalid email), `./sis get --id 99` (not found), add the same id twice (duplicate) |
| 7 | "Transaction: all or nothing." | Show `students.csv` with a duplicate in the last row, `./sis import < students.csv`, then `./sis count` is unchanged. Say: "the first rows were inserted, then rolled back" |
| 8 | "Logging." | `./sis logs 10` |
| 9 | "Data survives a restart." | `./scripts/stop.sh`, `./scripts/status.sh` (down), `./scripts/start.sh`, `./sis list` (data still there) |
| 10 | "Quality." | Browser: GitHub Actions run is green; Docker Hub page is public; `shellcheck -x sis scripts/*.sh` prints nothing |
| 11 | "Process." | GitHub Insights/commits, project board, closed issues, merged PRs, wiki |

If something fails live: stay calm, run `./scripts/status.sh` and
`docker logs sis-db`, explain what you see. Showing that you can debug is
worth more than a perfect run.

## Slides (about 8 slides)

1. Title, your name and student number
2. Goal and requirements
3. Architecture (the picture from README)
4. Docker design: network, volume, two containers, multi-stage Dockerfile, non-root user
5. Bash orchestration: idempotency, readiness check, `trap`, `set -euo pipefail`, shellcheck
6. C++ design: validator / repository / CLI / logger, transactions
7. Testing and CI/CD: unit + integration tests, GitHub Actions, Docker Hub
8. What I learned / what I would improve

## Q&A preparation

Know these answers in your own words.

**Docker**

1. *Why two containers?* The database and the application have different lifecycles. The database must keep its data; the app can be rebuilt and replaced at any time.
2. *How do the containers find each other?* Both are on the user-defined bridge network `sis-net`. Docker's built-in DNS resolves the container name `sis-db` to its IP address. The app gets `DB_HOST=sis-db`.
3. *Where is the data stored and why does it survive?* In the named volume `sis-pgdata`, mounted at `/var/lib/postgresql/data`. Removing the container does not remove the volume; only `reset.sh` does.
4. *Why not Docker Compose?* The course forbids it, and writing the scripts shows what Compose does underneath: create network, create volume, run containers, wait for dependencies.
5. *What is a multi-stage build?* The first stage has the compiler and headers and builds the program; the final stage only has the runtime libraries and the binary. The image is smaller and has fewer things that can be attacked.
6. *Why does the app container run `sleep infinity`?* It is a command-line tool, not a server. The container stays up and `./sis` uses `docker exec`, so every command runs in the same environment and network.
7. *Why a non-root user?* If the program were compromised, it would not be root inside the container.
8. *Why is the database port not published?* Nobody outside needs it. Fewer open ports means less risk.

**Bash**

9. *What does `set -euo pipefail` do?* `-e` stop on error, `-u` error on unset variables, `-o pipefail` a pipeline fails if any part fails.
10. *What does idempotent mean here?* Running `start.sh` twice gives the same result and no error. Every step checks first (`network_exists`, `container_running`...).
11. *How do you know the database is ready?* `pg_isready` against `127.0.0.1`, in a loop with a timeout. Container "running" is not enough; PostgreSQL needs a few seconds to initialise. I use TCP on purpose, because during first start the image runs a temporary server that only listens on a socket.
12. *What does `trap` do in `start.sh`?* On any failure it removes only the resources this run created, so a half-finished start does not leave garbage, and old data is never deleted.

**C++ and database**

13. *What is a transaction?* A group of SQL statements that succeeds completely or not at all (ACID). In `import_all`, all inserts are in one `pqxx::work`; if one fails, leaving the scope without `commit()` rolls back everything.
14. *How do you prevent SQL injection?* I never build SQL from strings. All values are bound parameters (`exec_params` with `$1, $2...`), and input is also validated.
15. *Why libpqxx and not libpq directly?* It is the C++ wrapper: RAII for connections and transactions, exceptions instead of error codes, type-safe parameters.
16. *How is a duplicate detected?* The database enforces `PRIMARY KEY (id)` and `UNIQUE (email)`. I catch `pqxx::unique_violation` and turn it into a clear message. This is also safe when two users insert at the same time.
17. *What do the exit codes mean?* 0 success, 1 user error, 2 database error. Scripts can react to them.
18. *How do you test the database code?* Integration tests run against a real PostgreSQL (a separate test database), because mocks would not prove the SQL and the transaction behaviour.

**GitHub and CI**

19. *Git flow?* `main` stable, `develop` integration, `feature/*` for work. Changes only via pull request with a self-review checklist.
20. *What does your CI do?* ShellCheck, build and tests with a PostgreSQL service container, Docker image build + smoke test, and on a version tag it pushes to Docker Hub.
21. *Why tag `v1.0` and `latest`?* Semantic version tag for a fixed, reproducible image; `latest` for "newest".

## Questions to be ready to *ask yourself*

- What would you change to run this for 1000 users? (connection pool, a real server API instead of CLI, backups of the volume, secrets management)
- What happens if the DB container dies while the app runs? (connection error → exit code 2, clear message; the app retries connecting)
- What is the weakest part of your project? (be honest: for example the password is passed as an environment variable, which `docker inspect` can show; in production use Docker secrets)
