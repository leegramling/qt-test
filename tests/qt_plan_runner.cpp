#include "qt_plan_runner.h"
#include <QAbstractButton>
#include <QApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QTest>
#include <QTableWidget>
#include <QWidget>

namespace {
QString fail(const QString &message) { return message; }

QString execute(QWidget &root, const QJsonObject &step) {
    const auto event = step.value("event").toString();
    if (event.isEmpty()) return fail("missing event");
    if (event == "wait") {
        const auto duration = step.value("milliseconds");
        if (!duration.isDouble() || duration.toDouble() < 0 ||
            duration.toDouble() > 600000 || duration.toDouble() != duration.toInt(-1))
            return fail("milliseconds must be an integer between 0 and 600000");
        QTest::qWait(duration.toInt());
        return {};
    }
    const auto target = step.value("target").toString();
    if (target.isEmpty()) return fail("missing target");
    auto matches = root.findChildren<QWidget *>(target, Qt::FindChildrenRecursively);
    if (root.objectName() == target) matches.prepend(&root);
    if (matches.size() > 1) return fail("duplicate widget name: " + target);
    if (event == "assert_missing") return matches.isEmpty() ? QString() : fail("widget exists: " + target);
    if (matches.isEmpty()) return fail("widget not found: " + target);
    QWidget *widget = matches.first();
    if (event == "assert_exists") return {};
    if (event == "click" || event == "pointer_click") {
        auto *button = qobject_cast<QAbstractButton *>(widget);
        if (!button) return fail(event + " requires a button: " + target);
        if (!button->isEnabled()) return fail("widget disabled: " + target);
        if (event == "click") button->click();
        else {
            if (!button->isVisible()) return fail("widget not visible: " + target);
            QTest::mouseClick(button, Qt::LeftButton);
        }
        return {};
    }
    if (event == "set_text" || event == "type_text") {
        auto *edit = qobject_cast<QLineEdit *>(widget);
        if (!edit) return fail(event + " requires a line edit: " + target);
        if (!edit->isEnabled() || edit->isReadOnly()) return fail("widget is not editable: " + target);
        if (!step.value("value").isString()) return fail("value must be a string");
        const auto value = step.value("value").toString();
        if (event == "set_text") edit->setText(value);
        else {
            for (const QChar character : value)
                if (character.unicode() < 32 || character.unicode() > 126)
                    return fail("type_text supports printable ASCII only; use set_text for other text");
            edit->setFocus(); QTest::keyClicks(edit, value);
        }
        return {};
    }
    if (event == "set_bool" || event == "assert_bool") {
        auto *button = qobject_cast<QAbstractButton *>(widget);
        if (!button || !button->isCheckable()) return fail(event + " requires a checkable button: " + target);
        if (!step.value("value").isBool()) return fail("value must be a boolean");
        const bool value = step.value("value").toBool();
        if (event == "set_bool") {
            if (!button->isEnabled()) return fail("widget disabled: " + target);
            button->setChecked(value);
        } else if (button->isChecked() != value) return fail("boolean does not match: " + target);
        return {};
    }
    if (event == "assert_text") {
        if (!step.value("value").isString()) return fail("value must be a string");
        QString actual;
        if (auto *edit = qobject_cast<QLineEdit *>(widget)) actual = edit->text();
        else if (auto *label = qobject_cast<QLabel *>(widget)) actual = label->text();
        else if (auto *button = qobject_cast<QAbstractButton *>(widget)) actual = button->text();
        else return fail("assert_text requires a label, button, or line edit: " + target);
        const auto expected = step.value("value").toString();
        return actual == expected ? QString() : fail(QString("text mismatch on %1: expected '%2', got '%3'").arg(target, expected, actual));
    }
    if ((event == "select_row" || event == "assert_row_text" || event == "assert_count") && qobject_cast<QTableWidget *>(widget)) {
        auto *table = qobject_cast<QTableWidget *>(widget);
        if (event == "assert_count") {
            const auto value = step.value("value");
            if (!value.isDouble() || value.toDouble() < 0 || value.toDouble() != value.toInt(-1)) return fail("count must be a nonnegative integer");
            return table->rowCount() == value.toInt() ? QString() : fail(QString("count mismatch on %1: expected %2, got %3").arg(target).arg(value.toInt()).arg(table->rowCount()));
        }
        const auto rowValue = step.value("row");
        if (!rowValue.isDouble() || rowValue.toDouble() < 0 || rowValue.toDouble() != rowValue.toInt(-1)) return fail("row must be a nonnegative integer");
        const int row = rowValue.toInt();
        if (row >= table->rowCount()) return fail(QString("row %1 does not exist in %2").arg(row).arg(target));
        if (event == "select_row") {
            if (!table->isEnabled() || table->selectionMode() == QAbstractItemView::NoSelection) return fail("table is not selectable: " + target);
            table->selectRow(row);
            return {};
        }
        const auto columnValue = step.value("column");
        if (!columnValue.isDouble() || columnValue.toDouble() < 0 || columnValue.toDouble() != columnValue.toInt(-1)) return fail("column must be a nonnegative integer");
        const int column = columnValue.toInt();
        if (column >= table->columnCount() || !table->item(row, column)) return fail("table cell does not exist: " + target);
        if (!step.value("value").isString()) return fail("value must be a string");
        const auto expected = step.value("value").toString();
        const auto actual = table->item(row, column)->text();
        return actual == expected ? QString() : fail(QString("cell text mismatch: expected '%1', got '%2'").arg(expected, actual));
    }
    if (event == "select_row" || event == "assert_row_text" || event == "assert_count" || event == "set_row_checked" || event == "assert_row_checked") {
        auto *list = qobject_cast<QListWidget *>(widget);
        if (!list) return fail(event + " requires a list widget: " + target);
        if (event == "assert_count") {
            const auto v = step.value("value");
            if (!v.isDouble() || v.toDouble() < 0 || v.toDouble() != v.toInt(-1)) return fail("count must be a nonnegative integer");
            return list->count() == v.toInt() ? QString() : fail(QString("count mismatch on %1: expected %2, got %3").arg(target).arg(v.toInt()).arg(list->count()));
        }
        const auto rowValue = step.value("row");
        if (!rowValue.isDouble() || rowValue.toDouble() < 0 || rowValue.toDouble() != rowValue.toInt(-1)) return fail("row must be a nonnegative integer");
        const int row = rowValue.toInt();
        auto *item = list->item(row);
        if (!item) return fail(QString("row %1 does not exist in %2").arg(row).arg(target));
        if (event == "select_row") {
            if (!list->isEnabled() || !(item->flags() & Qt::ItemIsEnabled) || !(item->flags() & Qt::ItemIsSelectable)) return fail("row is not selectable: " + target);
            list->setCurrentRow(row); return {};
        }
        if (event == "assert_row_text") {
            if (!step.value("value").isString()) return fail("value must be a string");
            const auto expected = step.value("value").toString();
            return item->text() == expected ? QString() : fail(QString("row text mismatch: expected '%1', got '%2'").arg(expected, item->text()));
        }
        if (!step.value("value").isBool()) return fail("value must be a boolean");
        if (!(item->flags() & Qt::ItemIsUserCheckable)) return fail("row is not checkable: " + target);
        const bool checked = step.value("value").toBool();
        if (event == "set_row_checked") {
            if (!list->isEnabled() || !(item->flags() & Qt::ItemIsEnabled)) return fail("row is disabled: " + target);
            item->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
        } else if ((item->checkState() == Qt::Checked) != checked) return fail("row check state does not match: " + target);
        return {};
    }
    return fail("unsupported event: " + event);
}
}

QString runQtPlan(QWidget &root, const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return "cannot open plan: " + file.errorString();
    QJsonParseError error;
    const auto doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError) return "invalid JSON: " + error.errorString();
    if (!doc.isObject()) return "plan must be an object";
    const auto plan = doc.object();
    if (!plan.value("name").isString() || plan.value("name").toString().isEmpty()) return "plan requires a nonempty 'name' field (choose a JSON test plan, not an application configuration)";
    if (!plan.value("steps").isArray()) return "plan requires a steps array";
    const auto steps = plan.value("steps").toArray();
    for (int i = 0; i < steps.size(); ++i) {
        if (!steps.at(i).isObject()) return QString("%1: step %2: step must be an object").arg(plan.value("name").toString()).arg(i + 1);
        const auto step = steps.at(i).toObject();
        const auto failure = execute(root, step);
        if (!failure.isEmpty()) return QString("%1: step %2 (%3): %4").arg(plan.value("name").toString()).arg(i + 1).arg(step.value("event").toString(), failure);
        QCoreApplication::processEvents();
    }
    return {};
}
