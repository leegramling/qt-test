#include "todowindow.h"
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
class TodoTests : public QObject {
    Q_OBJECT
private slots:
    void addCompletePersistAndRemove() {
        QTemporaryDir dir; QVERIFY(dir.isValid());
        const auto path = dir.filePath("tasks.json");
        {
            TodoWindow window(path); window.show();
            auto *input = window.findChild<QLineEdit *>("taskInput");
            auto *list = window.findChild<QListWidget *>("taskList");
            auto *add = window.findChild<QPushButton *>("addButton");
            QVERIFY(input && list && add);
            QTest::keyClicks(input, "Buy milk"); QTest::mouseClick(add, Qt::LeftButton);
            QCOMPARE(list->count(), 1); QCOMPARE(list->item(0)->text(), QString("Buy milk"));
            list->item(0)->setCheckState(Qt::Checked);
            QCOMPARE(window.findChild<QLabel *>("summaryLabel")->text(), QString::fromUtf8("0 remaining · 1 total"));
        }
        {
            TodoWindow window(path); window.show();
            auto *list = window.findChild<QListWidget *>("taskList");
            QCOMPARE(list->count(), 1); QCOMPARE(list->item(0)->checkState(), Qt::Checked);
            list->setCurrentRow(0);
            QTest::mouseClick(window.findChild<QPushButton *>("removeButton"), Qt::LeftButton);
            QCOMPARE(list->count(), 0);
        }
        TodoWindow window(path);
        QCOMPARE(window.findChild<QListWidget *>("taskList")->count(), 0);
    }
};
QTEST_MAIN(TodoTests)
#include "todo_tests.moc"
