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

## JSON UI plans with Qt Test and Qat

A JSON plan describes actions and checks by widget name. The same plan can be run by two different test implementations:

- **Qt Test:** [`qt_plan_runner.cpp`](tests/qt_plan_runner.cpp) runs steps inside a C++ test process using Qt Test. [`todo_plan_main.cpp`](tests/todo_plan_main.cpp) creates the to-do window and passes it to the reusable runner.
- **Qat:** [`qat_plan.py`](tools/qat_plan.py) reads the plan in Python and uses Qat to control a separate running instance of the app. Behave is not required to run a JSON plan.

Both runners use a temporary task file, so they do not change your saved to-do list. Widget targets such as `taskInput` and `addButton` refer to the `objectName` values assigned in [`todowindow.cpp`](src/todowindow.cpp).

### Example JSON plan

This is [`tests/plans/todo.json`](tests/plans/todo.json). It adds a task, checks it, marks it complete, and removes it:

```json
{
  "name": "add-complete-remove",
  "steps": [
    { "event": "assert_count", "target": "taskList", "value": 0 },
    { "event": "set_text", "target": "taskInput", "value": "Buy milk" },
    { "event": "click", "target": "addButton" },
    { "event": "assert_count", "target": "taskList", "value": 1 },
    { "event": "assert_row_text", "target": "taskList", "row": 0, "value": "Buy milk" },
    { "event": "set_row_checked", "target": "taskList", "row": 0, "value": true },
    { "event": "assert_row_checked", "target": "taskList", "row": 0, "value": true },
    { "event": "assert_text", "target": "summaryLabel", "value": "0 remaining · 1 total" },
    { "event": "select_row", "target": "taskList", "row": 0 },
    { "event": "pointer_click", "target": "removeButton" },
    { "event": "assert_count", "target": "taskList", "value": 0 }
  ]
}
```

List rows use zero-based positions. A position can change when tasks are removed; stable task IDs are not currently supported. The runner stops at the first failed step and reports its number.

### Run with Qt Test

Build first, then run the plan directly:

```sh
cmake --build build
./build/todo_plan tests/plans/todo.json
```

For a headless run, use Qt's offscreen platform plugin:

```sh
QT_QPA_PLATFORM=offscreen ./build/todo_plan tests/plans/todo.json
```

The plan is also registered as `todo_json_plan` in CTest. Run it, or run all the C++ tests, with:

```sh
QT_QPA_PLATFORM=offscreen ctest --test-dir build -R '^todo_json_plan$' --output-on-failure
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

This path needs Qt Widgets and Qt Test; it does not need Python, Behave, or Qat. The Qt Test runner and its error handling are covered by [`plan_runner_tests.cpp`](tests/plan_runner_tests.cpp).

### Run with Qat

Create the Python environment and install [`requirements.txt`](requirements.txt), as shown in the Tests section. Then use the same JSON file:

```sh
.venv/bin/python tools/qat_plan.py tests/plans/todo.json
```

To use an executable at another path, pass `--app /path/to/todo`. The adapter creates a temporary Qat registration and shuts down the app after the run. Qat requires compatible server binaries: on Apple Silicon, its packaged Qt 5 server is Intel-only. Our local setup uses Qat 1.9.0 server and plugins built for ARM64 from Qat's source; recreating the virtual environment or reinstalling Qat will replace those local libraries. See [Qat's platform requirements](https://qat.readthedocs.io/en/stable/).

The Qat adapter has Python unit tests with mocked Qat calls, but its full JSON-plan run has not yet been verified end to end in this environment. Qt Test and Qat use different APIs for actions and can differ in widget type errors and input behavior. Headless Qat execution is not yet verified.

### Watch a test and add waits

[`todo-watch.json`](tests/plans/todo-watch.json) uses the same actions and pauses after adding and completing a task. Run it with either backend:

```sh
./build/todo_plan tests/plans/todo-watch.json
.venv/bin/python tools/qat_plan.py tests/plans/todo-watch.json
```

To add a pause to a plan, insert a step such as:

```json
{ "event": "wait", "milliseconds": 3000 }
```

The duration must be an integer from 0 to 600000 milliseconds. The normal CTest plan has no waits. Qt Test processes Qt events during a wait; Qat waits in the Python runner while the app continues running.

### Supported steps

For widgets, the runners support `assert_exists`, `assert_missing`, `click`, `pointer_click`, `set_text`, `type_text`, `assert_text`, `set_bool` and `assert_bool`. `click` calls the button's click method; `pointer_click` simulates a mouse click. `set_text` changes a line edit directly; `type_text` sends printable ASCII key events using the step's `value`. Use `set_text` for other text. These actions can produce different Qt signals.

For `QListWidget`, `assert_count` uses `value`; `select_row`, `assert_row_text`, `set_row_checked` and `assert_row_checked` use a zero-based `row` and, except for `select_row`, a `value`. The runners reject missing or duplicate names and disabled action targets. Their checks for incompatible widget types differ.

This is a subset of the uipanel JSON format: list actions are Qt-specific, `type_text` uses a target and value, and frame timing and screenshots are not supported. The Qt Test runner processes pending Qt events between steps. An offscreen run does not validate native window behavior or whether the UI is visible on screen.

## Demo address book: a runtime-loaded Qt Designer UI

The separate **Demo** app loads [`demo/demo.ui`](demo/demo.ui) at runtime using `QUiLoader`. The UI file is embedded in the executable as a Qt resource; it can also be opened in Qt Designer. Its widgets, layouts, menus and actions have unique object names that are visible to Qat and the JSON runner. Build and launch it with:

```sh
cmake --build build
./build/demo
```

Enter a name, email and address, optionally add a city, and click **Add contact**. The app reports validation errors in the window. Select a table row and click **Print selected record** to write it to the terminal and display it in the window. Contacts live in memory for the current session.

Use **File → Exit** to close the app. **Debug → Run test…** opens a file chooser for a JSON plan, executes it against the currently open window, and reports success or the failing step in a dialog. Select [`tests/plans/demo-watch.json`](tests/plans/demo-watch.json) to see the test's pauses, or [`tests/plans/demo.json`](tests/plans/demo.json) for a fast run. Start with a fresh Demo window: the example checks that the contacts table is empty before adding a record. The test changes the live window and adds its example contact.

The plan checks missing name, invalid email and missing address, fills the fields, adds the contact, checks all table cells and clicks **Print selected record**. `assert_count` and `select_row` support `QTableWidget`; for `assert_row_text`, specify both zero-based `row` and `column`. For automated, noninteractive execution, use:

```sh
QT_QPA_PLATFORM=offscreen ./build/demo --test-plan tests/plans/demo.json
QT_QPA_PLATFORM=offscreen ctest --test-dir build -R '^demo_json_plan$' --output-on-failure
```

The Demo JSON plan currently uses the C++ Qt Test runner; table-specific actions have not been added to the Qat adapter. `Qt5::UiTools` and `Qt5::Test` are required to build Demo. The UI is embedded at build time, so rebuild after editing the `.ui` file.
