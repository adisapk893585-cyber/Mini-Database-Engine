#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "../src/BPlusTree.h"
#include "../src/Database.h"
#include "../src/Storage.h"
#include "../src/Utils.h"

using namespace std;

int failures = 0;

void check(const string& name, const string& actual, const string& expected)
{
    if(actual == expected)
        return;

    failures++;
    cout << "FAILED: " << name << "\n  expected: " << expected << "\n  actual:   " << actual << "\n";
}

// Runs one query. Tabs become spaces and newlines become '|' to keep tests short.
string run(Database& db, const string& query)
{
    ostringstream out;
    db.execute(query, out);

    string text;

    for(char ch : out.str())
    {
        if(ch == '\n')
        {
            while(!text.empty() && text.back() == ' ')
                text.pop_back();
            text += '|';
        }
        else
            text += ch == '\t' ? ' ' : ch;
    }

    return text;
}

Database students()
{
    Database db;
    run(db, "CREATE TABLE s(id,name,age);");
    run(db, "INSERT INTO s VALUES(10,Aditya,20);");
    run(db, "INSERT INTO s VALUES(2,Rahul,19);");
    run(db, "INSERT INTO s VALUES(100,Aman,20);");
    return db;
}

void testSelect()
{
    Database db = students();
    auto expect = [&](const string& query, const string& result) { check(query, run(db, query), result); };

    expect("SELECT * FROM s;", "id name age|10 Aditya 20|2 Rahul 19|100 Aman 20|");
    expect("select * from s", "id name age|10 Aditya 20|2 Rahul 19|100 Aman 20|");
    expect("SELECT name FROM s;", "name|Aditya|Rahul|Aman|");
    expect("SELECT age, id FROM s LIMIT 1;", "age id|20 10|");
    expect("SELECT id FROM s ORDER BY id;", "id|2|10|100|");
    expect("SELECT id FROM s ORDER BY id DESC LIMIT 2;", "id|100|10|");
    expect("SELECT name FROM s ORDER BY id;", "name|Rahul|Aditya|Aman|");
    expect("SELECT id FROM s ORDER BY age;", "id|2|10|100|");          // ties keep their order
    expect("SELECT id FROM s ORDER BY age DESC;", "id|10|100|2|");
    expect("SELECT id FROM s WHERE age=20 ORDER BY id DESC LIMIT 1;", "id|100|");
    expect("SELECT id FROM s WHERE id > 9;", "id|10|100|");
    expect("SELECT id FROM s WHERE id >= 10;", "id|10|100|");
    expect("SELECT id FROM s WHERE id < 10;", "id|2|");
    expect("SELECT id FROM s WHERE id <= 10;", "id|10|2|");
    expect("SELECT id FROM s WHERE name != Rahul;", "id|10|100|");
    expect("SELECT id FROM s WHERE id=999;", "id|");
    expect("SELECT id FROM s WHERE age=20 AND id>10;", "id|100|");
    expect("SELECT id FROM s WHERE age=20 and id>10 AND name=Nobody;", "id|");
    expect("SELECT id FROM s LIMIT 0;", "id|");
    expect("SELECT id FROM s LIMIT 50;", "id|10|2|100|");
}

void testChanges()
{
    Database db = students();

    check("update", run(db, "UPDATE s SET age=21 WHERE id=2;"), "1 row(s) updated.|");
    check("updated value", run(db, "SELECT age FROM s WHERE id=2;"), "age|21|");
    check("update none", run(db, "UPDATE s SET age=1 WHERE id=999;"), "0 row(s) updated.|");
    check("delete", run(db, "DELETE FROM s WHERE age=20;"), "2 row(s) deleted.|");
    check("after delete", run(db, "SELECT id FROM s;"), "id|2|");
    check("show", run(db, "SHOW TABLES;"), "s|");
}

