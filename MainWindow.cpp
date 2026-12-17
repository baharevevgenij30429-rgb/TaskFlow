#include "MainWindow.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QColor>
#include <QCursor>
#include <QDate>
#include <QCheckBox>
#include <QTimer>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <exception>
#include <vector>
#include <utility>

namespace {
QString qs(const std::string& text) {
    return QString::fromUtf8(text.c_str());
}

std::string utf8(const QString& text) {
    return text.toUtf8().toStdString();
}

QLabel* createStat(QHBoxLayout* cards, const QString& caption, QLabel*& number,
                   const QString& accentColor) {
    auto* panel = new QFrame;
    panel->setObjectName("statCard");
    auto* inside = new QVBoxLayout(panel);
    inside->setContentsMargins(19, 17, 19, 15);
    inside->setSpacing(6);
    auto* label = new QLabel(caption);
    label->setObjectName("statCaption");
    number = new QLabel("0");
    number->setObjectName("statNumber");
    number->setStyleSheet("color: " + accentColor + ";");
    inside->addWidget(label);
    inside->addWidget(number);
    cards->addWidget(panel);
    return label;
}
}

MainWindow::MainWindow(const std::string& databaseFile, QWidget* parent)
    : QMainWindow(parent), database_(databaseFile),
      databasePath_(QString::fromUtf8(databaseFile.c_str())) {
    for (const Task& task : database_.loadTasks()) {
        manager_.restoreTask(task);
    }
    manager_.restoreNextId(database_.loadNextId());
    setupUi();
    refreshAll();
    auto* clock = new QTimer(this);
    connect(clock, &QTimer::timeout, this, [this, day = QDate::currentDate()]() mutable {
        if (day != QDate::currentDate()) {
            day = QDate::currentDate();
            refreshAll();
        }
    });
    clock->start(30000);
}

