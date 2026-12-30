#!/usr/bin/env python3
"""Run a JSON Qt UI plan against the to-do app using Qat."""
import argparse
import json
import os
from pathlib import Path
import shlex
import sys
import tempfile
import time

import qat

CHECK_STATE_ROLE = 10


def require_value(step, expected):
    value = step.get("value")
    if type(value) is not expected:
        raise ValueError(f"value must be {expected.__name__}")
    return value


def run_step(step):
    if not isinstance(step, dict):
        raise ValueError("step must be an object")
    event = step.get("event")
    if not isinstance(event, str) or not event:
        raise ValueError("missing event")
    if event == "wait":
        delay = step.get("milliseconds")
        if type(delay) is not int or not 0 <= delay <= 600000:
            raise ValueError("milliseconds must be an integer between 0 and 600000")
        time.sleep(delay / 1000)
        return
    target = step.get("target")
    if not isinstance(target, str) or not target:
        raise ValueError("missing target")
    definition = {"objectName": target}
    matches = qat.find_all_objects(definition)
    if len(matches) > 1:
        raise ValueError(f"duplicate widget name: {target}")
    if event == "assert_missing":
        if matches:
            raise AssertionError(f"widget exists: {target}")
        return
    if not matches:
        raise LookupError(f"widget not found: {target}")
    widget = matches[0]
    if event == "assert_exists":
        return
    if event in ("click", "pointer_click"):
        if not widget.enabled:
            raise ValueError(f"widget disabled: {target}")
        if event == "click":
            widget.click()
        else:
            qat.mouse_click(widget, check=True)
    elif event in ("set_text", "type_text"):
        value = require_value(step, str)
        if not widget.enabled or widget.readOnly:
            raise ValueError(f"widget is not editable: {target}")
        if event == "set_text":
            widget.text = value
        else:
            if any(ord(c) < 32 or ord(c) > 126 for c in value):
                raise ValueError("type_text supports printable ASCII only")
            qat.type_in(widget, value)
    elif event == "assert_text":
        expected = require_value(step, str)
        actual = widget.text
        if actual != expected:
            raise AssertionError(f"text mismatch on {target}: expected {expected!r}, got {actual!r}")
    elif event in ("set_bool", "assert_bool"):
        expected = require_value(step, bool)
        if not widget.checkable:
            raise ValueError(f"widget is not checkable: {target}")
        if event == "set_bool":
            if not widget.enabled:
                raise ValueError(f"widget disabled: {target}")
            widget.checked = expected
        elif widget.checked != expected:
            raise AssertionError(f"boolean does not match: {target}")
    elif event in ("assert_count", "select_row", "assert_row_text", "set_row_checked", "assert_row_checked"):
        count = widget.count
        if event == "assert_count":
            expected = require_value(step, int)
            if expected < 0:
                raise ValueError("count must be a nonnegative integer")
            if count != expected:
                raise AssertionError(f"count mismatch on {target}: expected {expected}, got {count}")
            return
        row = step.get("row")
        if type(row) is not int or row < 0:
            raise ValueError("row must be a nonnegative integer")
        if row >= count:
            raise LookupError(f"row {row} does not exist in {target}")
        item = qat.wait_for_object_exists({"container": definition, "row": row})
        if event == "select_row":
            if not widget.enabled:
                raise ValueError(f"widget disabled: {target}")
            widget.setCurrentRow(row)
        elif event == "assert_row_text":
            expected = require_value(step, str)
            if item.text != expected:
                raise AssertionError(f"row text mismatch: expected {expected!r}, got {item.text!r}")
        else:
            expected = require_value(step, bool)
            if event == "set_row_checked":
                if not widget.enabled:
                    raise ValueError(f"widget disabled: {target}")
                if not item.setData(2 if expected else 0, CHECK_STATE_ROLE):
                    raise ValueError(f"row check state rejected: {target}")
            elif (item.data(CHECK_STATE_ROLE) == 2) != expected:
                raise AssertionError(f"row check state does not match: {target}")
    else:
        raise ValueError(f"unsupported event: {event}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("plan", type=Path, help="JSON plan")
    parser.add_argument("--app", type=Path, default=Path(os.environ.get("TODO_APP", "build/todo")), help="to-do executable")
    args = parser.parse_args()
    try:
        plan = json.loads(args.plan.read_text(encoding="utf-8"))
        if not isinstance(plan, dict) or not isinstance(plan.get("name"), str) or not plan["name"]:
            raise ValueError("plan requires a name")
        if not isinstance(plan.get("steps"), list):
            raise ValueError("plan requires a steps array")
        executable = args.app.resolve()
        if not executable.is_file():
            raise FileNotFoundError(f"Build the app first: {executable}")
        with tempfile.TemporaryDirectory(prefix="todo-qat-plan-") as temporary:
            original_dir = os.getcwd()
            app = None
            try:
                os.chdir(temporary)
                qat.register_application("todo-plan", str(executable), shared=False)
                app = qat.start_application("todo-plan", args="--data-file " + shlex.quote(str(Path(temporary) / "tasks.json")))
                qat.wait_for_object_exists({"objectName": "taskList"})
                for index, step in enumerate(plan["steps"], 1):
                    try:
                        run_step(step)
                    except Exception as error:
                        event = step.get("event", "?") if isinstance(step, dict) else "?"
                        raise RuntimeError(f"{plan['name']}: step {index} ({event}): {error}") from error
            finally:
                os.chdir(original_dir)
                if app is not None:
                    qat.close_application(app)
        print(f"Plan passed: {plan['name']}")
        return 0
    except (OSError, ValueError, RuntimeError) as error:
        print(error, file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
