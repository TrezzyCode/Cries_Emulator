import copy
import csv
import importlib.util
import json
import tempfile
import unittest
from pathlib import Path

spec = importlib.util.spec_from_file_location('trim_ab', Path(__file__).with_name('Analyze-CriesTrimAB.py'))
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class TrimComparisonTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.folder = Path(self.temp.name)
        self.capture = dict(status='captured', configStable=True, build='owned', nativePid=77, controllerPid=88, qpcFrequency=1000)
        self.phases = dict(status='phases-completed', protectedPreserved=True, **{k: self.capture[k] for k in ('build', 'nativePid', 'controllerPid', 'qpcFrequency')}, phases=[])
        self.rows = []
        for i, (name, on) in enumerate(zip(('OFF-1', 'ON-1', 'ON-2', 'OFF-2'), (False, True, True, False))):
            start = 10000+i*12000
            trim = dict(valid=1, unsafe=0, invalidations=i, captured=start-2000, zeroed=0)
            end = dict(trim, zeroed=100)
            self.phases['phases'].append(dict(name=name, filtered=on, foregroundVerified=True, startQpc=start, endQpc=start+8000,
                                              startTick=start, endTick=start+8000, captureLease=0, trimDeadline=start+10000 if on else 0,
                                              startTrim=trim, endTrim=end))
            for t in range(start, start+8000, 8 if on else 10):
                self.rows.append(['HD-Player.exe', 77, '0x1', 'Other', 'GDI', t])

    def run_analysis(self):
        for name, value in (('capture.json', self.capture), ('phases.json', self.phases)):
            (self.folder/name).write_text(json.dumps(value), encoding='utf-8')
        with (self.folder/'frames.csv').open('w', newline='') as stream:
            writer = csv.writer(stream)
            writer.writerow(('Application', 'ProcessID', 'SwapChainAddress', 'PresentRuntime', 'PresentMode', 'TimeInQPC'))
            writer.writerows(self.rows)
        return module.analyze(self.folder)

    def test_counterbalanced_known_difference(self):
        result = self.run_analysis()
        self.assertEqual(len(result['streams']), 1)
        self.assertEqual([c['meanReductionPct'] for c in result['streams'][0]['comparisons']], [20, 20])

    def test_stalls_and_duplicates_are_retained(self):
        self.rows = [r for r in self.rows if not 12000 < r[-1] < 12500]
        self.rows.append(['HD-Player.exe', 77, '0x1', 'Other', 'GDI', 13000])
        self.rows.sort(key=lambda r: r[-1])
        window = self.run_analysis()['streams'][0]['windows'][0]
        self.assertEqual(window['intervalMs']['max'], 500)
        self.assertEqual(window['zeroIntervals'], 1)

    def test_streams_are_not_merged(self):
        second = copy.deepcopy(self.rows)
        for row in second:
            row[2] = '0x2'
        self.rows.extend(second)
        self.assertEqual(len(self.run_analysis()['streams']), 2)

    def test_clock_process_readback_expiry_and_unstable_input_refused(self):
        original = copy.deepcopy(self.phases)
        for change in ('clock', 'process', 'readback', 'expiry', 'counter', 'captured', 'overlap', 'foreground', 'protected'):
            self.phases = copy.deepcopy(original)
            on = self.phases['phases'][1]
            if change == 'clock': self.phases['qpcFrequency'] += 1
            elif change == 'process': self.phases['nativePid'] = 99
            elif change == 'readback': on['captureLease'] = 1
            elif change == 'expiry': on['trimDeadline'] = on['endTick']
            elif change == 'counter': on['endTrim']['invalidations'] += 1
            elif change == 'captured': on['endTrim']['captured'] += 1
            elif change == 'overlap': on['startQpc'] = original['phases'][0]['endQpc']-1
            elif change == 'foreground': on['foregroundVerified'] = False
            else: self.phases['protectedPreserved'] = False
            with self.subTest(change=change), self.assertRaises(ValueError): self.run_analysis()

    def test_missing_frames_and_wrong_schema_refused(self):
        self.rows = [r for r in self.rows if r[-1] < 20000]
        with self.assertRaises(ValueError): self.run_analysis()

    def test_non_monotonic_refused(self):
        self.rows[5], self.rows[6] = self.rows[6], self.rows[5]
        with self.assertRaises(ValueError): self.run_analysis()

    def test_relative_clock_schema_refused(self):
        self.run_analysis()
        path = self.folder/'frames.csv'
        path.write_text(path.read_text().replace('TimeInQPC', 'TimeInMs'))
        with self.assertRaises(ValueError): module.analyze(self.folder)

    def test_classic_v1_qpc_schema(self):
        expected = self.run_analysis()
        path = self.folder/'frames.csv'
        path.write_text(path.read_text().replace('PresentRuntime', 'Runtime').replace('TimeInQPC', 'QPCTime'))
        self.assertEqual(module.analyze(self.folder), expected)


if __name__ == '__main__':
    unittest.main()
