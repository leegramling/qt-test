import unittest
from unittest.mock import Mock, patch

from tools.qat_plan import run_step


class QatPlanTests(unittest.TestCase):
    def test_shared_list_steps(self):
        widget = Mock(count=1, enabled=True)
        item = Mock(text="Buy milk")
        item.data.return_value = 2
        item.setData.return_value = True
        with patch("tools.qat_plan.qat.find_all_objects", return_value=[widget]), \
             patch("tools.qat_plan.qat.wait_for_object_exists", return_value=item):
            run_step({"event": "assert_count", "target": "taskList", "value": 1})
            run_step({"event": "assert_row_text", "target": "taskList", "row": 0, "value": "Buy milk"})
            run_step({"event": "set_row_checked", "target": "taskList", "row": 0, "value": True})
            item.setData.assert_called_once_with(2, 10)
            run_step({"event": "assert_row_checked", "target": "taskList", "row": 0, "value": True})
            run_step({"event": "select_row", "target": "taskList", "row": 0})
            widget.setCurrentRow.assert_called_once_with(0)

    def test_rejects_invalid_steps(self):
        with self.assertRaisesRegex(ValueError, "milliseconds"):
            run_step({"event": "wait", "milliseconds": -1})
        with patch("tools.qat_plan.qat.find_all_objects", return_value=[]):
            with self.assertRaisesRegex(LookupError, "not found"):
                run_step({"event": "click", "target": "missing"})


if __name__ == "__main__":
    unittest.main()
