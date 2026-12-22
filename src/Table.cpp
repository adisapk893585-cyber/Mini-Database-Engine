#include "Table.h"

#include <algorithm>
#include <stdexcept>

#include "Utils.h"

using namespace std;

namespace
{

bool matches(const string& cell, CompareOp op, const string& value)
{
    int order = Utils::compareValues(cell, value);

    switch(op)
    {
        case CompareOp::Equal:        return order == 0;
        case CompareOp::NotEqual:     return order != 0;
        case CompareOp::Less:         return order < 0;
        case CompareOp::LessEqual:    return order <= 0;
        case CompareOp::Greater:      return order > 0;
        case CompareOp::GreaterEqual: return order >= 0;
    }

    return false;
}

}

Table::Table(const CreateStatement& statement) : definition(statement)
{
    for(size_t i = 0; i < definition.columns.size(); i++)
    {
        if(columnIndex(definition.columns[i]) != i)
            throw runtime_error("Duplicate column '" + definition.columns[i] + "'");
    }
}

size_t Table::columnIndex(const string& name) const
{
    auto it = find(definition.columns.begin(), definition.columns.end(), name);

    if(it == definition.columns.end())
        throw runtime_error("Column '" + name + "' not found");

    return static_cast<size_t>(it - definition.columns.begin());
}

void Table::insertRow(const vector<string>& values)
{
    if(values.size() != definition.columns.size())
        throw runtime_error("Expected " + to_string(definition.columns.size()) +
                            " values but got " + to_string(values.size()));

    if(definition.primaryKey)
    {
        const string& key = values[*definition.primaryKey];

        if(!index.insert(key, rows.size()))
            throw runtime_error("Duplicate primary key '" + key + "'");
    }

    rows.push_back(values);
}

// Any =, <, <=, > or >= on the primary key narrows the range to read.
Table::Plan Table::makePlan(const vector<Condition>& where) const
{
    Plan plan;

    if(!definition.primaryKey)
        return plan;

    for(const Condition& condition : where)
    {
        if(condition.column != definition.columns[*definition.primaryKey] ||
           condition.op == CompareOp::NotEqual)
            continue;

        plan.useIndex = true;
        const string& value = condition.value;
        bool equal = condition.op == CompareOp::Equal;

        if(equal || condition.op == CompareOp::Greater || condition.op == CompareOp::GreaterEqual)
        {
            if(!plan.low || Utils::compareValues(value, *plan.low) > 0)
                plan.low = value;
        }

        if(equal || condition.op == CompareOp::Less || condition.op == CompareOp::LessEqual)
        {
            if(!plan.high || Utils::compareValues(value, *plan.high) < 0)
                plan.high = value;
        }
    }

    return plan;
}

string Table::describe(const Plan& plan) const
{
    if(!plan.useIndex)
        return "Full scan of " + to_string(rows.size() - deletedRows) + " row(s)";

    string text = "Index scan on " + definition.columns[*definition.primaryKey];

    if(plan.low)
        text += " from " + *plan.low;

    if(plan.high)
        text += " to " + *plan.high;

    return text;
}

vector<size_t> Table::findRows(const vector<Condition>& where, const Plan& plan) const
{
    vector<size_t> columns;

    for(const Condition& condition : where)
        columns.push_back(columnIndex(condition.column));

    vector<size_t> result;

    // The index only narrows the range. Every condition is still checked,
    // so a plan can make a query faster but cannot change its answer.
    auto consider = [&](size_t position)
    {
        const Row& row = rows[position];

        for(size_t i = 0; i < where.size(); i++)
        {
            if(!matches(row[columns[i]], where[i].op, where[i].value))
                return;
        }

        result.push_back(position);
    };

    if(plan.useIndex)
    {
        index.scan(plan.low ? &*plan.low : nullptr, [&](const string& key, size_t position)
        {
            if(plan.high && Utils::compareValues(key, *plan.high) > 0)
                return false;

            consider(position);
            return true;
        });
    }
    else
    {
        for(size_t position = 0; position < rows.size(); position++)
        {
            if(!rows[position].empty())
                consider(position);
        }
    }

    return result;
}

