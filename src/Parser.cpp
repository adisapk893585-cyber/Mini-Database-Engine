#include "Parser.h"
#include "Utils.h"
#include <sstream>
#include <vector>

void Parser::run()
{
    string query;

    while (true)
    {
        cout << "MiniDB > ";

        getline(cin, query);

        if(query == "EXIT")
            break;

        execute(query);
    }
}


void Parser::execute(const string& query)
{
    if(query.find("CREATE TABLE") == 0)
    {
        parseCreate(query);
    }
    else if(query.find("INSERT INTO") == 0)
    {
        parseInsert(query);
    }
    else if(query.find("SELECT") == 0)
    {
        parseSelect(query);
    }
    else if(query.find("UPDATE") == 0)
    {
        parseUpdate(query);
    }
    else if(query.find("DELETE") == 0)
    {
        parseDelete(query);
    }
    else if(query == "SHOW TABLES")
    {
        database.showTables();
    }
    else
    {
        cout << "Invalid Query\n";
    }
}


void Parser::parseCreate(const string& query)
{
    // Find '(' and ')'
    size_t left = query.find('(');
    size_t right = query.find(')');

    if(left == string::npos || right == string::npos)
    {
        cout << "Invalid CREATE syntax\n";
        return;
    }

    // Extract table name
    const string keyword = "CREATE TABLE ";
    string temp = query.substr(keyword.size(),left - keyword.size());

    temp = Utils::trim(temp);

    // Extract columns
    string cols = query.substr(left + 1, right - left - 1);

    vector<string> columns;

    stringstream ss(cols);

    string column;

    while(getline(ss, column, ','))
    {
        column = Utils::trim(column);
        columns.push_back(column);
    }

    database.createTable(temp, columns);
}


void Parser::parseInsert(const string& query)
{
    size_t valuesPos = query.find("VALUES");

    if(valuesPos == string::npos)
    {
        cout << "Invalid INSERT syntax\n";
        return;
    }

    // Extract table name
    string tableName = query.substr(12, valuesPos - 12);

    tableName = Utils::trim(tableName);

    // Find '(' and ')'
    size_t left = query.find('(', valuesPos);
    size_t right = query.find(')', valuesPos);

    if(left == string::npos || right == string::npos)
    {
        cout << "Invalid INSERT syntax\n";
        return;
    }

    // Extract values
    string temp = query.substr(left + 1, right - left - 1);

    vector<string> values;

    stringstream ss(temp);

    string value;

    while(getline(ss, value, ','))
    {
        value = Utils::trim(value);
        values.push_back(value);
    }

    Table* table = database.getTable(tableName);

    if(table == nullptr)
    {
        cout << "Table not found\n";
        return;
    }

    table->insertRow(values);
}


void Parser::parseSelect(const string& query)
{
    size_t fromPos = query.find("FROM");

    if(fromPos == string::npos)
    {
        cout << "Invalid SELECT syntax\n";
        return;
    }

    size_t wherePos = query.find("WHERE");
    size_t orderPos = query.find("ORDER BY");
    size_t limitPos = query.find("LIMIT");

    // ----------------------------
    // SELECT * FROM table;
    // ----------------------------
    if(wherePos == string::npos &&
       orderPos == string::npos &&
       limitPos == string::npos)
    {
        string tableName = query.substr(fromPos + 4);

        if(!tableName.empty() && tableName.back() == ';')
            tableName.pop_back();

        tableName = Utils::trim(tableName);

        handleSelectNormal(tableName);
        return;
    }

    // ----------------------------
    // SELECT * FROM table WHERE ...
    // ----------------------------
    if(wherePos != string::npos)
    {
        string tableName =
            Utils::trim(query.substr(fromPos + 4,
                                     wherePos - fromPos - 4));

        string wherePart =
            query.substr(wherePos + 5);

        if(!wherePart.empty() && wherePart.back() == ';')
            wherePart.pop_back();

        wherePart = Utils::trim(wherePart);

        handleSelectWhere(tableName, wherePart);
        return;
    }

    // ----------------------------
    // SELECT * FROM table LIMIT n;
    // ----------------------------
    if(orderPos == string::npos &&
       limitPos != string::npos)
    {
        string tableName =
            Utils::trim(query.substr(fromPos + 4,
                                     limitPos - fromPos - 4));

        string temp =
            query.substr(limitPos + 5);

        if(!temp.empty() && temp.back() == ';')
            temp.pop_back();

        int limit = stoi(Utils::trim(temp));

        handleSelectLimit(tableName, limit);
        return;
    }

    // ----------------------------
    // SELECT * FROM table ORDER BY ...
    // ----------------------------
    if(orderPos != string::npos)
    {
        string tableName =
            Utils::trim(query.substr(fromPos + 4,
                                     orderPos - fromPos - 4));

        string orderPart;

        if(limitPos == string::npos)
            orderPart = query.substr(orderPos + 8);
        else
            orderPart = query.substr(orderPos + 8,
                                     limitPos - orderPos - 8);

        if(!orderPart.empty() && orderPart.back() == ';')
            orderPart.pop_back();

        orderPart = Utils::trim(orderPart);

        bool ascending = true;

        size_t descPos = orderPart.find("DESC");

        if(descPos != string::npos)
        {
            ascending = false;
            orderPart = Utils::trim(orderPart.substr(0, descPos));
        }

        if(limitPos == string::npos)
        {
            handleSelectOrderBy(
                tableName,
                orderPart,
                ascending
            );
        }
        else
        {
            string temp =
                query.substr(limitPos + 5);

            if(!temp.empty() && temp.back() == ';')
                temp.pop_back();

            int limit = stoi(Utils::trim(temp));

            handleSelectOrderByLimit(
                tableName,
                orderPart,
                ascending,
                limit
            );
        }

        return;
    }
}



