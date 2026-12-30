import os
from pathlib import Path
import shlex

from behave import given, when, then
import qat


@given('the to-do app is running with an empty list')
def start_app(context):
    executable = Path(os.environ.get('TODO_APP', 'build/todo')).resolve()
    if not executable.is_file():
        raise FileNotFoundError(f'Build the app first; executable not found: {executable}')
    data_file = Path(context.data_dir.name) / 'tasks.json'
    # Keep Qat's registration inside the scenario's temporary directory.
    original_dir = os.getcwd()
    try:
        os.chdir(context.data_dir.name)
        qat.register_application('todo-test', str(executable), shared=False)
        context.app = qat.start_application('todo-test', args='--data-file ' + shlex.quote(str(data_file)))
    finally:
        os.chdir(original_dir)
    qat.wait_for_object({'objectName': 'taskInput'})


@when('I add the task "{task}"')
def add_task(context, task):
    qat.type_in({'objectName': 'taskInput'}, task)
    qat.mouse_click({'objectName': 'addButton'})


@then('the first task is "{task}"')
def check_task(context, task):
    item = qat.wait_for_object({'container': {'objectName': 'taskList'}, 'row': 0})
    assert item.text == task, (item.text, task)
    if os.environ.get("TODO_TEST_PAUSE") == "1":
        input("Task added. Press Enter to continue the test...")


@when('I remove the first task')
def remove_task(context):
    item = qat.wait_for_object({'container': {'objectName': 'taskList'}, 'row': 0})
    qat.mouse_click(item)
    qat.mouse_click({'objectName': 'removeButton'})


@then('the list is empty')
def check_empty(context):
    assert qat.wait_for_property_value({'objectName': 'summaryLabel'}, 'text', '0 remaining · 0 total')