// Always in the same order: filter, sort, limit, print chosen columns.
void Table::select(const SelectStatement& query, ostream& out) const
{
    vector<size_t> shown;

    for(const string& name : query.columns.empty() ? definition.columns : query.columns)
        shown.push_back(columnIndex(name));

    size_t sortColumn = query.orderBy ? columnIndex(query.orderBy->column) : 0;
    Plan plan = makePlan(query.where);

    if(query.explain)
    {
        for(const Condition& condition : query.where)
            columnIndex(condition.column);      // report unknown columns

        out << describe(plan) << "\n";
        return;
    }

    vector<size_t> result = findRows(query.where, plan);

    // Back to insertion order, so results never depend on the plan
    if(plan.useIndex)
        sort(result.begin(), result.end());

    if(query.orderBy)
    {
        bool ascending = query.orderBy->ascending;

        // Stable: rows with equal keys keep their insertion order
        stable_sort(result.begin(), result.end(),
                    [&](size_t a, size_t b)
                    {
                        int order = Utils::compareValues(rows[a][sortColumn], rows[b][sortColumn]);
                        return ascending ? order < 0 : order > 0;
                    });
    }

    if(query.limit && *query.limit < result.size())
        result.resize(*query.limit);

    for(size_t column : shown)
        out << definition.columns[column] << "\t";

    out << "\n";

    for(size_t position : result)
    {
        for(size_t column : shown)
            out << rows[position][column] << "\t";

        out << "\n";
    }
}

size_t Table::updateWhere(const vector<Condition>& where, const string& column, const string& value)
{
    size_t updated = columnIndex(column);
    vector<size_t> found = findRows(where, makePlan(where));

    if(definition.primaryKey == updated && !found.empty())
    {
        // Check everything before changing anything
        optional<size_t> owner = index.find(value);

        if(found.size() > 1 || (owner && *owner != found[0]))
            throw runtime_error("Duplicate primary key '" + value + "'");

        index.erase(rows[found[0]][updated]);
        index.insert(value, found[0]);
    }

    for(size_t position : found)
        rows[position][updated] = value;

    return found.size();
}

size_t Table::deleteWhere(const vector<Condition>& where)
{
    vector<size_t> found = findRows(where, makePlan(where));

    for(size_t position : found)
    {
        if(definition.primaryKey)
            index.erase(rows[position][*definition.primaryKey]);

        rows[position] = Row();     // also frees the memory
    }

    deletedRows += found.size();

    // Compacting only when over half is gaps keeps the average cost per
    // deleted row constant.
    if(deletedRows > 1000 && deletedRows > rows.size() / 2)
        compact();

    return found.size();
}

void Table::compact()
{
    rows.erase(remove_if(rows.begin(), rows.end(), [](const Row& row) { return row.empty(); }), rows.end());
    deletedRows = 0;

    if(definition.primaryKey)
    {
        index = BPlusTree<>();

        for(size_t position = 0; position < rows.size(); position++)
            index.insert(rows[position][*definition.primaryKey], position);
    }
}

void Table::dump(vector<string>& queries) const
{
    string create = "CREATE TABLE " + definition.table + "(";

    for(size_t i = 0; i < definition.columns.size(); i++)
    {
        create += (i ? "," : "") + definition.columns[i];

        if(definition.primaryKey == i)
            create += " PRIMARY KEY";
    }

    queries.push_back(create + ")");

    for(const Row& row : rows)
    {
        if(row.empty())
            continue;

        string insert = "INSERT INTO " + definition.table + " VALUES(";

        for(size_t i = 0; i < row.size(); i++)
        {
            insert += i ? ",'" : "'";

            for(char ch : row[i])
                insert += ch == '\'' ? string("''") : string(1, ch);

            insert += "'";
        }

        queries.push_back(insert + ")");
    }
}
