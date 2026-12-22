#include "Database.h"

#include <sstream>
#include <stdexcept>
#include <variant>
#include <vector>

#include "Parser.h"

using namespace std;

Database::Database(const string& file)
{
    // storage is still empty while replaying, so nothing is logged twice
    storage = make_unique<Storage>(file, [this](const string& query)
    {
        ostringstream ignored;
        Statement statement = Parser(query).parse();
        visit([&](const auto& s) { run(s, ignored); }, statement);
    });
}

void Database::execute(const string& query, ostream& out)
{
    ostringstream result;
    bool changesData = false;

    try
    {
        Statement statement = Parser(query).parse();
        changesData = !holds_alternative<SelectStatement>(statement) &&
                      !holds_alternative<ShowTablesStatement>(statement);
        visit([&](const auto& s) { run(s, result); }, statement);
    }
    catch(const runtime_error& error)
    {
        out << "Error: " << error.what() << "\n";
        return;
    }

    if(storage && changesData)
    {
        storage->append(query);

        if(storage->shouldRewrite())
        {
            vector<string> queries;

            for(const auto& table : tables)
                table.second.dump(queries);

            storage->rewrite(queries);
        }
    }

    out << result.str();
}

Table& Database::getTable(const string& name)
{
    auto it = tables.find(name);

    if(it == tables.end())
        throw runtime_error("Table '" + name + "' not found");

    return it->second;
}

void Database::run(const CreateStatement& statement, ostream& out)
{
    if(tables.count(statement.table))
        throw runtime_error("Table '" + statement.table + "' already exists");

    tables.emplace(statement.table, Table(statement));
    out << "Table \"" << statement.table << "\" created successfully.\n";
}

void Database::run(const InsertStatement& statement, ostream& out)
{
    getTable(statement.table).insertRow(statement.values);
    out << "1 row(s) inserted.\n";
}

void Database::run(const SelectStatement& statement, ostream& out)
{
    getTable(statement.table).select(statement, out);
}

void Database::run(const UpdateStatement& statement, ostream& out)
{
    out << getTable(statement.table).updateWhere(statement.where, statement.column, statement.value)
        << " row(s) updated.\n";
}

void Database::run(const DeleteStatement& statement, ostream& out)
{
    out << getTable(statement.table).deleteWhere(statement.where) << " row(s) deleted.\n";
}

void Database::run(const ShowTablesStatement&, ostream& out)
{
    if(tables.empty())
        out << "No tables found.\n";

    for(const auto& table : tables)
        out << table.first << "\n";
}
