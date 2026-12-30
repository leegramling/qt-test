import os
from pathlib import Path
import tempfile

import qat


def before_scenario(context, scenario):
    context.data_dir = tempfile.TemporaryDirectory(prefix="todo-qat-")
    context.app = None


def after_scenario(context, scenario):
    try:
        if context.app is not None:
            qat.close_application(context.app)
    finally:
        context.data_dir.cleanup()
