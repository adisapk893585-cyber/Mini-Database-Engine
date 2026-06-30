#ifndef TABLE_H
#define TABLE_H

#include <iostream>
#include <vector>
#include <string>

using namespace std;

class Table
{
private:

    string tableName;
    vector<string> columns;
    vector<vector<string>> rows;

public:

    Table();

    Table(const string& name,const vector<string>& cols);

    string getName() const;

    void insertRow(const vector<string>& values);

    void printTable() const;

    bool hasColumn(const string& col) const;

    int getColumnIndex(const string& col) const;

    void selectWhere(const string& column,const string& value) const;

    void updateWhere(const string& whereColumn,
                     const string& whereValue,
                     const string& updateColumn,
                     const string& newValue);

    void deleteWhere(const string& column,const string& value);

    void orderBy(const string& column, bool ascending = true) const;

    void limitRows(int limit) const;

    void orderByLimit(const string& column,bool ascending,int limit) const;

};



#endif