import copy
import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

spec = importlib.util.spec_from_file_location('material_samples', Path(__file__).with_name('Analyze-CriesMaterialSamples.py'))
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class MaterialTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.path = Path(self.temp.name)/'events.jsonl'
        self.sample = dict(schema=1, type=0, reason=0, program=5, texture=21, unit=3, mode=4, indexed=True,
                           deadline=12600, shareGroup=1, programGeneration=3, linkGeneration=4,
                           eligible=100, probes=1, randomHits=1, rateLimited=0)
        self.row = dict(kind=12, pid=7, context=2, vertex='a'*64, fragment='b'*64, materialSample=self.sample)
        self.final = copy.deepcopy(self.row)
        self.final['context'] = 0
        self.final['materialSample'].update(type=1, reason=2, program=0, texture=0, unit=0xffffffff,
                                           mode=0, indexed=False, shareGroup=0, programGeneration=0, linkGeneration=0,
                                           eligible=200)

    def run_rows(self, *rows):
        self.path.write_text(''.join(json.dumps(r)+'\n' for r in rows), encoding='utf-8')
        return module.analyze(self.path)

    def test_valid_conservative(self):
        report = self.run_rows(self.row, self.final)
        self.assertEqual(report['validBindingObservations'], 1)
        self.assertFalse(report['entries'][0]['filterPermitted'])
        self.assertFalse(report['entries'][0]['resourceGenerationKnown'])
        self.assertEqual(report['gameDrawsSkipped'], 0)

    def test_missing_completion(self):
        with self.assertRaises(ValueError): self.run_rows(self.row)

    def test_lost_sample(self):
        self.final['materialSample'].update(probes=2, randomHits=2)
        with self.assertRaises(ValueError): self.run_rows(self.row, self.final)

    def test_malformed_binding(self):
        self.sample['texture'] = 0
        with self.assertRaises(ValueError): self.run_rows(self.row, self.final)

    def test_clock_failure(self):
        self.final['materialSample']['reason'] = 4
        with self.assertRaises(ValueError): self.run_rows(self.row, self.final)

    def test_unknown_binding_retained(self):
        self.sample.update(reason=4, texture=0, unit=0xffffffff)
        report = self.run_rows(self.row, self.final)
        self.assertEqual(report['entries'], [])
        self.assertEqual(report['failuresByReason'], {4: 1})

    def test_boolean_counter(self):
        self.sample['eligible'] = True
        with self.assertRaises(ValueError): self.run_rows(self.row, self.final)

    def test_rate_cap_accounting(self):
        self.final['materialSample'].update(randomHits=50, rateLimited=49)
        self.assertEqual(self.run_rows(self.row, self.final)['rateLimited'], 49)

    def test_counter_rollback(self):
        self.final['materialSample']['eligible'] = 50
        with self.assertRaises(ValueError): self.run_rows(self.row, self.final)

    def test_event_after_final(self):
        with self.assertRaises(ValueError): self.run_rows(self.row, self.final, self.row)


if __name__ == '__main__': unittest.main()
