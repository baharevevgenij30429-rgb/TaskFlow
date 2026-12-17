#include "DatabaseManager.h"

#include <stdexcept>
#include <string>

namespace {
void checkSqlite(int code, sqlite3* db, const std::string& context) {
    if (code != SQLITE_OK) {
        throw std::runtime_error(context + ": " + sqlite3_errmsg(db));
    }
}
} // namespace

DatabaseManager::DatabaseManager(const std::string& databaseFile) {
    if (sqlite3_open(databaseFile.c_str(), &db_) != SQLITE_OK) {
        std::string error = db_ ? sqlite3_errmsg(db_) : "SQLite failed to open";
        if (db_) sqlite3_close(db_);
        db_ = nullptr;
        throw std::runtime_error("Cannot open database: " + error);
    }

    try {
        sqlite3_busy_timeout(db_, 3000);
        exec("CREATE TABLE IF NOT EXISTS tasks ("
             "id INTEGER PRIMARY KEY,"
             "title TEXT NOT NULL,"
             "priority INTEGER NOT NULL CHECK(priority BETWEEN 1 AND 3),"
             "deadline TEXT NOT NULL,"
             "status INTEGER NOT NULL CHECK(status BETWEEN 0 AND 2)"
             ");");
        exec("CREATE TABLE IF NOT EXISTS settings ("
             "name TEXT PRIMARY KEY,"
             "value INTEGER NOT NULL"
             ");");
    } catch (...) {
        sqlite3_close(db_);
        db_ = nullptr;
        throw;
    }
}

DatabaseManager::~DatabaseManager() {
    if (db_) sqlite3_close(db_);
}

void DatabaseManager::exec(const char* sql) {
    char* error = nullptr;
    const int rc = sqlite3_exec(db_, sql, nullptr, nullptr, &error);
    if (rc != SQLITE_OK) {
        std::string message = error ? error : sqlite3_errmsg(db_);
        sqlite3_free(error);
        throw std::runtime_error("SQLite: " + message);
    }
}

std::vector<Task> DatabaseManager::loadTasks() {
    sqlite3_stmt* stmt = nullptr;
    checkSqlite(sqlite3_prepare_v2(db_,
        "SELECT id, title, priority, deadline, status FROM tasks ORDER BY id;",
        -1, &stmt, nullptr), db_, "Prepare read");

    std::vector<Task> result;
    try {
        int rc;
        while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
            const int id = sqlite3_column_int(stmt, 0);
            const char* title = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            const int priority = sqlite3_column_int(stmt, 2);
            const char* deadline = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
            const int status = sqlite3_column_int(stmt, 4);
            if (!title || !deadline) throw std::runtime_error("NULL task data in database");
            result.emplace_back(id, title, static_cast<Priority>(priority),
                                deadline, static_cast<Status>(status));
        }
        if (rc != SQLITE_DONE) {
            throw std::runtime_error("Read failed: " + std::string(sqlite3_errmsg(db_)));
        }
    } catch (...) {
        sqlite3_finalize(stmt);
        throw;
    }
    sqlite3_finalize(stmt);
    return result;
}

int DatabaseManager::loadNextId() {
    sqlite3_stmt* stmt = nullptr;
    checkSqlite(sqlite3_prepare_v2(db_,
        "SELECT value FROM settings WHERE name='next_id';",
        -1, &stmt, nullptr), db_, "Prepare next ID");
    int nextId = 1;
    int rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        nextId = sqlite3_column_int(stmt, 0);
    } else if (rc != SQLITE_DONE) {
        std::string error = sqlite3_errmsg(db_);
        sqlite3_finalize(stmt);
        throw std::runtime_error("Read next ID: " + error);
    }
    sqlite3_finalize(stmt);
    return nextId;
}

void DatabaseManager::saveTasks(const std::vector<Task>& tasks, int nextId) {
    exec("BEGIN IMMEDIATE TRANSACTION;");
    sqlite3_stmt* stmt = nullptr;
    try {
        exec("DELETE FROM tasks;");
        checkSqlite(sqlite3_prepare_v2(db_,
            "INSERT INTO tasks(id, title, priority, deadline, status) VALUES (?, ?, ?, ?, ?);",
            -1, &stmt, nullptr), db_, "Prepare insert");

        for (const Task& task : tasks) {
            sqlite3_reset(stmt);
            sqlite3_clear_bindings(stmt);
            checkSqlite(sqlite3_bind_int(stmt, 1, task.getId()), db_, "Bind id");
            checkSqlite(sqlite3_bind_text(stmt, 2, task.getTitle().c_str(), -1,
                                          SQLITE_TRANSIENT), db_, "Bind title");
            checkSqlite(sqlite3_bind_int(stmt, 3, static_cast<int>(task.getPriority())),
                        db_, "Bind priority");
            checkSqlite(sqlite3_bind_text(stmt, 4, task.getDeadline().c_str(), -1,
                                          SQLITE_TRANSIENT), db_, "Bind deadline");
            checkSqlite(sqlite3_bind_int(stmt, 5, static_cast<int>(task.getStatus())),
                        db_, "Bind status");
            if (sqlite3_step(stmt) != SQLITE_DONE) {
                throw std::runtime_error("Insert task failed: " +
                                         std::string(sqlite3_errmsg(db_)));
            }
        }
        sqlite3_finalize(stmt);
        stmt = nullptr;

        sqlite3_stmt* settingsStmt = nullptr;
        checkSqlite(sqlite3_prepare_v2(db_,
            "INSERT INTO settings(name,value) VALUES('next_id',?) "
            "ON CONFLICT(name) DO UPDATE SET value=excluded.value;",
            -1, &settingsStmt, nullptr), db_, "Prepare next ID update");
        int rc = sqlite3_bind_int(settingsStmt, 1, nextId);
        if (rc == SQLITE_OK) rc = sqlite3_step(settingsStmt);
        const int finalizeRc = sqlite3_finalize(settingsStmt);
        if (rc != SQLITE_DONE || finalizeRc != SQLITE_OK) {
            throw std::runtime_error("Failed to save next task ID: " +
                                     std::string(sqlite3_errmsg(db_)));
        }
        exec("COMMIT;");
    } catch (...) {
        if (stmt) sqlite3_finalize(stmt);
        try { exec("ROLLBACK;"); } catch (...) {}
        throw;
    }
}
