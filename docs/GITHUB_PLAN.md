# GitHub work plan

The course measures process (20 points) and asks for at least:
**20 commits, 8 issues, 6 pull requests, 5 code reviews, 10 wiki edits,
15 project-board updates.** Last-minute commits get fewer points.

All numbers must come from real work done on GitHub under **your** account
(created with the school e-mail). Do not backdate commits and do not create
empty "filler" commits; the instructor sees the Insights graphs and the
timestamps. Do the steps below in order, one small piece at a time.

## 1. Set up (once)

1. Create the repository `sis-project` (public), add README, `.gitignore`, MIT licence.
2. Create the branch `develop` from `main`. In *Settings → Branches* protect `main`
   (require a pull request) so direct pushes are impossible.
3. Create a **Project** board (*Projects → New project → Board*) with the columns
   `Backlog`, `In progress`, `In review`, `Done`.
4. Create three milestones: `Week 1 - Setup`, `Week 2 - Docker`, `Week 3 - App and delivery`.
5. Enable the **Wiki** (*Settings → Features*).
6. Add repository secrets `DOCKERHUB_USERNAME` and `DOCKERHUB_TOKEN`
   (*Settings → Secrets and variables → Actions*).

## 2. Issues (create at least 8; here are 12)

| # | Title | Milestone |
|---|---|---|
| 1 | Set up repository, branches, licence and .gitignore | Week 1 |
| 2 | Set up development environment (Docker, g++, libpqxx) | Week 1 |
| 3 | Write project plan and board | Week 1 |
| 4 | Bash: network, volume and PostgreSQL container in start.sh | Week 2 |
| 5 | Bash: wait for the database with pg_isready | Week 2 |
| 6 | Dockerfile for the C++ application (multi-stage) | Week 2 |
| 7 | Bash: stop.sh, reset.sh, status.sh | Week 2 |
| 8 | C++: validation of input | Week 3 |
| 9 | C++: repository with CRUD and transactions | Week 3 |
| 10 | C++: command-line interface and logging | Week 3 |
| 11 | Unit and integration tests | Week 3 |
| 12 | GitHub Actions CI and Docker Hub push | Week 3 |
| 13 | Documentation: README, INSTALL, MANUAL | Week 3 |

Use the issue template, put each issue on the board and move the card as you
work (that is your "board updates").

## 3. Pull requests (at least 6)

Rule: a branch per feature, then a PR into `develop`, with the **self-review
checklist** filled in. Leave at least one review comment on your own PR
(*Files changed → Review changes*), and ask a classmate to review one if you can.
Merge `develop` into `main` with a PR at the end of each week.

| PR | Branch | Contents (files in this repository) |
|---|---|---|
| 1 | `feature/bash-orchestration` | `scripts/common.sh`, `start.sh`, `stop.sh`, `.env.example` |
| 2 | `feature/status-reset` | `scripts/status.sh`, `reset.sh` |
| 3 | `feature/dockerfile` | `Dockerfile`, `.dockerignore`, `sis` wrapper |
| 4 | `feature/validation` | `include/validator.hpp`, `src/validator.cpp`, `tests/test_validator.cpp` |
| 5 | `feature/repository` | `student.hpp`, `repository.*`, `config.*`, `logger.*`, `tests/test_repository.cpp` |
| 6 | `feature/cli` | `cli.*`, `main.cpp`, `CMakeLists.txt`, `tests/test_cli_args.cpp` |
| 7 | `feature/ci` | `.github/workflows/ci.yml`, templates, `scripts/test.sh`, `push.sh` |
| 8 | `feature/docs` | `README.md`, `INSTALL.md`, `MANUAL.md`, `docs/` |

## 4. Commits (at least 20)

Commit small and often, with real messages (what and why):

```text
feat: add start.sh with network and volume creation
feat: wait for PostgreSQL with pg_isready and timeout
fix: use 127.0.0.1 for pg_isready so the temporary init server does not count
feat: add multi-stage Dockerfile for the C++ app
feat: add student validation (id, name, department, email)
test: add validator unit tests
feat: add StudentRepository with parameterised queries
feat: all-or-nothing CSV import in one transaction
test: add integration tests for rollback
docs: write MANUAL.md command reference
```

Reference issues in the message (`Closes #9`) so PRs and issues are linked.

## 5. Wiki (at least 10 edits; weekly progress notes)

Create pages and edit them as the work moves forward:

1. `Home` (links, status)
2. `Week 1 progress`, `Week 2 progress`, `Week 3 progress` (what was done, problems, next)
3. `Architecture` (the picture from the README)
4. `Design decisions` (why `127.0.0.1` for pg_isready, why a named volume, why no published port)
5. `Troubleshooting`
6. `Testing`
7. `Demo script` (copy of `docs/DEMO.md`)

Each save is one edit. Add a short note after every working session.

## 6. Release and delivery

1. Make sure CI is green on `main`.
2. `git tag v1.0 && git push origin v1.0` (or create the release in the GitHub UI). The workflow pushes the image to Docker Hub.
3. Check `https://hub.docker.com/r/<user>/sis-project-app`: public, tag `v1.0` exists. Put the link in README.
4. Zip the project folder **without** `build/` and `.env`:
   `zip -r 20240001-ALI-YILMAZ.zip sis-project -x 'sis-project/build/*' 'sis-project/.env' 'sis-project/.git/*'`
   The name must be `STUDENTNUMBER - NAME - SURNAME.zip` in capital letters,
   exactly as in the assignment document.
5. Upload the zip and the repository URL to Blackboard before the deadline.
