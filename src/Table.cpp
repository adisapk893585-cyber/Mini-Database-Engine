#include <algorithm>
#include <sstream>
#include "Table.h"


using namespace std;

// Default Constructor
Table::Table()
{
}

// Parameterized Constructor
Table::Table(const string& name,
             const vector<string>& cols)
{
    tableName = name;
    columns = cols;
}

// Return table name
string Table::getName() const
{
    return tableName;
}

// Insert a new row
void Table::insertRow(const vector<string>& values)
{
    if(values.size() != columns.size())
    {
        cout << "Error: Column count does not match!\n";
        return;
    }

    rows.push_back(values);
}

// Print complete table
void Table::printTable() const
{
    // Print column names
    for(const auto &col : columns)
        cout << col << "\t";

    cout << "\n";

    // Print rows
    for(const auto &row : rows)
    {
        for(const auto &value : row)
            cout << value << "\t";

        cout << "\n";
    }
}

// Check whether a column exists
bool Table::hasColumn(const string& col) const
{
    for(const auto &column : columns)
    {
        if(column == col)
            return true;
    }

    return false;
}

// Return index of a column
int Table::getColumnIndex(const string& col) const
{
    for(int i = 0; i < columns.size(); i++)
    {
        if(columns[i] == col)
            return i;
    }

    return -1;
}

void Table::updateWhere(const string& whereColumn,
                        const string& whereValue,
                        const string& updateColumn,
                        const string& newValue)
{
    int whereIndex = getColumnIndex(whereColumn);
    int updateIndex = getColumnIndex(updateColumn);

    if(whereIndex == -1 || updateIndex == -1)
    {
        cout << "Column not found\n";
        return;
    }

    bool found = false;

    for(auto &row : rows)
    {
        if(row[whereIndex] == whereValue)
        {
            row[updateIndex] = newValue;
            found = true;
        }
    }

    if(found)
        cout << "Record updated successfully.\n";
    else
        cout << "No matching record found.\n";
}


void Table::deleteWhere(const string& column,
                        const string& value)
{
    int index = getColumnIndex(column);

    if(index == -1)
    {
        cout << "Column not found\n";
        return;
    }

    bool found = false;

    for(auto it = rows.begin(); it != rows.end(); )
    {
        if((*it)[index] == value)
        {
            it = rows.erase(it);
            found = true;
        }
        else
        {
            ++it;
        }
    }

    if(found)
        cout << "Record deleted successfully.\n";
    else
        cout << "No matching record found.\n";
}

void Table::selectWhere(const string& column,
                        const string& value) const
{
    int index = getColumnIndex(column);

    if(index == -1)
    {
        cout << "Column not found\n";
        return;
    }

    // Print header
    for(const auto &col : columns)
        cout << col << "\t";

    cout << "\n";

    bool found = false;

    for(const auto &row : rows)
    {
        if(row[index] == value)
        {
            found = true;

            for(const auto &cell : row)
                cout << cell << "\t";

            cout << "\n";
        }
    }

    if(!found)
        cout << "No matching record found.\n";
}

void Table::orderBy(const string& column,
                    bool ascending) const
{
    int index = getColumnIndex(column);

    if(index == -1)
    {
        cout << "Column not found\n";
        return;
    }

    vector<vector<string>> sortedRows = rows;

    auto isNumber = [](const string& s)
    {
        if(s.empty())
            return false;

        int start = (s[0] == '-') ? 1 : 0;

        if(start == s.size())
            return false;

        for(int i = start; i < s.size(); i++)
        {
            if(!isdigit(s[i]))
                return false;
        }

        return true;
    };

    sort(sortedRows.begin(), sortedRows.end(),
         [&](const vector<string>& a,
             const vector<string>& b)
         {
             string x = a[index];
             string y = b[index];

             // Numeric comparison
             if(isNumber(x) && isNumber(y))
             {
                 int num1 = stoi(x);
                 int num2 = stoi(y);

                 if(ascending)
                     return num1 < num2;

                 return num1 > num2;
             }

             // String comparison
             if(ascending)
                 return x < y;

             return x > y;
         });

    // Print Header
    for(const auto &col : columns)
        cout << col << "\t";

    cout << "\n";

    // Print Rows
    for(const auto &row : sortedRows)
    {
        for(const auto &cell : row)
            cout << cell << "\t";

        cout << "\n";
    }
}


void Table::limitRows(int limit) const
{
    if(limit <= 0)
        return;

    // Header
    for(const auto &col : columns)
        cout << col << "\t";

    cout << "\n";

    int cnt = 0;

    for(const auto &row : rows)
    {
        if(cnt == limit)
            break;

        for(const auto &cell : row)
            cout << cell << "\t";

        cout << "\n";

        cnt++;
    }
}

void Table::orderByLimit(const string& column,
                         bool ascending,
                         int limit) const
{
    int index = getColumnIndex(column);

    if(index == -1)
    {
        cout << "Column not found\n";
        return;
    }

    vector<vector<string>> sortedRows = rows;

    auto isNumber = [](const string& s)
    {
        if(s.empty())
            return false;

        int start = (s[0] == '-') ? 1 : 0;

        if(start == s.size())
            return false;

        for(int i = start; i < s.size(); i++)
        {
            if(!isdigit(s[i]))
                return false;
        }

        return true;
    };

    sort(sortedRows.begin(), sortedRows.end(),
         [&](const vector<string>& a,
             const vector<string>& b)
         {
             string x = a[index];
             string y = b[index];

             if(isNumber(x) && isNumber(y))
             {
                 int num1 = stoi(x);
                 int num2 = stoi(y);

                 if(ascending)
                    return num1 < num2;

                 return num1 > num2;
             }

             if(ascending)
                return x < y;

             return x > y;
         });

    // Print Header
    for(const auto &col : columns)
        cout << col << "\t";

    cout << "\n";

    int cnt = 0;

    for(const auto &row : sortedRows)
    {
        if(cnt == limit)
            break;

        for(const auto &cell : row)
            cout << cell << "\t";

        cout << "\n";

        cnt++;
    }
}