void testValues()
{
    Database db;
    run(db, "CREATE TABLE t(v)");

    for(const string value : {"'Kumar, A'", "'it''s WHERE'", "9876543210987654321098", "-5", "2.50", "''"})
        check("insert " + value, run(db, "INSERT INTO t VALUES(" + value + ")"), "1 row(s) inserted.|");

    check("mixed sort", run(db, "SELECT * FROM t ORDER BY v"),
          "v|-5|2.50|9876543210987654321098||Kumar, A|it's WHERE|");
    check("decimal equality", run(db, "SELECT v FROM t WHERE v=2.5"), "v|2.50|");
    check("quoted text", run(db, "SELECT v FROM t WHERE v='Kumar, A'"), "v|Kumar, A|");
}

void testErrors()
{
    Database db = students();

    for(const string query : {
            "", ";", "HELLO", "SELECT", "SELECT * FROM", "SELECT * s", "SELECT * FROM missing",
            "SELECT nope FROM s", "SELECT * FROM s WHERE", "SELECT * FROM s WHERE nope=1",
            "SELECT * FROM s WHERE id", "SELECT * FROM s ORDER BY nope", "SELECT * FROM s ORDER id",
            "SELECT * FROM s LIMIT abc", "SELECT * FROM s LIMIT -1", "SELECT * FROM s LIMIT 1.5",
            "SELECT * FROM s LIMIT 99999999999999999999", "SELECT * FROM s LIMIT 1 ORDER BY id",
            "SELECT * FROM s extra", "CREATE TABLE s(id)", "CREATE TABLE x()", "CREATE TABLE x(a,a)",
            "CREATE TABLE x(a", "INSERT INTO s VALUES(1,2)", "INSERT INTO s VALUES(1,2,3,4)",
            "INSERT INTO s VALUES(1,,3)", "INSERT INTO s VALUES(1,'open,3)",
            "INSERT INTO s VALUES(1,a,20-06-2026)", "UPDATE s SET age=1", "DELETE FROM s",
            "SELECT * FROM s WHERE id=1 AND", "SELECT * FROM s WHERE id=1 AND nope=2", "EXPLAIN DELETE FROM s WHERE id=1",
            "EXPLAIN SELECT * FROM s WHERE nope=1", "CREATE TABLE x(a PRIMARY KEY, b PRIMARY KEY)", "CREATE TABLE x(a PRIMARY)", "SELECT # FROM s"})
        check("error: " + query, run(db, query).substr(0, 7), "Error: ");

    check("errors change nothing", run(db, "SELECT id FROM s"), "id|10|2|100|");
}

// ORDER BY needs a consistent ordering: every pair in this sorted list must agree.
void testCompareValues()
{
    const vector<string> sorted = {"-100", "-20.5", "-20", "0", "0.05", "0.5", "3", "20", "100",
                                   "99999999999999999999", "", "-", "10a", "A", "a", "b"};

    for(size_t i = 0; i < sorted.size(); i++)
    {
        for(size_t j = 0; j < sorted.size(); j++)
        {
            int order = Utils::compareValues(sorted[i], sorted[j]);
            check("compare " + sorted[i] + " with " + sorted[j],
                  order < 0 ? "<" : order > 0 ? ">" : "=", i < j ? "<" : i > j ? ">" : "=");
        }
    }

    check("007 = 7", to_string(Utils::compareValues("007", "7")), "0");
    check("-0 = 0", to_string(Utils::compareValues("-0", "0")), "0");
}

void testPrimaryKey()
{
    Database db;
    auto expect = [&](const string& query, const string& result) { check(query, run(db, query), result); };

    run(db, "CREATE TABLE t(id PRIMARY KEY, v)");
    for(int id : {5, 1, 9, 3})
        run(db, "INSERT INTO t VALUES(" + to_string(id) + ",a)");

    expect("INSERT INTO t VALUES(5,b)", "Error: Duplicate primary key '5'|");
    expect("INSERT INTO t VALUES(05.0,b)", "Error: Duplicate primary key '05.0'|");
    expect("UPDATE t SET id=1 WHERE id=5", "Error: Duplicate primary key '1'|");
    expect("UPDATE t SET id=7 WHERE v=a", "Error: Duplicate primary key '7'|");
    expect("SELECT id FROM t", "id|5|1|9|3|");
    expect("UPDATE t SET id=5 WHERE id=5", "1 row(s) updated.|");
    expect("UPDATE t SET id=6 WHERE id=5", "1 row(s) updated.|");
    expect("SELECT id FROM t WHERE id>=3 AND id<9", "id|6|3|");
    expect("SELECT id FROM t WHERE id>6 AND id<3", "id|");
    expect("EXPLAIN SELECT * FROM t WHERE id>=3 AND v=a AND id<9", "Index scan on id from 3 to 9|");
    expect("EXPLAIN SELECT * FROM t WHERE v=a", "Full scan of 4 row(s)|");
    expect("EXPLAIN SELECT * FROM t WHERE id != 3", "Full scan of 4 row(s)|");
}

