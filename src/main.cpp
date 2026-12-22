#include <exception>
#include <iostream>
#include <string>

#include "Database.h"
#include "Utils.h"

using namespace std;

// Usage: MiniDB [file]     Without a file, data lives in memory only.
int main(int argc, char* argv[])
{
    try
    {
        Database database = argc > 1 ? Database(argv[1]) : Database();
        string query;

        // getline fails at end of input, which also ends the program
        while(cout << "MiniDB > " << flush && getline(cin, query))
        {
            if(query.find_first_not_of(" \t\r") == string::npos)
                continue;

            string command = Utils::toUpper(query);

            if(command == "EXIT" || command == "EXIT;")
                break;

            database.execute(query, cout);
        }
    }
    catch(const exception& error)
    {
        // Saving failed. Stop rather than accept changes that would be lost.
        cerr << "Fatal: " << error.what() << "\n";
        return 1;
    }

    return 0;
}
