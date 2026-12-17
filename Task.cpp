#include "Task.h"

#include <array>
#include <algorithm>
#include <cctype>
#include <ctime>
#include <stdexcept>

namespace {
std::string todayDate() {
    std::time_t now = std::time(nullptr);
    const std::tm* today = std::localtime(&now);
    if (!today) {
        throw std::runtime_error("Cannot determine today's date");
    }

    char buffer[11] = {};
    if (std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", today) == 0) {
        throw std::runtime_error("Cannot format today's date");
    }
    return buffer;
}

bool validPriority(Priority priority) {
    return priority == Priority::LOW || priority == Priority::MEDIUM ||
           priority == Priority::HIGH;
}

bool validStatus(Status status) {
    return status == Status::TODO || status == Status::IN_PROGRESS ||
           status == Status::DONE;
}
} // namespace

Task::Task(int id, const std::string& title, Priority priority,
           const std::string& deadline, Status status)
    : id_(id), title_(title), priority_(priority),
      deadline_(deadline), status_(status) {
    // Existing tasks can have old deadlines: that is how OVERDUE works.
    if (id <= 0 || !isValidTitle(title) || !validPriority(priority) ||
        !isValidDate(deadline) || !validStatus(status)) {
        throw std::invalid_argument("Invalid task data");
    }
}

int Task::getId() const { return id_; }
const std::string& Task::getTitle() const { return title_; }
Priority Task::getPriority() const { return priority_; }
const std::string& Task::getDeadline() const { return deadline_; }
Status Task::getStatus() const { return status_; }

void Task::setTitle(const std::string& title) {
    if (!isValidTitle(title)) {
        throw std::invalid_argument("Invalid task title");
    }
    title_ = title;
}

void Task::setPriority(Priority priority) {
    if (!validPriority(priority)) {
        throw std::invalid_argument("Invalid priority");
    }
    priority_ = priority;
}

void Task::setDeadline(const std::string& deadline) {
    if (!isValidDeadline(deadline)) {
        throw std::invalid_argument("Invalid or past deadline");
    }
    deadline_ = deadline;
}

void Task::setStatus(Status status) {
    if (!validStatus(status)) {
        throw std::invalid_argument("Invalid status");
    }
    status_ = status;
}

bool Task::isValidTitle(const std::string& title) {
    if (title.empty() || std::count_if(title.begin(), title.end(), [](unsigned char c) { return (c & 0xC0) != 0x80; }) > 40) return false;
    return title.find_first_not_of(" \t\r\n") != std::string::npos &&
           title.find_first_of("\r\n") == std::string::npos;
}

bool Task::isValidDate(const std::string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
    for (int i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(date[i]))) return false;
    }

    const int year = std::stoi(date.substr(0, 4));
    const int month = std::stoi(date.substr(5, 2));
    const int day = std::stoi(date.substr(8, 2));
    if (year < 1 || month < 1 || month > 12) return false;

    std::array<int, 12> days = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (year % 400 == 0 || (year % 4 == 0 && year % 100 != 0)) days[1] = 29;
    return day >= 1 && day <= days[month - 1];
}

bool Task::isValidDeadline(const std::string& date) {
    return isValidDate(date) && date >= todayDate();
}

bool Task::isOverdue() const {
    return status_ != Status::DONE && deadline_ < todayDate();
}

std::string toString(Priority priority) {
    switch (priority) {
        case Priority::LOW: return "LOW";
        case Priority::MEDIUM: return "MEDIUM";
        case Priority::HIGH: return "HIGH";
    }
    return "UNKNOWN";
}

std::string toString(Status status) {
    switch (status) {
        case Status::TODO: return "TODO";
        case Status::IN_PROGRESS: return "IN PROGRESS";
        case Status::DONE: return "DONE";
    }
    return "UNKNOWN";
}
