#ifndef DATABASE_H
#define DATABASE_H

#include <iostream>
#include <unordered_map>

#include "Table.h"

using namespace std;

class Database
{
private:

    unordered_map<string, Table> tables;

public:

    void createTable(const string& tableName,const vector<string>& columns);

    bool hasTable(const string& tableName) const;

    Table* getTable(const string& tableName);

    void showTables() const;

};

#endif