void MainWindow::setupUi() {
    setWindowTitle("TaskFlow — Задачи");
    resize(1250, 770);
    setMinimumSize(980, 650);

    auto* root = new QWidget(this);
    root->setObjectName("root");
    setCentralWidget(root);
    auto* row = new QHBoxLayout(root);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);

    auto* sidebar = new QWidget;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(212);
    auto* sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(21, 33, 20, 20);
    sideLayout->setSpacing(12);
    auto* brand = new QLabel("◈  TASKFLOW");
    brand->setObjectName("brand");
    sideLayout->addWidget(brand);
    auto* sideCaption = new QLabel("Планировщик задач");
    sideCaption->setObjectName("muted");
    sideLayout->addWidget(sideCaption);
    sideLayout->addSpacing(40);

    auto addNav = [this, sideLayout](const QString& label, int filter) {
        auto* button = new QPushButton(label);
        button->setObjectName("navButton");
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(44);
        button->setProperty("filterIndex", filter);
        sideLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, filter]() {
            filterInput_->setCurrentIndex(filter);
            refreshTable();
        });
    };
    addNav("▦   Все задачи", 0);
    addNav("◷   Активные", 1);
    addNav("✓   Выполненные", 2);
    addNav("!   Просроченные", 3);
    sideLayout->addStretch();
    auto* version = new QLabel("Версия 1.0  ·  C++ / Qt / SQLite");
    version->setObjectName("muted");
    version->setWordWrap(true);
    sideLayout->addWidget(version);
    row->addWidget(sidebar);

    auto* content = new QWidget;
    content->setObjectName("content");
    auto* main = new QVBoxLayout(content);
    main->setContentsMargins(34, 30, 34, 24);
    main->setSpacing(22);
    auto* header = new QHBoxLayout;
    auto* titles = new QVBoxLayout;
    titles->setSpacing(3);
    auto* title = new QLabel("Мои задачи");
    title->setObjectName("heading");
    auto* subtitle = new QLabel("Контролируйте задачи, приоритеты и сроки выполнения");
    subtitle->setObjectName("muted");
    titles->addWidget(title);
    titles->addWidget(subtitle);
    header->addLayout(titles);
    header->addStretch();
    auto* create = new QPushButton("+  Новая задача");
    create->setObjectName("primaryButton");
    create->setMinimumHeight(43);
    create->setCursor(Qt::PointingHandCursor);
    header->addWidget(create);
    connect(create, &QPushButton::clicked, this, &MainWindow::createTask);
    main->addLayout(header);

    auto* stats = new QHBoxLayout;
    stats->setSpacing(12);
    createStat(stats, "Всего задач", totalValue_, "#E7EAFF");
    createStat(stats, "Активные", activeValue_, "#8C9EFF");
    createStat(stats, "Выполнено", doneValue_, "#5ED9B8");
    createStat(stats, "Просрочено", overdueValue_, "#FF8F9D");
    main->addLayout(stats);

    auto* controls = new QHBoxLayout;
    controls->setSpacing(10);
    searchInput_ = new QLineEdit;
    searchInput_->setObjectName("searchInput");
    searchInput_->setPlaceholderText("Поиск по названию…");
    searchInput_->setClearButtonEnabled(true);
    searchInput_->setMinimumHeight(41);
    controls->addWidget(searchInput_, 1);
    filterInput_ = new QComboBox;
    filterInput_->addItems({"Все задачи", "Активные", "Выполненные", "Просроченные"});
    filterInput_->setMinimumWidth(166);
    filterInput_->setMinimumHeight(41);
    controls->addWidget(filterInput_);
    sortInput_ = new QComboBox;
    sortInput_->addItems({"По ID", "По приоритету", "По сроку"});
    sortInput_->setMinimumWidth(164);
    sortInput_->setMinimumHeight(41);
    controls->addWidget(sortInput_);
    main->addLayout(controls);
    connect(searchInput_, &QLineEdit::textChanged, this, [this](const QString&) { refreshTable(); });
    connect(filterInput_, &QComboBox::currentIndexChanged, this, [this](int) { refreshTable(); });
    connect(sortInput_, &QComboBox::currentIndexChanged, this, [this](int) { refreshTable(); });

    table_ = new QTableWidget;
    table_->setColumnCount(5);
    table_->setHorizontalHeaderLabels({"ID", "Название", "Приоритет", "Статус", "Дедлайн"});
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    table_->setColumnWidth(0, 65);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
    table_->setColumnWidth(2, 128);
    table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    table_->setColumnWidth(3, 150);
    table_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    table_->setColumnWidth(4, 135);
    table_->verticalHeader()->setVisible(false);
    table_->setShowGrid(false);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setAlternatingRowColors(true);
    table_->setFocusPolicy(Qt::NoFocus);
    table_->setSortingEnabled(false);
    table_->verticalHeader()->setDefaultSectionSize(34);
    auto* details = new QCheckBox("Показать приоритет, статус и срок");
    main->addWidget(details);
    for (int column = 2; column < 5; ++column) table_->hideColumn(column);
    connect(details, &QCheckBox::toggled, this, [this](bool visible) {
        for (int column = 2; column < 5; ++column) table_->setColumnHidden(column, !visible);
    });
    main->addWidget(table_, 1);
    connect(table_, &QTableWidget::cellDoubleClicked, this, [this](int, int) { editTask(); });

    auto* bottom = new QHBoxLayout;
    bottom->setSpacing(10);
    auto addAction = [this, bottom](const QString& text,
                                    void (MainWindow::*action)()) {
        auto* button = new QPushButton(text);
        button->setObjectName("secondaryButton");
        button->setMinimumHeight(39);
        button->setCursor(Qt::PointingHandCursor);
        bottom->addWidget(button);
        connect(button, &QPushButton::clicked, this, action);
    };
    addAction("Редактировать", &MainWindow::editTask);
    addAction("Изменить статус", &MainWindow::changeTaskStatus);
    addAction("Удалить", &MainWindow::deleteTask);
    bottom->addStretch();
    footerInfo_ = new QLabel("SQLite: " + databasePath_);
    footerInfo_->setObjectName("muted");
    footerInfo_->setToolTip(databasePath_);
    footerInfo_->setMaximumWidth(360);
    footerInfo_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    bottom->addWidget(footerInfo_);
    main->addLayout(bottom);
    row->addWidget(content, 1);

    setStyleSheet(R"(
        QWidget#root, QWidget#content { background: #0B1020; color: #E8ECFB; }
        QWidget#sidebar { background: #121A2D; border-right: 1px solid #25304A; }
        QLabel { color: #E8ECFB; background: transparent; }
        QLabel#brand { color: #A3ACFF; font-size: 19px; font-weight: 800; letter-spacing: 1px; }
        QLabel#heading { font-size: 30px; font-weight: 750; }
        QLabel#muted { color: #8894AF; font-size: 12px; }
        QLabel#statCaption { color: #91A0BF; font-size: 12px; }
        QLabel#statNumber { font-size: 28px; font-weight: bold; }
        QFrame#statCard { background-color: #171F34; border: 1px solid #283450; border-radius: 12px; }
        QPushButton { border-radius: 9px; padding: 9px 16px; font-weight: 600; }
        QPushButton#primaryButton { background: #6C71F2; color: white; border: 0px; }
        QPushButton#primaryButton:hover { background: #8286FF; }
        QPushButton#secondaryButton { background: #1D2841; color: #C4CEF2; border: 1px solid #303C5C; }
        QPushButton#secondaryButton:hover { background: #283658; }
        QPushButton#navButton { text-align: left; background: transparent; color: #A9B6D7; border: 0px; }
        QPushButton#navButton:hover { background: #24314D; color: white; }
        QLineEdit, QComboBox { color: #E8ECFB; background: #182238; border: 1px solid #30405F;
                               border-radius: 8px; padding: 7px 10px; }
        QLineEdit:focus, QComboBox:focus { border: 1px solid #8589FF; }
        QComboBox::drop-down { border: none; width: 20px; }
        QComboBox QAbstractItemView { background: #1B2843; color: #EDF0FF; selection-background-color: #5B66B9; }
        QTableWidget { color: #DCE5F8; background: #131C30; alternate-background-color: #162039;
                       border: 1px solid #2A3651; border-radius: 10px; selection-background-color: #35456D;
                       selection-color: white; font-size: 13px; }
        QHeaderView::section { color: #95A3C4; background: #1D2841; border: none;
                               border-bottom: 1px solid #344263; padding: 11px; font-weight: bold; }
        QTableCornerButton::section { background: #1D2841; border: none; }
        QScrollBar:vertical { width: 10px; background: #131C30; }
        QScrollBar::handle:vertical { background: #364260; border-radius: 4px; min-height: 24px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QDialog, QMenu { background: #182238; color: #E8ECFB; }
        QCheckBox { color: #B9C9E8; }
        QDialogButtonBox QPushButton { background: #35456D; color: white; }
        QDialogButtonBox QPushButton:disabled { background: #263046; color: #919CB1; }
        QMessageBox { background: #1D2841; color: white; }
    )");
}

void MainWindow::refreshStats() {
    const auto& tasks = manager_.getTasks();
    int active = 0;
    int done = 0;
    int overdue = 0;
    for (const Task& t : tasks) {
        if (t.getStatus() == Status::DONE) ++done;
        else ++active;
        if (t.isOverdue()) ++overdue;
    }
    totalValue_->setText(QString::number(static_cast<int>(tasks.size())));
    activeValue_->setText(QString::number(active));
    doneValue_->setText(QString::number(done));
    overdueValue_->setText(QString::number(overdue));
}

void MainWindow::refreshTable() {
    const int selectedId = selectedTaskId();
    std::vector<Task> tasks = manager_.getTasks();
    if (sortInput_->currentIndex() == 1) {
        tasks = manager_.sortedByPriority();
    } else if (sortInput_->currentIndex() == 2) {
        tasks = manager_.sortedByDeadline();
    }
    const int selectedFilter = filterInput_->currentIndex();
    const QString needle = searchInput_->text().trimmed();
    table_->setRowCount(0);
    int rowToRestore = -1;
    for (const Task& t : tasks) {
        if (!needle.isEmpty() && !qs(t.getTitle()).contains(needle, Qt::CaseInsensitive)) continue;
        if (selectedFilter == 1 && t.getStatus() == Status::DONE) continue;
        if (selectedFilter == 2 && t.getStatus() != Status::DONE) continue;
        if (selectedFilter == 3 && !t.isOverdue()) continue;

        const int row = table_->rowCount();
        table_->insertRow(row);
        auto* id = new QTableWidgetItem(QString::number(t.getId()));
        id->setData(Qt::UserRole, t.getId());
        auto* title = new QTableWidgetItem(qs(t.getTitle()));
        auto* priority = new QTableWidgetItem;
        auto* status = new QTableWidgetItem;
        auto* deadline = new QTableWidgetItem(qs(t.getDeadline()));

        if (t.getPriority() == Priority::HIGH) {
            priority->setText("● Высокий");
            priority->setForeground(QColor("#FF8F9D"));
        } else if (t.getPriority() == Priority::MEDIUM) {
            priority->setText("● Средний");
            priority->setForeground(QColor("#F3CC7A"));
        } else {
            priority->setText("● Низкий");
            priority->setForeground(QColor("#73DCC0"));
        }

        if (t.getStatus() == Status::DONE) {
            status->setText("✓ Готово");
            status->setForeground(QColor("#73DCC0"));
        } else if (t.isOverdue()) {
            status->setText("! Просрочено");
            status->setForeground(QColor("#FF8F9D"));
        } else if (t.getStatus() == Status::IN_PROGRESS) {
            status->setText("◷ В работе");
            status->setForeground(QColor("#91A5FF"));
        } else {
            status->setText("○ Не начато");
            status->setForeground(QColor("#B3BDD5"));
        }
        title->setToolTip(priority->text() + " · " + status->text() + " · " + deadline->text());
        if (t.isOverdue()) title->setForeground(QColor("#FF8F9D"));
        id->setForeground(QColor("#97A9CF"));
        deadline->setForeground(QColor("#B9C9E8"));
        for (auto* item : {id, title, priority, status, deadline}) {
            item->setFlags(item->flags() & ~Qt::ItemIsEditable);
        }
        table_->setItem(row, 0, id);
        table_->setItem(row, 1, title);
        table_->setItem(row, 2, priority);
        table_->setItem(row, 3, status);
        table_->setItem(row, 4, deadline);
        if (t.getId() == selectedId) rowToRestore = row;
    }
    if (rowToRestore >= 0) table_->selectRow(rowToRestore);
}

void MainWindow::refreshAll() {
    refreshStats();
    refreshTable();
}

int MainWindow::selectedTaskId() const {
    int row = table_->currentRow();
    if (row < 0 || !table_->item(row, 0)) return -1;
    return table_->item(row, 0)->data(Qt::UserRole).toInt();
}

const Task* MainWindow::selectedTask() const {
    int id = selectedTaskId();
    if (id < 0) return nullptr;
    for (const Task& t : manager_.getTasks()) {
        if (t.getId() == id) return &t;
    }
    return nullptr;
}

bool MainWindow::taskEditor(const Task* existing, QString& title,
                            Priority& priority, QString& deadline) {
    QDialog dialog(this);
    dialog.setWindowTitle(existing ? "Редактировать задачу" : "Новая задача");
    dialog.setMinimumWidth(390);
    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;
    auto* titleEdit = new QLineEdit(existing ? qs(existing->getTitle()) : QString());
    titleEdit->setMaxLength(40);
    titleEdit->setPlaceholderText("Например: Подготовить курсовую");
    form->addRow("Название:", titleEdit);
    auto* priorityEdit = new QComboBox;
    priorityEdit->addItems({"Низкий", "Средний", "Высокий"});
    priorityEdit->setCurrentIndex(existing ? static_cast<int>(existing->getPriority()) - 1 : 1);
    form->addRow("Приоритет:", priorityEdit);
    auto* deadlineEdit = new QLineEdit(existing ? qs(existing->getDeadline())
        : QDate::currentDate().addDays(1).toString("yyyy-MM-dd"));
    deadlineEdit->setPlaceholderText("ГГГГ-ММ-ДД");
    form->addRow("Дедлайн:", deadlineEdit);
    layout->addLayout(form);
    auto* tip = new QLabel;
    tip->setWordWrap(true);
    tip->setStyleSheet("color:#8894AF;");
    layout->addWidget(tip);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("Сохранить");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    layout->addWidget(buttons);
    const auto validate = [&]() {
        const auto date = utf8(deadlineEdit->text());
        const bool dateOk = Task::isValidDeadline(date) || (existing && date == existing->getDeadline());
        const bool titleOk = Task::isValidTitle(utf8(titleEdit->text().trimmed()));
        buttons->button(QDialogButtonBox::Ok)->setEnabled(titleOk && dateOk);
        tip->setText(!titleOk ? "Введите название длиной до 40 знаков."
            : !dateOk ? "Введите существующую дату ГГГГ-ММ-ДД, сегодня или позднее."
            : "Срок можно изменить до сохранения.");
    };
    connect(titleEdit, &QLineEdit::textChanged, &dialog, validate);
    connect(deadlineEdit, &QLineEdit::textChanged, &dialog, validate);
    validate();
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return false;

    title = titleEdit->text().trimmed();
    priority = static_cast<Priority>(priorityEdit->currentIndex() + 1);
    deadline = deadlineEdit->text();
    return true;
}

void MainWindow::persistChanges() {
    try {
        database_.saveTasks(manager_.getTasks(), manager_.getNextId());
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка сохранения",
                              "Изменения не удалось записать в SQLite:\n" + QString::fromUtf8(e.what())
                              + "\nПриложение перечитает данные с диска.");
        try {
            TaskManager restored;
            for (const Task& t : database_.loadTasks()) restored.restoreTask(t);
            restored.restoreNextId(database_.loadNextId());
            manager_ = std::move(restored);
        } catch (const std::exception& reloadError) {
            QMessageBox::critical(this, "Ошибка загрузки", QString::fromUtf8(reloadError.what()));
        }
    }
    refreshAll();
}

void MainWindow::createTask() {
    QString title;
    QString deadline;
    Priority priority = Priority::MEDIUM;
    if (!taskEditor(nullptr, title, priority, deadline)) return;
    const int id = manager_.addTask(utf8(title), priority, utf8(deadline));
    if (id < 0) {
        QMessageBox::warning(this, "Ошибка", "Не удалось добавить задачу.");
        return;
    }
    persistChanges();
}

void MainWindow::editTask() {
    const Task* task = selectedTask();
    if (!task) {
        QMessageBox::information(this, "Выберите задачу", "Сначала выделите строку в списке.");
        return;
    }
    const int id = task->getId();
    QString title;
    QString deadline;
    Priority priority = Priority::MEDIUM;
    if (!taskEditor(task, title, priority, deadline)) return;
    if (!manager_.editTitle(id, utf8(title)) ||
        !manager_.editPriority(id, priority) ||
        (task->getDeadline() != utf8(deadline) && !manager_.editDeadline(id, utf8(deadline)))) {
        QMessageBox::warning(this, "Ошибка", "Не удалось изменить задачу.");
        return;
    }
    persistChanges();
}

void MainWindow::deleteTask() {
    const Task* task = selectedTask();
    if (!task) {
        QMessageBox::information(this, "Выберите задачу", "Сначала выделите строку в списке.");
        return;
    }
    int answer = QMessageBox::question(this, "Удалить задачу?",
                                      "Удалить задачу #" + QString::number(task->getId()) +
                                      " «" + qs(task->getTitle()) + "»?");
    if (answer != QMessageBox::Yes) return;
    if (manager_.removeTask(task->getId())) persistChanges();
}

void MainWindow::changeTaskStatus() {
    const Task* task = selectedTask();
    if (!task) {
        QMessageBox::information(this, "Выберите задачу", "Сначала выделите строку в списке.");
        return;
    }
    const int id = task->getId();
    QMenu menu(this);
    QAction* todo = menu.addAction("Не начато (TODO)");
    QAction* progress = menu.addAction("В работе (IN PROGRESS)");
    menu.addAction("Выполнено (DONE)");
    QAction* result = menu.exec(QCursor::pos());
    if (!result) return;
    const Status status = result == todo ? Status::TODO
                       : result == progress ? Status::IN_PROGRESS : Status::DONE;
    if (manager_.changeStatus(id, status)) persistChanges();
}
