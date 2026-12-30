# Qt 5 to-do list

A small Qt Widgets app. Add tasks with the button or Return, check them off, and remove the selected task. Tasks are saved automatically as JSON in the platform's application data directory. Pass `--data-file /path/to/tasks.json` to use another file.

## Build and run

Install Qt 5.15, CMake, and a C++17 compiler. On macOS with Homebrew, `brew install qt@5` installs the Qt libraries, including Qt Test. Qt 5 is keg-only, so provide its prefix to CMake:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt@5)" -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/todo
```

If Qt was installed elsewhere, replace the prefix with the Qt 5 installation directory.

## Tests

Run the C++ Qt Test suite:

```sh
ctest --test-dir build --output-on-failure
```

Set up the Python environment and run the Qat/Behave Gherkin scenario:

```sh
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements.txt
.venv/bin/behave
```

To pause after the task is added, run `TODO_TEST_PAUSE=1 .venv/bin/behave --no-capture` and press Enter to continue.

Set `TODO_APP` to the executable path if it is not `build/todo`. The scenario uses a temporary data file, so it does not modify your real tasks. Qat needs a dynamically linked release build and compatible Qt binaries. On Apple Silicon, Qat documents that Qt 5 requires an Intel/Rosetta setup; an ARM Homebrew Qt 5 build may not work with its distributed Qt 5 test libraries. See [Qat's platform requirements](https://qat.readthedocs.io/en/stable/). The optional Qat GUI also requires a Python installation with tkinter.

## JSON UI plans

`todo_plan` runs JSON steps against a fresh to-do window and a temporary task file. The reusable runner is in `tests/qt_plan_runner.cpp`; `tests/todo_plan_main.cpp` supplies the app's window. The example plan is `tests/plans/todo.json`, registered with CTest.

```sh
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
# Run one plan directly (omit QT_QPA_PLATFORM to display the window):
QT_QPA_PLATFORM=offscreen ./build/todo_plan tests/plans/todo.json
```

To watch the test pause after adding and completing a task, run:

```sh
./build/todo_plan tests/plans/todo-watch.json
```

Add `{ "event": "wait", "milliseconds": 3000 }` to any plan to pause for three seconds. Waits process Qt events so the window remains responsive; the duration must be an integer from 0 to 600000 milliseconds. The normal CTest plan has no waits.

Each widget step contains an `event` and a `target` matching its Qt `objectName`. Supported events are `assert_exists`, `assert_missing`, `click`, `pointer_click`, `set_text`, `type_text`, `assert_text`, `set_bool` and `assert_bool`. `click` calls the button's click method; `pointer_click` simulates a mouse click. `set_text` changes a line edit directly; `type_text` sends printable ASCII key events to it (using the step's `value`); use `set_text` for other text. These can produce different Qt signals.

For `QListWidget`, `assert_count` uses `value`; `select_row`, `assert_row_text`, `set_row_checked` and `assert_row_checked` use a zero-based `row` (and, except for `select_row`, a `value`). Rows are positional and can change when tasks are removed. The runner reports the first failing step and rejects missing or duplicate names, wrong widget types and disabled action targets.

This is a subset of the uipanel JSON format: list actions are Qt-specific, `type_text` uses a target and value, and frame timing, screenshots, and stable item IDs are not yet supported. It processes pending Qt events between steps. Headless execution does not validate native window behavior or whether the UI is visible on screen.
