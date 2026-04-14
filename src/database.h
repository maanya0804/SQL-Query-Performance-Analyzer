#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include "../external/sqlite/sqlite3.h"

class Database {
private:
    sqlite3* db;

public:
    Database();
    ~Database();

    bool open(const std::string& filename);
    void close();
    bool execute(const std::string& sql);
    sqlite3* getHandle();
};

#endif