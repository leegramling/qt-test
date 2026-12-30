#include "todowindow.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QStandardPaths>
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("TodoExample");
    QCoreApplication::setApplicationName("TodoList");
    QCommandLineParser parser;
    parser.addHelpOption();
    QCommandLineOption dataFile("data-file", "Store tasks in this JSON file.", "path");
    parser.addOption(dataFile); parser.process(app);
    QString path = parser.value(dataFile);
    if (path.isEmpty()) path = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath("tasks.json");
    TodoWindow window(path); window.show();
    return app.exec();
}
