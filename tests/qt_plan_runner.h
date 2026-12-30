#pragma once
#include <QString>
class QWidget;

// Runs a plan against a caller-owned widget tree. Returns an empty string on success.
QString runQtPlan(QWidget &root, const QString &path);
