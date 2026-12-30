#include "qt_plan_runner.h"
#include <QFile>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <QVBoxLayout>

class PlanRunnerTests : public QObject {
    Q_OBJECT
private slots:
    void reportsInvalidActions() {
        QTemporaryDir dir; QVERIFY(dir.isValid());
        QWidget root;
        auto *layout = new QVBoxLayout(&root);
        auto *button = new QPushButton("Button", &root);
        button->setObjectName("button"); layout->addWidget(button);
        auto run = [&](const QByteArray &steps) {
            QFile plan(dir.filePath("plan.json"));
            if (!plan.open(QIODevice::WriteOnly | QIODevice::Truncate)) return QString("file error");
            plan.write("{\"name\":\"check\",\"steps\":[" + steps + "]}"); plan.close();
            return runQtPlan(root, plan.fileName());
        };
        QVERIFY(run(R"({"event":"click","target":"missing"})").contains("step 1 (click): widget not found"));
        QVERIFY(run(R"({"event":"set_text","target":"button","value":"x"})").contains("requires a line edit"));
        button->setEnabled(false);
        QVERIFY(run(R"({"event":"click","target":"button"})").contains("widget disabled"));
        auto *duplicate = new QPushButton("Another", &root);
        duplicate->setObjectName("button"); layout->addWidget(duplicate);
        QVERIFY(run(R"({"event":"assert_exists","target":"button"})").contains("duplicate widget name"));
        QVERIFY(run(R"({"event":"assert_missing","target":"missing"})").isEmpty());
        QVERIFY(run(R"({"event":"wait","milliseconds":-1})").contains("milliseconds must be"));
        QVERIFY(run(R"({"event":"wait","milliseconds":1.5})").contains("milliseconds must be"));
        bool timerFired = false;
        QTimer::singleShot(10, [&timerFired] { timerFired = true; });
        QVERIFY(run(R"({"event":"wait","milliseconds":50})").isEmpty());
        QVERIFY(timerFired);
    }
};
QTEST_MAIN(PlanRunnerTests)
#include "plan_runner_tests.moc"