// Random operations on the tree and on std::map must always agree.
template <size_t MaxKeys>
void testTree(unsigned seed, int steps, int keyRange)
{
    mt19937 random(seed);
    BPlusTree<MaxKeys> tree;
    map<int, size_t> model;

    for(int step = 0; step < steps; step++)
    {
        int key = static_cast<int>(random() % static_cast<unsigned>(keyRange)) - keyRange / 2;
        bool growing = step / (keyRange * 2) % 2 == 0;      // alternately fill and drain
        bool same;

        if(random() % 10 < (growing ? 7u : 3u))
            same = tree.insert(to_string(key), static_cast<size_t>(step)) ==
                   model.emplace(key, static_cast<size_t>(step)).second;
        else
            same = tree.erase(to_string(key)) == (model.erase(key) == 1);

        auto it = model.find(key);
        optional<size_t> found = tree.find(to_string(key));
        same = same && tree.size() == model.size() && found.has_value() == (it != model.end()) &&
               (!found || *found == it->second);

        if(step % 97 == 0)
        {
            tree.validate();
            string low = to_string(key);
            auto expected = model.lower_bound(key);
            tree.scan(&low, [&](const string& k, size_t row)
            {
                same = same && expected != model.end() && k == to_string(expected->first) && row == expected->second;
                ++expected;
                return same;
            });
            same = same && expected == model.end();
        }

        if(!same)
        {
            check("tree step " + to_string(step), "different", "same");
            return;
        }
    }

    while(!model.empty())
    {
        tree.erase(to_string(model.begin()->first));
        model.erase(model.begin());
    }

    tree.validate();
    check("drained tree", to_string(tree.size()) + " " + to_string(tree.height()), "0 1");
}

// The same queries on a table with an index and one without must give the
// same answers: an index may only change speed.
void testIndexAgainstScan()
{
    mt19937 random(11);
    Database db;
    run(db, "CREATE TABLE a(id PRIMARY KEY, v)");
    run(db, "CREATE TABLE b(id, v)");
    const vector<string> ops = {"=", "!=", "<", "<=", ">", ">="};
    auto number = [&](unsigned below) { return to_string(random() % below); };

    for(int step = 0; step < 30000; step++)
    {
        unsigned kind = random() % 10;
        bool draining = step / 10000 == 1;
        string where = " WHERE id " + ops[random() % 6] + " " + number(4000) + " AND id " +
                       ops[random() % 6] + " " + number(4000) + (random() % 2 ? " AND v < " + number(9) : "");
        string start, rest;

        if(kind < 7 && !draining)
            start = "INSERT INTO ", rest = " VALUES(" + number(4000) + "," + number(9) + ")";
        else if(kind < 8)
            start = "DELETE FROM ", rest = " WHERE id " + string(draining ? "<" : "=") + " " + number(draining ? 900 : 4000);
        else if(kind < 9)
            start = "UPDATE ", rest = " SET id=" + number(4000) + " WHERE id=" + number(4000);
        else
            start = "SELECT * FROM ", rest = where + (random() % 2 ? " ORDER BY v DESC LIMIT 20" : "");

        string withIndex = run(db, start + "a" + rest);

        // Only the indexed table rejects duplicates, so skip those for b
        if(withIndex.rfind("Error: Duplicate", 0) == 0)
            continue;

        string withScan = run(db, start + "b" + rest);
        check(start + "a" + rest, withIndex, withScan);

        if(failures)
            return;
    }

    check("final contents", run(db, "SELECT * FROM a"), run(db, "SELECT * FROM b"));
}

