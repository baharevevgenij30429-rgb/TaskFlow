#include "MainWindow.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QKeyEvent>
#include <QMenu>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <cstdio>
#include <cstdlib>

static void check(bool passed, const char* message) {
    if (!passed) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

static QPushButton* button(QWidget& parent, const QString& text) {
    for (auto* candidate : parent.findChildren<QPushButton*>())
        if (candidate->text().contains(text)) return candidate;
    check(false, "button missing");
    return nullptr;
}

static void edit(MainWindow& window, bool create, const QString& title, QString date) {
    QTimer::singleShot(0, [&]() {
        auto* dialog = QApplication::activeModalWidget();
        check(dialog, "editor visible");
        const auto fields = dialog->findChildren<QLineEdit*>();
        check(fields.size() == 2, "editor fields");
        fields[0]->setText(title);
        auto* save = button(*dialog, "Сохранить");
        if (date.isEmpty()) {
            check(fields[1]->text() == "2000-01-01", "preserve overdue deadline");
        } else {
            for (QString invalid : {"2099-02-29", "2001-01-01", "2099-2-03", "2099-04-31"}) {
                fields[1]->setText(invalid);
                check(!save->isEnabled(), "reject invalid deadline");
            }
            fields[1]->setText(date);
        }
        dialog->findChild<QComboBox*>()->setCurrentIndex(2);
        check(save->isEnabled(), "valid editor");
        save->click();
    });
    button(window, create ? "Новая задача" : "Редактировать")->click();
}

static void firstRun(const QString& path) {
    {
        DatabaseManager seed(path.toStdString());
        seed.saveTasks({Task(7, "Черновик", Priority::LOW, "2000-01-01", Status::TODO)}, 12);
    }
    MainWindow window(path.toStdString());
    window.show();
    QApplication::processEvents();
    auto* table = window.findChild<QTableWidget*>();
    check(table->rowCount() == 1 && table->isColumnHidden(2), "compact startup");
    window.findChild<QCheckBox*>()->click();
    check(!table->isColumnHidden(2), "expanded list");
    table->selectRow(0);
    edit(window, false, "Обзор", {});
    edit(window, true, "Подготовить пояснительную записку", "2096-02-29");
    check(table->rowCount() == 2 && table->item(1,0)->text() == "12", "create and retain sequence");
    auto* search = window.findChild<QLineEdit*>("searchInput");
    search->setText("ПОЯСНИТЕЛЬНУЮ");
    check(table->rowCount() == 1 && table->item(0,0)->text() == "12", "Cyrillic search");
    search->clear();
    auto combos = window.findChildren<QComboBox*>();
    combos[0]->setCurrentIndex(3);
    check(table->rowCount() == 1 && table->item(0,4)->text() == "2000-01-01", "overdue filter");
    combos[0]->setCurrentIndex(0);
    table->selectRow(0);
    QTimer::singleShot(0, [] {
        auto* menu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
        check(menu, "status menu");
        menu->setActiveAction(menu->actions().last());
        QKeyEvent key(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
        QApplication::sendEvent(menu, &key);
    });
    button(window, "Изменить статус")->click();
    combos[0]->setCurrentIndex(2);
    check(table->rowCount() == 1 && table->item(0,0)->text() == "7", "completed filter");
    combos[0]->setCurrentIndex(0);
    edit(window, true, "Удалить", "2095-01-01");
    combos[1]->setCurrentIndex(2);
    check(table->item(1,0)->text() == "13", "deadline sort");
    table->selectRow(1);
    QTimer::singleShot(0, [] {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        check(box, "confirmation");
        box->button(QMessageBox::Yes)->click();
    });
    button(window, "Удалить")->click();
    check(table->rowCount() == 2, "delete");
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    auto args = app.arguments();
    if (args.size() == 3) {
        if (args[1] == "write") firstRun(args[2]);
        else {
            MainWindow window(args[2].toStdString());
            window.show();
            QApplication::processEvents();
            DatabaseManager db(args[2].toStdString());
            const auto tasks = db.loadTasks();
            check(window.findChild<QTableWidget*>()->rowCount() == 2, "restored UI");
            check(tasks.size() == 2 && tasks[0].getId() == 7 && tasks[0].getTitle() == "Обзор"
                && tasks[0].getStatus() == Status::DONE && !tasks[0].isOverdue()
                && tasks[1].getPriority() == Priority::HIGH && db.loadNextId() == 14, "restart persistence");
        }
        return 0;
    }
    TaskManager manager;
    manager.restoreTask(Task(1,"Low",Priority::LOW,"2000-01-01",Status::TODO));
    manager.restoreTask(Task(2,"High",Priority::HIGH,"2000-01-01",Status::IN_PROGRESS));
    check(manager.sortedByPriority().front().getId() == 2, "priority sort");
    check(Task::isValidDate("2000-02-29") && !Task::isValidDate("1900-02-29"), "leap centuries");
    QTemporaryDir dir;
    check(dir.isValid(), "temporary directory");
    for (QString phase : {"write","read"})
        check(QProcess::execute(app.applicationFilePath(), {phase, dir.filePath("tasks.db")}) == 0,
              "separate GUI process");
    std::puts("PASS: GUI CRUD, validation, search, priorities, dates, status, filters, SQLite restart");
}
