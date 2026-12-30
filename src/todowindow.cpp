#include "todowindow.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QVBoxLayout>

TodoWindow::TodoWindow(const QString &storagePath, QWidget *parent)
    : QMainWindow(parent), storagePath_(storagePath) {
    setWindowTitle("To-do List");
    resize(480, 420);
    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    auto *heading = new QLabel("My to-do list", central);
    auto font = heading->font(); font.setPointSize(font.pointSize() + 6); font.setBold(true); heading->setFont(font);
    layout->addWidget(heading);
    auto *entry = new QHBoxLayout;
    input_ = new QLineEdit(central); input_->setObjectName("taskInput");
    input_->setPlaceholderText("What needs to be done?");
    auto *add = new QPushButton("Add", central); add->setObjectName("addButton");
    entry->addWidget(input_); entry->addWidget(add); layout->addLayout(entry);
    list_ = new QListWidget(central); list_->setObjectName("taskList");
    layout->addWidget(list_);
    auto *footer = new QHBoxLayout;
    summary_ = new QLabel(central); summary_->setObjectName("summaryLabel");
    remove_ = new QPushButton("Remove selected", central); remove_->setObjectName("removeButton");
    footer->addWidget(summary_); footer->addStretch(); footer->addWidget(remove_); layout->addLayout(footer);
    setCentralWidget(central);
    QFile file(storagePath_);
    if (file.exists()) {
        if (!file.open(QIODevice::ReadOnly)) {
            QMessageBox::warning(this, "Could not load tasks", file.errorString());
        } else {
            QJsonParseError error;
            auto doc = QJsonDocument::fromJson(file.readAll(), &error);
            if (error.error != QJsonParseError::NoError || !doc.isArray()) {
                QMessageBox::warning(this, "Could not load tasks", "The task file is invalid. It will not be overwritten until you change the list.");
            } else {
                for (const auto &value : doc.array()) {
                    const auto task = value.toObject();
                    if (task.value("text").isString()) insertTask(task.value("text").toString(), task.value("done").toBool());
                }
            }
        }
    }
    connect(add, &QPushButton::clicked, this, &TodoWindow::addTask);
    connect(input_, &QLineEdit::returnPressed, this, &TodoWindow::addTask);
    connect(remove_, &QPushButton::clicked, this, [this] {
        delete list_->takeItem(list_->currentRow()); saveTasks(); updateSummary();
    });
    connect(list_, &QListWidget::itemChanged, this, [this](QListWidgetItem *) { saveTasks(); updateSummary(); });
    connect(list_, &QListWidget::currentRowChanged, this, [this](int) { updateSummary(); });
    updateSummary();
}
void TodoWindow::insertTask(const QString &text, bool done) {
    auto *item = new QListWidgetItem(text, list_);
    item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
    item->setCheckState(done ? Qt::Checked : Qt::Unchecked);
}
void TodoWindow::addTask() {
    const auto text = input_->text().trimmed();
    if (text.isEmpty()) return;
    insertTask(text, false); input_->clear(); saveTasks(); updateSummary(); input_->setFocus();
}
void TodoWindow::saveTasks() {
    QJsonArray tasks;
    for (int i = 0; i < list_->count(); ++i) {
        auto *item = list_->item(i);
        tasks.append(QJsonObject{{"text", item->text()}, {"done", item->checkState() == Qt::Checked}});
    }
    const QFileInfo info(storagePath_);
    if (!QDir().mkpath(info.absolutePath())) {
        QMessageBox::warning(this, "Could not save tasks", "Could not create the storage directory."); return;
    }
    QSaveFile file(storagePath_);
    if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(tasks).toJson()) < 0 || !file.commit())
        QMessageBox::warning(this, "Could not save tasks", file.errorString());
}
void TodoWindow::updateSummary() {
    int remaining = 0;
    for (int i = 0; i < list_->count(); ++i) if (list_->item(i)->checkState() != Qt::Checked) ++remaining;
    summary_->setText(QString("%1 remaining · %2 total").arg(remaining).arg(list_->count()));
    remove_->setEnabled(list_->currentRow() >= 0);
}
