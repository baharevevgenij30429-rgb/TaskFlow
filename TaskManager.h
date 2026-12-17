#pragma once

#include "Task.h"
#include <string>
#include <vector>

class TaskManager {
private:
    std::vector<Task> tasks_;
    int nextId_ = 1;

public:
    int addTask(const std::string& title, Priority priority,
                const std::string& deadline);
    void restoreTask(const Task& task);
    const std::vector<Task>& getTasks() const;

    bool taskExists(int id) const;
    bool changeStatus(int id, Status status);
    bool removeTask(int id);
    bool editTitle(int id, const std::string& title);
    bool editPriority(int id, Priority priority);
    bool editDeadline(int id, const std::string& deadline);
    std::vector<Task> searchByTitle(const std::string& text) const;
    std::vector<Task> sortedByPriority() const;
    std::vector<Task> sortedByDeadline() const;
    std::vector<Task> getOverdueTasks() const;
    int getNextId() const;
    void restoreNextId(int nextId);
};
