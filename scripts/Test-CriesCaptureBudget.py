"""Offline watchdog boundary checks: no processes, UI or emulator are touched."""
import ast
from pathlib import Path
import unittest

SCRIPT = Path(r'D:\Cries.prj\scripts\Capture-CriesGuiTraceWatch09.py')
tree = ast.parse(SCRIPT.read_text(encoding='utf-8-sig'))
assignment = next(n for n in ast.walk(tree) if isinstance(n, ast.Assign)
                  and any(isinstance(t, ast.Name) and t.id == 'reason' for t in n.targets))
reason_code = compile(ast.Expression(assignment.value), str(SCRIPT), 'eval')

class Run:
    def __truediv__(self, name):
        return self
    def exists(self):
        return self.stop

class Clock:
    def monotonic(self):
        return self.now

def reason(now, bound_at=None, size=0, stop=False):
    run, clock = Run(), Clock()
    run.stop, clock.now = stop, now
    return eval(reason_code, {'RUN': run, 'time': clock, 'size': size,
                             'state': {'bytesLimit': 4 * 1024**3},
                             'armed_at': 0, 'player_started_at': bound_at})

class BudgetTests(unittest.TestCase):
    def test_preparation_does_not_consume_player_budget(self):
        self.assertIsNone(reason(300, bound_at=120))
    def test_full_player_window_available_after_slow_preparation(self):
        self.assertIsNone(reason(419.99, bound_at=120))
        self.assertEqual(reason(420, bound_at=120), 'time-limit')
    def test_no_player_has_separate_preparation_deadline(self):
        self.assertIsNone(reason(179.99))
        self.assertEqual(reason(180), 'prepare-timeout')
    def test_zero_timestamp_is_not_treated_as_unbound(self):
        self.assertEqual(reason(300, bound_at=0), 'time-limit')
    def test_volume_guard_still_stops_before_time_limit(self):
        self.assertEqual(reason(121, bound_at=120, size=4*1024**3), 'size-limit')
    def test_stop_request_remains_first_priority(self):
        self.assertEqual(reason(500, bound_at=120, size=4*1024**3, stop=True), 'stop-request')

if __name__ == '__main__':
    unittest.main()
