#include "TaskManager.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace {
bool validPriority(Priority p) {
    return p == Priority::LOW || p == Priority::MEDIUM || p == Priority::HIGH;
}
} // namespace

int TaskManager::addTask(const std::string& title, Priority priority,
                         const std::string& deadline) {
    if (!Task::isValidTitle(title) || !Task::isValidDeadline(deadline) ||
        !validPriority(priority) || nextId_ == std::numeric_limits<int>::max()) {
        return -1;
    }
    int id = nextId_;
    tasks_.emplace_back(id, title, priority, deadline);
    ++nextId_;
    return id;
}

void TaskManager::restoreTask(const Task& task) {
    if (taskExists(task.getId()) || task.getId() == std::numeric_limits<int>::max()) {
        throw std::invalid_argument("Invalid or duplicate task ID in database");
    }
    tasks_.push_back(task);
    nextId_ = std::max(nextId_, task.getId() + 1);
}

void TaskManager::restoreNextId(int nextId) {
    if (nextId > nextId_) nextId_ = nextId;
}

int TaskManager::getNextId() const { return nextId_; }

const std::vector<Task>& TaskManager::getTasks() const { return tasks_; }

bool TaskManager::taskExists(int id) const {
    return std::any_of(tasks_.begin(), tasks_.end(),
                       [id](const Task& t) { return t.getId() == id; });
}

bool TaskManager::changeStatus(int id, Status status) {
    for (Task& task : tasks_) {
        if (task.getId() == id) {
            task.setStatus(status);
            return true;
        }
    }
    return false;
}

bool TaskManager::removeTask(int id) {
    auto it = std::remove_if(tasks_.begin(), tasks_.end(),
                             [id](const Task& t) { return t.getId() == id; });
    if (it == tasks_.end()) return false;
    tasks_.erase(it, tasks_.end());
    return true;
}

bool TaskManager::editTitle(int id, const std::string& title) {
    if (!Task::isValidTitle(title)) return false;
    for (Task& task : tasks_) {
        if (task.getId() == id) {
            task.setTitle(title);
            return true;
        }
    }
    return false;
}

bool TaskManager::editPriority(int id, Priority priority) {
    if (!validPriority(priority)) return false;
    for (Task& task : tasks_) {
        if (task.getId() == id) {
            task.setPriority(priority);
            return true;
        }
    }
    return false;
}

bool TaskManager::editDeadline(int id, const std::string& deadline) {
    if (!Task::isValidDeadline(deadline)) return false;
    for (Task& task : tasks_) {
        if (task.getId() == id) {
            task.setDeadline(deadline);
            return true;
        }
    }
    return false;
}

std::vector<Task> TaskManager::searchByTitle(const std::string& text) const {
    std::vector<Task> result;
    for (const Task& task : tasks_) {
        if (task.getTitle().find(text) != std::string::npos) result.push_back(task);
    }
    return result;
}

std::vector<Task> TaskManager::sortedByPriority() const {
    std::vector<Task> result = tasks_;
    std::sort(result.begin(), result.end(), [](const Task& a, const Task& b) {
        if (a.getPriority() != b.getPriority())
            return static_cast<int>(a.getPriority()) > static_cast<int>(b.getPriority());
        return a.getId() < b.getId();
    });
    return result;
}

std::vector<Task> TaskManager::sortedByDeadline() const {
    std::vector<Task> result = tasks_;
    std::sort(result.begin(), result.end(), [](const Task& a, const Task& b) {
        if (a.getDeadline() != b.getDeadline())
            return a.getDeadline() < b.getDeadline();
        return a.getId() < b.getId();
    });
    return result;
}

std::vector<Task> TaskManager::getOverdueTasks() const {
    std::vector<Task> result;
    for (const Task& task : tasks_) {
        if (task.isOverdue()) result.push_back(task);
    }
    return result;
}
