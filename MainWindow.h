#pragma once

#include "DatabaseManager.h"
#include "TaskManager.h"

#include <QMainWindow>
#include <QString>
#include <string>

class QComboBox;
class QLineEdit;
class QLabel;
class QTableWidget;
class QPushButton;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(const std::string& databaseFile, QWidget* parent = nullptr);

private:
    DatabaseManager database_;
    TaskManager manager_;
    QTableWidget* table_ = nullptr;
    QLineEdit* searchInput_ = nullptr;
    QComboBox* filterInput_ = nullptr;
    QComboBox* sortInput_ = nullptr;
    QLabel* totalValue_ = nullptr;
    QLabel* activeValue_ = nullptr;
    QLabel* doneValue_ = nullptr;
    QLabel* overdueValue_ = nullptr;
    QLabel* footerInfo_ = nullptr;
    QString databasePath_;

    void setupUi();
    void refreshTable();
    void refreshStats();
    void refreshAll();
    int selectedTaskId() const;
    const Task* selectedTask() const;
    bool taskEditor(const Task* existing, QString& title, Priority& priority,
                    QString& deadline);
    void createTask();
    void editTask();
    void deleteTask();
    void changeTaskStatus();
    void persistChanges();
};