string readFile(const filesystem::path& path)
{
    ifstream in(path, ios::binary);
    return string(istreambuf_iterator<char>(in), {});
}

void writeFile(const filesystem::path& path, const string& data)
{
    ofstream(path, ios::binary) << data;
}

void testStorage()
{
    const filesystem::path file = filesystem::temp_directory_path() / "minidb-test.db";
    filesystem::remove(file);
    const string all = "SELECT * FROM t";
    vector<string> states;      // contents after each saved change

    {
        Database db(file.string());
        for(const string query : {"CREATE TABLE t(id PRIMARY KEY, v)", "INSERT INTO t VALUES(1,'it''s, ok')",
                                  "INSERT INTO t VALUES(2,b)", "UPDATE t SET v=c WHERE id=2", "DELETE FROM t WHERE id=1"})
        {
            states.push_back(run(db, all));
            run(db, query);
            run(db, "INSERT INTO t VALUES(2,rejected,3)");
        }
        states.push_back(run(db, all));
    }

    // Cut the file at every possible byte, as a crash might. What remains
    // must always be one of the states above, and must accept new changes.
    const string saved = readFile(file);
    size_t previous = 0;

    for(size_t size = 8; size <= saved.size(); size++)
    {
        writeFile(file, saved.substr(0, size));
        size_t state = states.size();
        {
            Database db(file.string());
            string now = run(db, all);
            for(size_t i = previous; i < states.size() && state == states.size(); i++)
                if(states[i] == now) state = i;
            run(db, "CREATE TABLE extra(a)");
        }
        Database again(file.string());
        check("cut at " + to_string(size), state < states.size() ? "valid" : "invalid", "valid");
        check("append after cut", run(again, "SELECT * FROM extra"), "a|");
        previous = state;
    }

    check("full file", to_string(previous), to_string(states.size() - 1));

    // A second program must be refused while the first has the file open
    {
        Database first(file.string());
        bool locked = false;
        try { Database second(file.string()); } catch(const runtime_error&) { locked = true; }
        check("second opener", locked ? "refused" : "opened", "refused");
        check("first still works", run(first, "INSERT INTO t VALUES(77,x)"), "1 row(s) inserted.|");
    }
    check("open after release", run(*make_unique<Database>(file.string()), "SELECT id FROM t WHERE id=77"), "id|77|");

    writeFile(file, "something else entirely");
    bool refused = false;
    try { Database db(file.string()); } catch(const runtime_error&) { refused = true; }
    check("foreign file", refused ? "refused" : "opened", "refused");
    check("foreign file untouched", readFile(file), "something else entirely");
    filesystem::remove(file);

    // Repeatedly updating one row must not grow the file without limit
    string before;
    {
        Database db(file.string());
        run(db, "CREATE TABLE t(id PRIMARY KEY, v)");
        run(db, "INSERT INTO t VALUES('q''1',x)");
        const string big(100000, 'z');
        for(int i = 0; i < 40; i++)
            run(db, "UPDATE t SET v='" + big + to_string(i) + "' WHERE id='q''1'");
        before = run(db, all);
    }
    check("log compacted", filesystem::file_size(file) < 1500000 ? "small" : "large", "small");
    Database db(file.string());
    check("after compaction", run(db, all) == before ? "same" : "different", "same");
    filesystem::remove(file);
    filesystem::remove(file.string() + ".lock");
}

int main()
{
    testPrimaryKey();
    testTree<3>(1, 60000, 500);
    testTree<4>(2, 60000, 2000);
    testTree<64>(3, 100000, 20000);
    testIndexAgainstScan();
    testStorage();
    testSelect();
    testChanges();
    testValues();
    testErrors();
    testCompareValues();

    if(failures == 0)
        cout << "All tests passed\n";

    return failures == 0 ? 0 : 1;
}
