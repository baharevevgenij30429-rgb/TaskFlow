#pragma once

#include <string>

enum class Priority {
    LOW = 1,
    MEDIUM = 2,
    HIGH = 3
};

enum class Status {
    TODO = 0,
    IN_PROGRESS = 1,
    DONE = 2
};

class Task {
private:
    int id_;
    std::string title_;
    Priority priority_;
    std::string deadline_;
    Status status_;

public:
    Task(int id, const std::string& title, Priority priority,
         const std::string& deadline, Status status = Status::TODO);

    int getId() const;
    const std::string& getTitle() const;
    Priority getPriority() const;
    const std::string& getDeadline() const;
    Status getStatus() const;

    void setTitle(const std::string& title);
    void setPriority(Priority priority);
    void setDeadline(const std::string& deadline);
    void setStatus(Status status);
    bool isOverdue() const;

    static bool isValidTitle(const std::string& title);
    static bool isValidDate(const std::string& date);       // Calendar check; past dates allowed
    static bool isValidDeadline(const std::string& date);   // New/edited deadlines cannot be in the past
};

std::string toString(Priority priority);
std::string toString(Status status);
