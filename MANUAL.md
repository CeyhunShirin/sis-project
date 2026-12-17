# User Manual

How to use the Student Information System after it is installed
(see [INSTALL.md](INSTALL.md)).

## 1. Start and stop

```bash
./scripts/start.sh    # start everything (safe to repeat)
./scripts/status.sh   # is it running?
./scripts/stop.sh     # stop, keep the data
./scripts/reset.sh    # delete everything including the data
```

## 2. The `./sis` command

`./sis <command> [options]` runs the program inside the application container.
Options can be written `--id 1001` or `--id=1001`.

### add

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
```

All five options are required. The e-mail is stored in lower case.

### list

```bash
./sis list                          # table of all students, sorted by id
./sis list --dept CSE               # only one department (case-insensitive)
./sis list --format csv             # CSV, can be saved and imported again
./sis list --format csv > backup.csv
```

### get

```bash
./sis get --id 1001
```

### update

Change one or more fields. Fields you do not give stay as they are.

```bash
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis update --id 1001 --dept EEE --name Ali
```

### delete

```bash
./sis delete --id 1001
```

### count

```bash
./sis count        # prints the number of students
```

### import (all or nothing)

Reads CSV from standard input. The first line may be the header
`id,name,surname,department,email`.

```bash
cat > students.csv <<'EOF'
id,name,surname,department,email
2001,Ayse,Kaya,EEE,ayse@school.edu
2002,Can,Demir,CSE,can@school.edu
EOF
./sis import < students.csv
```

All rows are inserted in **one transaction**. If any row is wrong (invalid
value, duplicate id or e-mail) **nothing** is stored: the transaction is rolled
back and the error tells you which line to fix.

### backup and restore
```bash
./sis list --format csv > backup.csv   # save every student
./scripts/reset.sh --yes                # (example) wipe everything
./scripts/start.sh
./sis import < backup.csv               # put them back, all or nothing
```

### logs and help

```bash
./sis logs          # last 100 log lines (./sis logs 20 for 20 lines)
./sis help
```

## 3. Input rules

| Field | Rule |
|---|---|
| `id` | whole number, 1 to 999999999, unique |
| `name`, `surname` | 1-50 characters; letters (including Turkish letters), space, `-`, `.`, `'` |
| `dept` | 2-20 characters; letters, digits, space, `-`, `&`, `.` |
| `email` | valid address such as `name@school.edu`, max 100 characters, unique |

Leading and trailing spaces are removed. Invalid input is refused **before**
anything is written to the database.

## 4. Messages and exit codes

| Exit code | Meaning | Example message |
|---|---|---|
| `0` | success | `Student 1001 added: Ali Yilmaz` |
| `1` | your input or request was wrong | `Invalid input: email 'x' is not a valid address`, `Error: student 42 not found`, `Error: a student with this id already exists (id 1001)` |
| `2` | database or connection problem | `Database error: cannot connect to the database...` |

Use the exit code in scripts: `./sis get --id 5 && echo found`.

## 5. Logs

Every action is logged with a UTC timestamp and level:

```text
2025-12-15T10:20:12Z [INFO] student added: id 1001
2025-12-15T10:20:12Z [WARN] add rejected for id 1001: duplicate
2025-12-15T10:20:13Z [ERROR] could not connect to the database
```

The file is `/var/log/sis/sis.log` in the app container, stored in the volume
`sis-logs`, so it survives `stop.sh`. Passwords are never written to the log.

## 6. Scripts reference

| Command | What it does |
|---|---|
| `./scripts/start.sh` | creates what is missing, starts and waits for PostgreSQL, builds the image, starts the app, creates the table |
| `./scripts/stop.sh` | removes containers and network, keeps volumes |
| `./scripts/reset.sh [--yes] [--image]` | removes containers, network, volumes (and image) |
| `./scripts/status.sh` | state of everything; exit code 1 if not healthy |
| `./scripts/test.sh` | unit + integration tests in Docker |
| `./scripts/push.sh` | build and push the image to Docker Hub |

## 7. Frequently asked questions

**Where is my data?** In the Docker volume `sis-pgdata`. `stop.sh` keeps it,
`reset.sh` deletes it. Look at it with `docker volume ls`.

**Can I connect with another tool?** The database port is intentionally not
published. For a quick look use
`docker exec -it sis-db psql -U sis -d sisdb`.

**I changed code, how do I rebuild?** Run `./scripts/start.sh` again. It
rebuilds the image and replaces the app container when the image changed.

**I get "not found" for a student I just added.** Check the id (`./sis list`);
ids are whole numbers and must match exactly.
