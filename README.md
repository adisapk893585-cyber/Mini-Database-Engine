# Mini Database Engine

![C++](https://img.shields.io/badge/C%2B%2B-17-blue)
![STL](https://img.shields.io/badge/STL-Used-green)
![OOP](https://img.shields.io/badge/OOP-Design-orange)
![Status](https://img.shields.io/badge/Status-Completed-success)

A lightweight SQL-like in-memory database engine built entirely in **C++17** using **Object-Oriented Programming** and the **Standard Template Library (STL)**. The project supports basic database operations such as creating tables, inserting records, querying data, updating rows, deleting records, sorting results, and limiting output through a custom SQL parser.

---

## Key Highlights

- Custom SQL parser implemented from scratch.
- Supports complete CRUD operations.
- Modular parser architecture using helper functions.
- Numeric-aware ORDER BY implementation.
- SQL-like syntax with robust whitespace handling.
- Built using only C++17 and the STL.

---

## Features

- Create tables with custom columns
- Insert records into tables
- Display all records using `SELECT *`
- Filter records using `WHERE`
- Update records using `UPDATE ... WHERE`
- Delete records using `DELETE ... WHERE`
- Display all available tables using `SHOW TABLES`
- Sort records using `ORDER BY`
- Support for ascending and descending sorting
- Limit query results using `LIMIT`
- Numeric-aware sorting for integer values
- SQL-like command parser
- Modular parser design using helper functions
- Robust whitespace handling using `trim()`

---

## Supported Queries

### Create Table

```sql
CREATE TABLE students(id,name,age);
```

### Insert Records

```sql
INSERT INTO students VALUES(1,Aditya,20);
INSERT INTO students VALUES(2,Rahul,19);
```

### Select All

```sql
SELECT * FROM students;
```

### Select with WHERE

```sql
SELECT * FROM students WHERE id=2;
```

### Update

```sql
UPDATE students SET age=21 WHERE id=2;
```

### Delete

```sql
DELETE FROM students WHERE id=2;
```

### Order By

```sql
SELECT * FROM students ORDER BY age;
```

```sql
SELECT * FROM students ORDER BY age DESC;
```

### Limit

```sql
SELECT * FROM students LIMIT 3;
```

### Order By + Limit

```sql
SELECT * FROM students ORDER BY age LIMIT 2;
```

```sql
SELECT * FROM students ORDER BY age DESC LIMIT 2;
```

### Show Tables

```sql
SHOW TABLES
```

---

# Project Structure

```
MiniDB
│
├── src
│   ├── main.cpp
│   ├── Parser.cpp
│   ├── Parser.h
│   ├── Database.cpp
│   ├── Database.h
│   ├── Table.cpp
│   ├── Table.h
│   ├── Utils.cpp
│   └── Utils.h
│
├── assets/
|   ├── create_insert_select.png
|   ├── update_delete.png
|   ├── order_by_limit.png
|   ├── show_tables.png
|   └── error_handling.png
│
│
├── README.md
│
└── .gitignore
```

---

## Technologies Used

- C++17
- Standard Template Library (STL)
- Object-Oriented Programming (OOP)
- `vector`
- `unordered_map`
- `stringstream`
- `algorithm`
- `sort`
- Custom SQL Parser

---

## Build

Compile the project:

```bash
g++ -std=c++17 src/*.cpp -o MiniDB
```

Run:

```bash
./MiniDB
```

---

## Example

### Input

```sql
CREATE TABLE students(id,name,age);

INSERT INTO students VALUES(10,Aditya,20);
INSERT INTO students VALUES(2,Rahul,19);
INSERT INTO students VALUES(100,Aman,18);

SELECT * FROM students ORDER BY age DESC LIMIT 2;
```

### Output

```
id      name      age

10      Aditya    20
2       Rahul     19
```

# Screenshots

## Create Table, Insert & Select

![Create, Insert & Select](assets/create_insert_select.png)

---

## Update & Delete Operations

![Update & Delete](assets/update_delete.png)

---

## ORDER BY & LIMIT

![ORDER BY & LIMIT](assets/order_by_limit.png)

---

## Show Tables

![Show Tables](assets/show_tables.png)

---

## Error Handling

![Error Handling](assets/error_handling.png)


---

## Concepts Used

- Object-Oriented Design
- SQL Parsing
- String Processing
- Data Structures
- STL Algorithms
- Sorting
- Searching
- Command Parsing
- Modular Software Design

---

## Future Improvements

- Persistent storage using CSV files
- Hash-based indexing for faster searches
- Multiple WHERE conditions
- Aggregate functions (COUNT, MIN, MAX, AVG)
- ORDER BY multiple columns
- JOIN operations
- Transaction support

---

## Performance

- Fast in-memory query execution.
- Efficient sorting using the C++ Standard Library.
- Optimized parsing with modular helper functions.
- Lightweight design suitable for small-to-medium datasets.

---

## Author

**Aditya Kumar**

