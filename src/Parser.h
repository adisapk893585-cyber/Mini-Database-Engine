#ifndef PARSER_H
#define PARSER_H

#include <iostream>
#include <string>
#include <sstream>
#include "Database.h"

using namespace std;

class Parser
{
private:

    Database database;
    void handleSelectNormal(const string& tableName);

    void handleSelectWhere(const string& tableName,const string& wherePart);

    void handleSelectOrderBy(const string& tableName,const string& orderPart,bool ascending);

    void handleSelectOrderByLimit(const string& tableName,const string& orderPart,bool ascending,int limit);

    void handleSelectLimit(const string& tableName,int limit);

public:

    void run();

private:

    void execute(const string& query);

    void parseCreate(const string& query);

    void parseInsert(const string& query);

    void parseSelect(const string& query);

    void parseUpdate(const string& query);

    void parseDelete(const string& query);
};

#endif