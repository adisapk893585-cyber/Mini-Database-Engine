#ifndef TABLE_H
#define TABLE_H

#include <cstddef>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

#include "BPlusTree.h"
#include "Statement.h"

// Errors are reported by throwing std::runtime_error, before any change.
class Table
{
public:
    explicit Table(const CreateStatement& definition);

    void insertRow(const std::vector<std::string>& values);
    void select(const SelectStatement& query, std::ostream& out) const;

    // Both return how many rows changed.
    std::size_t updateWhere(const std::vector<Condition>& where, const std::string& column,
                            const std::string& value);
    std::size_t deleteWhere(const std::vector<Condition>& where);

    // Appends queries that would rebuild this table.
    void dump(std::vector<std::string>& queries) const;

private:
    using Row = std::vector<std::string>;

    // How to reach the rows a WHERE clause needs.
    struct Plan
    {
        bool useIndex = false;
        std::optional<std::string> low;      // inclusive bounds on the key
        std::optional<std::string> high;
    };

    CreateStatement definition;

    // A row keeps its position for life, so the index can point at it.
    // A deleted row becomes empty until compact() removes the gaps.
    std::vector<Row> rows;
    std::size_t deletedRows = 0;
    BPlusTree<> index;      // used only when there is a primary key

    std::size_t columnIndex(const std::string& name) const;
    Plan makePlan(const std::vector<Condition>& where) const;
    std::string describe(const Plan& plan) const;

    // Positions of matching rows. Key order if the plan uses the index,
    // insertion order otherwise.
    std::vector<std::size_t> findRows(const std::vector<Condition>& where, const Plan& plan) const;
    void compact();
};

#endif
