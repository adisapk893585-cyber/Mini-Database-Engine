#include "Database.h"

using namespace std;

// Create a new table
void Database::createTable(const string& tableName,
                           const vector<string>& columns)
{
    if(hasTable(tableName))
    {
        cout << "Error: Table already exists!\n";
        return;
    }

    tables[tableName] = Table(tableName, columns);

    cout << "Table \"" << tableName << "\" created successfully.\n";
}

// Check if table exists
bool Database::hasTable(const string& tableName) const
{
    return tables.find(tableName) != tables.end();
}

// Return pointer to a table
Table* Database::getTable(const string& tableName)
{
    auto it = tables.find(tableName);

    if(it == tables.end())
        return nullptr;

    return &(it->second);
}

// Print all tables
void Database::showTables() const
{
    if(tables.empty())
    {
        cout << "No tables found.\n";
        return;
    }

    cout << "Tables:\n";

    for(const auto &table : tables)
    {
        cout << table.first << endl;
    }
}

