# Minimal SQL Processor

This version is intentionally small and focused on the assignment's core flow:

- Read one SQL statement from a file
- Parse `INSERT` and `SELECT`
- Execute against a file-backed table
- Store each table as `db/<table>.csv`

## Supported SQL

```sql
INSERT INTO users (id, name, age) VALUES (1, 'Kim', 20);
SELECT * FROM users;
SELECT name, age FROM users;
```

## Assumptions

- One SQL statement per file
- Table files already exist
- The first row of each CSV file is the schema header
- `INSERT` columns must exist in the CSV header

## File Structure

- `sql_processor.c`: CLI entrypoint
- `include/statement.h`: shared statement types and size limits
- `include/parser.h`, `src/parser.c`: SQL parsing
- `include/storage.h`, `src/storage.c`: CSV table helpers
- `include/executor.h`, `src/executor.c`: statement execution
- `include/file_io.h`, `src/file_io.c`: SQL file loading
- `include/common.h`, `src/common.c`: shared helpers

## Build

```powershell
.\build.ps1
```

리포지토리 루트에서 실행하려면:

```powershell
.\engine\build.ps1
```

## Run

```powershell
.\sql_processor.exe .\sql\insert_user.sql
.\sql_processor.exe .\sql\select_all.sql
.\sql_processor.exe .\sql\select_name_age.sql
```

리포지토리 루트 기준 예시:

```powershell
.\engine\sql_processor.exe .\engine\sql\insert_user.sql
```

## Quick Check

```powershell
.\tests\run_minimal_checks.ps1
```
