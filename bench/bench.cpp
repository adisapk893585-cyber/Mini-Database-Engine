// Finds single rows by key, with and without a primary key index.
#include <chrono>
#include <cstdio>
#include <random>
#include <sstream>
#include <string>

#include "../src/Database.h"

using namespace std;
using Clock = chrono::steady_clock;

double averageMicroseconds(const string& definition, int rows, int lookups)
{
    Database db;
    ostringstream out;
    db.execute("CREATE TABLE t(" + definition + ")", out);

    for(int i = 0; i < rows; i++)
        db.execute("INSERT INTO t VALUES(" + to_string(i) + ",name" + to_string(i) + ")", out);

    mt19937 random(1);
    out.str("");
    auto start = Clock::now();

    for(int i = 0; i < lookups; i++)
        db.execute("SELECT * FROM t WHERE id=" + to_string(random() % static_cast<unsigned>(rows)), out);

    return chrono::duration<double, micro>(Clock::now() - start).count() / lookups;
}

int main()
{
    printf("%10s %14s %14s %10s\n", "rows", "scan (us)", "index (us)", "speedup");

    for(int rows : {1000, 10000, 100000, 1000000})
    {
        double scan = averageMicroseconds("id, name", rows, max(20, 2000000 / rows));
        double index = averageMicroseconds("id PRIMARY KEY, name", rows, 100000);
        printf("%10d %14.1f %14.1f %9.0fx\n", rows, scan, index, scan / index);
    }
}
