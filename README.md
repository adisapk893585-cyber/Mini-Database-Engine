# Mini Database Engine

![tests](https://github.com/adisapk893585-cyber/Mini-Database-Engine/actions/workflows/test.yml/badge.svg)

A small SQL database in C++17, using only the standard library.

- **B+ tree index** on the primary key, about 5,000x faster than a full scan at 1 million rows
- **Crash safety:** a change is on disk before it is confirmed
- **Real parser:** hand-written lexer and recursive descent, with clear error messages
- **`EXPLAIN`** shows whether a query uses the index

## Build and run

```bash
g++ -std=c++17 -O2 src/*.cpp -o MiniDB
./MiniDB school.db      # saved in school.db
./MiniDB                # in memory only
```

With `make` and Python 3 on Linux, macOS or WSL: `make test`, `make bench`.

## Example

```sql
CREATE TABLE students(id PRIMARY KEY, name, age);
INSERT INTO students VALUES(10, 'Kumar, Aditya', 20);
INSERT INTO students VALUES(2, Rahul, 19);
INSERT INTO students VALUES(100, Aman, 18);
SELECT name, age FROM students WHERE id >= 5 AND age > 18 ORDER BY age DESC LIMIT 5;
EXPLAIN SELECT * FROM students WHERE id >= 5 AND age > 18;
```

The last query prints `Index scan on id from 5`.

## Supported queries

| Query | Syntax |
|---|---|
| Create | `CREATE TABLE name(column [PRIMARY KEY], ...)` |
| Insert | `INSERT INTO name VALUES(value, ...)` |
| Select | `SELECT * or columns FROM name [WHERE conditions] [ORDER BY column [ASC or DESC]] [LIMIT n]` |
| Update | `UPDATE name SET column = value WHERE conditions` |
| Delete | `DELETE FROM name WHERE conditions` |
| Show the plan | `EXPLAIN SELECT ...` |
| List tables | `SHOW TABLES` |

- Conditions are comparisons (`=`, `!=`, `<`, `<=`, `>`, `>=`) joined by `AND`
- Keywords work in any case; table and column names are case-sensitive
- Text with spaces or punctuation needs single quotes; write `''` for a quote inside text

## Design

```
query -> Lexer -> tokens -> Parser -> Statement -> Database -> Table <-> B+ tree
                                                      |
                                                   Storage (log file)
```

**Index.** Every entry is in a leaf, and leaves are linked, so ranges are read in order. The index only narrows which rows are read. Every condition is still checked, so using it cannot change an answer.

**Storage.** The file is a log of the queries that changed data, each with a checksum. Opening the database replays it. A record cut short by a crash is dropped, and it was never confirmed. When the log doubles in size it is rewritten as the current contents, in a new file that then replaces the old one.

## Benchmark

Average time to find one row by key, including parsing. Measured on a 2.3 GHz Xeon cloud VM.

| Rows | Full scan | Index | Speedup |
|---:|---:|---:|---:|
| 1,000 | 11 µs | 1.2 µs | 10x |
| 10,000 | 113 µs | 1.2 µs | 90x |
| 100,000 | 1,277 µs | 1.7 µs | 770x |
| 1,000,000 | 15,571 µs | 3.0 µs | 5,143x |

## Tests

- B+ tree against `std::map`: 220,000 random operations, with the tree's rules checked throughout
- 30,000 random queries on a table with an index and one without: answers must match
- The log cut at every possible byte: it must always open in a valid earlier state
- The program killed 20 times while inserting: no confirmed row may be lost
- Everything except the kill test runs under AddressSanitizer and UBSan

## Limits

- One program at a time: opening a file that is already open is refused
- All data must fit in memory
- No `JOIN`, `OR`, aggregates, column types or multi-query transactions
- Every saved change waits for the disk, so large imports are slow

## Author

**Aditya Kumar**, IIT Kharagpur
