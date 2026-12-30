#pragma once
#include <QMainWindow>
#include <QString>
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QLabel;
class QPushButton;

class TodoWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit TodoWindow(const QString &storagePath, QWidget *parent = nullptr);
private:
    void addTask();
    void saveTasks();
    void updateSummary();
    void insertTask(const QString &text, bool done);
    QString storagePath_;
    QLineEdit *input_;
    QListWidget *list_;
    QLabel *summary_;
    QPushButton *remove_;
};