void Parser::parseUpdate(const string& query)
{
    size_t setPos = query.find("SET");
    size_t wherePos = query.find("WHERE");
    
    if(setPos == string::npos || wherePos == string::npos)
    {
        cout << "Invalid UPDATE syntax\n";
        return;
    }

    // Extract table name
    string tableName = query.substr(7, setPos - 7);
    
    tableName = Utils::trim(tableName);
    // Extract SET part
    string setPart = query.substr(setPos + 3, wherePos - setPos - 3);
    
    setPart = Utils::trim(setPart);

        // Extract WHERE part
        string wherePart = query.substr(wherePos + 5);

        if(!wherePart.empty() && wherePart.back() == ';')
        wherePart.pop_back();
        
    wherePart = Utils::trim(wherePart);
        
    // Parse SET
    size_t eq1 = setPart.find('=');

    if(eq1 == string::npos)
    {
        cout << "Invalid SET clause\n";
        return;
    }

    string updateColumn = setPart.substr(0, eq1);
    string newValue = setPart.substr(eq1 + 1);

    updateColumn = Utils::trim(updateColumn);
    newValue = Utils::trim(newValue);
    // Parse WHERE
    size_t eq2 = wherePart.find('=');
    
    if(eq2 == string::npos)
    {
        cout << "Invalid WHERE clause\n";
        return;
    }

    string whereColumn = wherePart.substr(0, eq2);
    string whereValue = wherePart.substr(eq2 + 1);

    whereColumn = Utils::trim(whereColumn);
    whereValue = Utils::trim(whereValue);
    
    Table* table = database.getTable(tableName);
    
    if(table == nullptr)
    {
        cout << "Table not found\n";
        return;
    }
    
    table->updateWhere(
        whereColumn,
        whereValue,
        updateColumn,
        newValue
    );
}
void Parser::parseDelete(const string& query)
{
    size_t fromPos = query.find("FROM");
    size_t wherePos = query.find("WHERE");

    if(fromPos == string::npos || wherePos == string::npos)
    {
        cout << "Invalid DELETE syntax\n";
        return;
    }

    string tableName =
        query.substr(fromPos + 4,
                     wherePos - fromPos - 4);

    tableName = Utils::trim(tableName);

    string wherePart =
        query.substr(wherePos + 5);

    if(!wherePart.empty() && wherePart.back() == ';')
        wherePart.pop_back();

    wherePart = Utils::trim(wherePart);

    size_t eq = wherePart.find('=');

    if(eq == string::npos)
    {
        cout << "Invalid WHERE clause\n";
        return;
    }

    string column =
        wherePart.substr(0, eq);

    string value =
        wherePart.substr(eq + 1);

    column = Utils::trim(column);
    value = Utils::trim(value);

    Table* table = database.getTable(tableName);

    if(table == nullptr)
    {
        cout << "Table not found\n";
        return;
    }

    table->deleteWhere(column, value);
}

void Parser::handleSelectNormal(const string& tableName)
{
    Table* table = database.getTable(tableName);

    if(table == nullptr)
    {
        cout << "Table not found\n";
        return;
    }

    table->printTable();
}

void Parser::handleSelectWhere(const string& tableName,
                               const string& wherePart)
{
    size_t eq = wherePart.find('=');

    if(eq == string::npos)
    {
        cout << "Invalid WHERE clause\n";
        return;
    }

    string column = Utils::trim(wherePart.substr(0, eq));
    string value = Utils::trim(wherePart.substr(eq + 1));

    Table* table = database.getTable(tableName);

    if(table == nullptr)
    {
        cout << "Table not found\n";
        return;
    }

    table->selectWhere(column, value);
}

void Parser::handleSelectLimit(const string& tableName,
                               int limit)
{
    Table* table = database.getTable(tableName);

    if(table == nullptr)
    {
        cout << "Table not found\n";
        return;
    }

    table->limitRows(limit);
}
void Parser::handleSelectOrderBy(const string& tableName,
                                 const string& orderPart,
                                 bool ascending)
{
    Table* table = database.getTable(tableName);

    if(table == nullptr)
    {
        cout << "Table not found\n";
        return;
    }

    table->orderBy(orderPart, ascending);
}

void Parser::handleSelectOrderByLimit(const string& tableName,
                                      const string& orderPart,
                                      bool ascending,
                                      int limit)
{
    Table* table = database.getTable(tableName);

    if(table == nullptr)
    {
        cout << "Table not found\n";
        return;
    }

    table->orderByLimit(orderPart, ascending, limit);
}