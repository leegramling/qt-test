#include "qt_plan_runner.h"
#include "todowindow.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QTextStream>
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QTextStream err(stderr);
    if (argc != 2) { err << "Usage: todo_plan <plan.json>\n"; return 2; }
    QTemporaryDir dir;
    if (!dir.isValid()) { err << "Cannot create temporary task storage\n"; return 2; }
    TodoWindow window(dir.filePath("tasks.json"));
    window.show();
    const auto failure = runQtPlan(window, QString::fromLocal8Bit(argv[1]));
    if (!failure.isEmpty()) { err << failure << '\n'; return 1; }
    QTextStream(stdout) << "Plan passed: " << argv[1] << '\n';
    return 0;
}
