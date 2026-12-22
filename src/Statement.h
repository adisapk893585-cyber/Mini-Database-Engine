#ifndef STATEMENT_H
#define STATEMENT_H

#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

// What the parser produces and the database executes.

enum class CompareOp { Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual };

struct Condition
{
    std::string column;
    CompareOp op;
    std::string value;
};

struct OrderBy
{
    std::string column;
    bool ascending = true;
};

struct CreateStatement
{
    std::string table;
    std::vector<std::string> columns;
    std::optional<std::size_t> primaryKey;  // position in columns
};

struct InsertStatement
{
    std::string table;
    std::vector<std::string> values;
};

struct SelectStatement
{
    std::string table;
    std::vector<std::string> columns;      // empty means *
    std::vector<Condition> where;          // all must hold; empty means every row
    std::optional<OrderBy> orderBy;
    std::optional<std::size_t> limit;
    bool explain = false;                   // describe the plan, do not run it
};

struct UpdateStatement
{
    std::string table;
    std::string column;
    std::string value;
    std::vector<Condition> where;
};

struct DeleteStatement
{
    std::string table;
    std::vector<Condition> where;
};

struct ShowTablesStatement
{
};

using Statement = std::variant<CreateStatement, InsertStatement, SelectStatement,
                               UpdateStatement, DeleteStatement, ShowTablesStatement>;

#endif
