# UniManage — C++ Edition

A standalone C++17 console-based university management system using the SQLite C API. This is a separate implementation; it does not require the Python application.

## Features

- Menu-driven dashboard and six CRUD modules: students, faculty, courses, enrollments, attendance and fees.
- Case-insensitive search by displayed fields, input validation, confirmation before deletion.
- Automatic grades, attendance percentage, outstanding fee calculations and CSV reports.
- Persistent local database, prepared SQL statements, foreign-key checks, RAII statement cleanup.
- Numeric validation, duplicate prevention, referential integrity and export quoting.

## Install and run on Kali Linux / Debian

```bash
sudo apt update
sudo apt install build-essential libsqlite3-dev
make
./ums
```

Run from the extracted project directory. Alternatively compile directly:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp -o ums -lsqlite3
./ums
```

SQLite 3.38+ recommended. `university.db` is created automatically in the working directory. To select a different database and schema path, run `./ums demo.db schema.sql`.

## Menu

```text
1 Overview
2 Students
3 Faculty
4 Courses
5 Enrollments & grades
6 Attendance
7 Fees
8 Academic report
9 Fee report
0 Exit
```

Inside a management module choose List, Search, Add, Edit, Delete or Export CSV. During editing, Enter preserves the current field; `/clear` clears an optional field. Use IDs shown in the lists when creating related records. CSV export asks before overwriting existing files.

## Example workflow

Add a student (CS-001, Demo Student, Computing, semester 3), a faculty member (F-001, Demo Faculty, Computing), and a course (CS101, Programming, 3 credits, faculty ID). Enroll the student using the student/course IDs and term Fall 2026; enter marks 88. Add an attendance entry for the enrollment (2026-12-01, Present), then a fee record (25000 total, 10000 paid). The academic report shows A and the fee report shows PKR 15000 outstanding.

Example grading: A >= 85, B >= 75, C >= 65, D >= 50, otherwise F. Unentered marks are Pending. Present and Late count toward attendance; Excused is excluded from the denominator. These are demonstration policies, not university-specific regulations. Fees are stored in whole PKR.

## Files

- `main.cpp` — C++ implementation and terminal interface
- `schema.sql` — SQLite tables and report views
- `Makefile` — build, test and clean targets
- `tests/smoke.py` — integration test (Python is used only for testing)
- `.github/workflows/ci.yml` — automated build and test

## Test

```bash
sudo apt install python3
make test
```

The application itself does not require Python. The automated integration test builds a temporary database and verifies record creation, editing, searching, duplicate rejection, date and fee validation, protected deletion, grade and attendance calculation, and CSV export.

## Security and limitations

This is an educational local application, not a production student-information system. It has no authentication, role-based permissions, audit log or database encryption. Use fictional demo data, restrict database file permissions, and back up the database while the app is closed. Do not publish real student records, exported reports or credentials. `.gitignore` excludes common local data files and executables.

## Publish to GitHub

From this project directory, with Git and GitHub CLI installed:

```bash
gh auth login
git init -b main
git add .
git commit -m "Initial C++ university management system"
gh repo create university-management-cpp --public --source=. --remote=origin --push
```

Review the staged files before publishing. Choose your own software license before distributing it as open source; no license has been assigned on your behalf.
