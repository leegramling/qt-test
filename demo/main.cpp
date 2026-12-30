#include "demo_window.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QMainWindow>
#include <QTextStream>
#include <exception>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("Demo Address Book");
    QCommandLineParser parser; parser.addHelpOption();
    QCommandLineOption plan("test-plan", "Run a JSON plan and exit.", "path");
    parser.addOption(plan); parser.process(app);
    try {
        DemoWindow demo;
        demo.window()->show();
        if (parser.isSet(plan)) {
            const auto failure = demo.runPlan(parser.value(plan));
            if (!failure.isEmpty()) { QTextStream(stderr) << failure << '\n'; return 1; }
            QTextStream(stdout) << "Plan passed: " << parser.value(plan) << '\n'; return 0;
        }
        return app.exec();
    } catch (const std::exception &error) {
        QTextStream(stderr) << "Could not start Demo: " << error.what() << '\n'; return 1;
    }
}
