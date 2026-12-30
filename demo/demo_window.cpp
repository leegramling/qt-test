#include "demo_window.h"
#include "qt_plan_runner.h"
#include <QAction>
#include <QDebug>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QScopedValueRollback>
#include <QTableWidget>
#include <QUiLoader>
#include <stdexcept>

namespace {
template<class T> T *required(QMainWindow *window, const char *name) {
    auto *object = window->findChild<T *>(QString::fromLatin1(name));
    if (!object) throw std::runtime_error(std::string("Missing UI object: ") + name);
    return object;
}
}

DemoWindow::DemoWindow(QObject *parent) : QObject(parent) {
    QFile file(":/demo/demo.ui");
    if (!file.open(QIODevice::ReadOnly)) throw std::runtime_error("Cannot open embedded demo.ui");
    QUiLoader loader;
    QWidget *loaded = loader.load(&file);
    auto *mainWindow = qobject_cast<QMainWindow *>(loaded);
    if (!mainWindow) { delete loaded; throw std::runtime_error("demo.ui must contain a QMainWindow"); }
    window_.reset(mainWindow);
    auto *table = required<QTableWidget>(mainWindow, "contactsTable");
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    connect(required<QPushButton>(mainWindow, "addContactButton"), &QPushButton::clicked, this, &DemoWindow::addContact);
    connect(required<QPushButton>(mainWindow, "printContactButton"), &QPushButton::clicked, this, &DemoWindow::printContact);
    connect(required<QAction>(mainWindow, "exitAction"), &QAction::triggered, mainWindow, &QMainWindow::close);
    connect(required<QAction>(mainWindow, "runTestAction"), &QAction::triggered, this, &DemoWindow::choosePlan);
}
DemoWindow::~DemoWindow() = default;
QMainWindow *DemoWindow::window() const { return window_.get(); }

void DemoWindow::addContact() {
    auto *w = window_.get();
    const auto name = required<QLineEdit>(w, "nameInput")->text().trimmed();
    const auto email = required<QLineEdit>(w, "emailInput")->text().trimmed();
    const auto address = required<QLineEdit>(w, "addressInput")->text().trimmed();
    const auto city = required<QLineEdit>(w, "cityInput")->text().trimmed();
    auto *status = required<QLabel>(w, "statusLabel");
    if (name.isEmpty()) { status->setText("Name is required."); return; }
    static const QRegularExpression emailPattern(R"(^[^\s@]+@[^\s@]+\.[^\s@]+$)");
    if (!emailPattern.match(email).hasMatch()) { status->setText("Enter a valid email address."); return; }
    if (address.isEmpty()) { status->setText("Address is required."); return; }
    auto *table = required<QTableWidget>(w, "contactsTable");
    const int row = table->rowCount(); table->insertRow(row);
    const QStringList values{name, email, address, city};
    for (int column = 0; column < values.size(); ++column) table->setItem(row, column, new QTableWidgetItem(values[column]));
    table->selectRow(row);
    status->setText("Contact added: " + name);
}
void DemoWindow::printContact() {
    auto *w = window_.get();
    auto *table = required<QTableWidget>(w, "contactsTable");
    auto *status = required<QLabel>(w, "statusLabel");
    const int row = table->currentRow();
    if (row < 0) { status->setText("Select a contact to print."); return; }
    QStringList fields;
    for (int column = 0; column < table->columnCount(); ++column) {
        const auto *item = table->item(row, column);
        fields << (item ? item->text() : QString());
    }
    const auto record = QString("Record: %1 | %2 | %3 | %4").arg(fields[0], fields[1], fields[2], fields[3]);
    qInfo().noquote() << record;
    status->setText(record);
}
QString DemoWindow::runPlan(const QString &path) {
    if (running_) return "A test is already running.";
    QScopedValueRollback<bool> guard(running_, true);
    auto *action = required<QAction>(window_.get(), "runTestAction");
    action->setEnabled(false);
    const auto failure = runQtPlan(*window_, path);
    action->setEnabled(true);
    return failure;
}
void DemoWindow::choosePlan() {
    if (running_) return;
    QString planDirectory = QDir::current().filePath("tests/plans");
    if (!QDir(planDirectory).exists())
        planDirectory = QDir(QCoreApplication::applicationDirPath()).filePath("../tests/plans");
    if (!QDir(planDirectory).exists()) planDirectory = QDir::currentPath();
    const auto path = QFileDialog::getOpenFileName(window_.get(), "Choose a JSON test plan", planDirectory, "JSON files (*.json)");
    if (path.isEmpty()) return;
    const auto failure = runPlan(path);
    if (failure.isEmpty()) QMessageBox::information(window_.get(), "Test passed", "The JSON test plan passed.");
    else QMessageBox::critical(window_.get(), "Test failed", QString("Plan: %1\n\n%2").arg(path, failure));
}
