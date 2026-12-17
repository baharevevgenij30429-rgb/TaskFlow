#pragma once

#include "Task.h"
#include "sqlite3.h"

#include <string>
#include <vector>

class DatabaseManager {
private:
    sqlite3* db_ = nullptr;
    void exec(const char* sql);

public:
    explicit DatabaseManager(const std::string& databaseFile);
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    std::vector<Task> loadTasks();
    int loadNextId();
    void saveTasks(const std::vector<Task>& tasks, int nextId);
};
