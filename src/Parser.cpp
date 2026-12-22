#include "Parser.h"

#include <stdexcept>

#include "Utils.h"

using namespace std;

Parser::Parser(const string& query) : tokens(tokenize(query))
{
}

Statement Parser::parse()
{
    Statement statement;

    if(acceptKeyword("CREATE"))
        statement = parseCreate();
    else if(acceptKeyword("INSERT"))
        statement = parseInsert();
    else if(acceptKeyword("SELECT"))
        statement = parseSelect();
    else if(acceptKeyword("EXPLAIN"))
    {
        expectKeyword("SELECT");
        SelectStatement select = parseSelect();
        select.explain = true;
        statement = select;
    }
    else if(acceptKeyword("UPDATE"))
        statement = parseUpdate();
    else if(acceptKeyword("DELETE"))
        statement = parseDelete();
    else if(acceptKeyword("SHOW"))
    {
        expectKeyword("TABLES");
        statement = ShowTablesStatement{};
    }
    else
        fail("a command");

    acceptSymbol(";");

    // Anything left over is a mistake. Ignoring it would give wrong results.
    if(current().type != TokenType::End)
        fail("end of query");

    return statement;
}

// CREATE TABLE name ( column [PRIMARY KEY], ... )
CreateStatement Parser::parseCreate()
{
    CreateStatement statement;

    expectKeyword("TABLE");
    statement.table = expectName();
    expectSymbol("(");

    do
    {
        statement.columns.push_back(expectName());

        if(acceptKeyword("PRIMARY"))
        {
            expectKeyword("KEY");

            if(statement.primaryKey)
                throw runtime_error("A table can have only one primary key");

            statement.primaryKey = statement.columns.size() - 1;
        }
    }
    while(acceptSymbol(","));

    expectSymbol(")");
    return statement;
}

// INSERT INTO name VALUES ( value, ... )
InsertStatement Parser::parseInsert()
{
    InsertStatement statement;

    expectKeyword("INTO");
    statement.table = expectName();
    expectKeyword("VALUES");
    expectSymbol("(");

    do
        statement.values.push_back(expectValue());
    while(acceptSymbol(","));

    expectSymbol(")");
    return statement;
}

// SELECT * | column, ... FROM name
//     [WHERE conditions] [ORDER BY column [ASC | DESC]] [LIMIT n]
SelectStatement Parser::parseSelect()
{
    SelectStatement statement;

    if(!acceptSymbol("*"))
    {
        do
            statement.columns.push_back(expectName());
        while(acceptSymbol(","));
    }

    expectKeyword("FROM");
    statement.table = expectName();

    if(acceptKeyword("WHERE"))
        statement.where = parseWhere();

    if(acceptKeyword("ORDER"))
    {
        expectKeyword("BY");

        OrderBy orderBy;
        orderBy.column = expectName();

        if(acceptKeyword("DESC"))
            orderBy.ascending = false;
        else
            acceptKeyword("ASC");

        statement.orderBy = orderBy;
    }

    if(acceptKeyword("LIMIT"))
    {
        const string text = current().text;
        const bool wholeNumber = current().type == TokenType::Number &&
                                 text.find_first_not_of("0123456789") == string::npos;

        // 18 digits always fit in 64 bits
        if(!wholeNumber || text.size() > 18)
            fail("a whole number after LIMIT");

        statement.limit = stoull(text);
        position++;
    }

    return statement;
}

// UPDATE name SET column = value WHERE conditions
UpdateStatement Parser::parseUpdate()
{
    UpdateStatement statement;

    statement.table = expectName();
    expectKeyword("SET");
    statement.column = expectName();
    expectSymbol("=");
    statement.value = expectValue();
    expectKeyword("WHERE");
    statement.where = parseWhere();
    return statement;
}

// DELETE FROM name WHERE conditions
DeleteStatement Parser::parseDelete()
{
    DeleteStatement statement;

    expectKeyword("FROM");
    statement.table = expectName();
    expectKeyword("WHERE");
    statement.where = parseWhere();
    return statement;
}

// condition [AND condition] ...
vector<Condition> Parser::parseWhere()
{
    vector<Condition> conditions;

    do
        conditions.push_back(parseCondition());
    while(acceptKeyword("AND"));

    return conditions;
}

// column (= | != | < | <= | > | >=) value
Condition Parser::parseCondition()
{
    Condition condition;
    condition.column = expectName();

    if(acceptSymbol("="))
        condition.op = CompareOp::Equal;
    else if(acceptSymbol("!="))
        condition.op = CompareOp::NotEqual;
    else if(acceptSymbol("<"))
        condition.op = CompareOp::Less;
    else if(acceptSymbol("<="))
        condition.op = CompareOp::LessEqual;
    else if(acceptSymbol(">"))
        condition.op = CompareOp::Greater;
    else if(acceptSymbol(">="))
        condition.op = CompareOp::GreaterEqual;
    else
        fail("a comparison such as =");

    condition.value = expectValue();
    return condition;
}

const Token& Parser::current() const
{
    return tokens[position];
}

bool Parser::acceptKeyword(const string& keyword)
{
    if(current().type != TokenType::Word || Utils::toUpper(current().text) != keyword)
        return false;

    position++;
    return true;
}

bool Parser::acceptSymbol(const string& symbol)
{
    if(current().type != TokenType::Symbol || current().text != symbol)
        return false;

    position++;
    return true;
}

void Parser::expectKeyword(const string& keyword)
{
    if(!acceptKeyword(keyword))
        fail(keyword);
}

void Parser::expectSymbol(const string& symbol)
{
    if(!acceptSymbol(symbol))
        fail("'" + symbol + "'");
}

string Parser::expectName()
{
    if(current().type != TokenType::Word)
        fail("a name");

    return tokens[position++].text;
}

string Parser::expectValue()
{
    if(current().type == TokenType::Symbol || current().type == TokenType::End)
        fail("a value");

    return tokens[position++].text;
}

void Parser::fail(const string& expected) const
{
    throw runtime_error("Expected " + expected + " but found '" + current().text + "'");
}
