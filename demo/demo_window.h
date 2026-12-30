#pragma once
#include <QObject>
#include <memory>
class QMainWindow;
class QString;

class DemoWindow : public QObject {
    Q_OBJECT
public:
    explicit DemoWindow(QObject *parent = nullptr);
    ~DemoWindow();
    QMainWindow *window() const;
    QString runPlan(const QString &path);
private:
    void addContact();
    void printContact();
    void choosePlan();
    std::unique_ptr<QMainWindow> window_;
    bool running_ = false;
};
