#ifndef DATABASE_H
#define DATABASE_H

#include <map>
#include <memory>
#include <ostream>
#include <string>

#include "Statement.h"
#include "Storage.h"
#include "Table.h"

class Database
{
public:
    Database() = default;                               // in memory only
    explicit Database(const std::string& file);         // saved in this file

    // Runs one query and writes the result, or an error message, to out.
    // A successful change is on disk before its result is written. Throws
    // only if saving fails; the database must not be used after that.
    void execute(const std::string& query, std::ostream& out);

private:
    std::map<std::string, Table> tables;
    std::unique_ptr<Storage> storage;

    Table& getTable(const std::string& name);

    // One overload per statement type, chosen by std::visit
    void run(const CreateStatement& statement, std::ostream& out);
    void run(const InsertStatement& statement, std::ostream& out);
    void run(const SelectStatement& statement, std::ostream& out);
    void run(const UpdateStatement& statement, std::ostream& out);
    void run(const DeleteStatement& statement, std::ostream& out);
    void run(const ShowTablesStatement& statement, std::ostream& out);
};

#endif
