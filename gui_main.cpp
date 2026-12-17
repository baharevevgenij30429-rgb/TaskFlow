#include "MainWindow.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QCommandLineParser>
#include <QFont>
#include <QLockFile>
#include <QMessageBox>
#include <QStandardPaths>
#include <QString>

#include <exception>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("TaskManagerCoursework");
    QCoreApplication::setApplicationName("TaskFlow");
    app.setFont(QFont("Segoe UI", 10));

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({QStringList{"d", "database"}, "Путь к рабочей копии базы.", "файл"});
    parser.process(app);
    QString databasePath;
    if (parser.isSet("database")) {
        databasePath = QFileInfo(parser.value("database")).absoluteFilePath();
    } else {
        const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if (folder.isEmpty() || !QDir().mkpath(folder)) {
            QMessageBox::critical(nullptr, "Ошибка", "Не удалось создать папку для базы данных.");
            return 1;
        }
        databasePath = QDir(folder).filePath("tasks.db");
    }
    QLockFile lock(databasePath + ".lock");
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) {
        QMessageBox::critical(nullptr, "TaskFlow", "Не удалось заблокировать базу. Закройте другую копию приложения и проверьте права на папку.");
        return 1;
    }
    try {
        MainWindow window(databasePath.toUtf8().toStdString());
        window.show();
        return app.exec();
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr, "Ошибка базы данных",
                              QString::fromUtf8(e.what()));
        return 1;
    }
}
