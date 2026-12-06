"""Validate multi-stream and invalid timestamp handling with synthetic capture data."""
import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location("render", Path(__file__).with_name("Analyze-RenderCapture.py"))
render = importlib.util.module_from_spec(spec)
spec.loader.exec_module(render)


class RenderAnalysisTests(unittest.TestCase):
    def row(self, time, chain="game", process="1"):
        return {"TimeInSeconds": str(time), "SwapChainAddress": chain, "ProcessID": process}

    def test_separate_streams(self):
        rows = [self.row(i / 100) for i in range(101)] + [self.row(i / 50, "other") for i in range(51)]
        result = render.summarize(rows)
        self.assertEqual(len(result), 2)
        self.assertAlmostEqual(result[0]["enginePresentsPerSecond"], 100)
        self.assertAlmostEqual(result[1]["enginePresentsPerSecond"], 50)

    def test_duplicates_and_invalid_timestamps(self):
        result = render.summarize([self.row(0), self.row(.01), self.row(.01), self.row(float("nan")), self.row(-1)])
        self.assertEqual(result[0]["distinctPresentTimestamps"], 2)
        self.assertAlmostEqual(result[0]["intervalP99Ms"], 10)

    def test_single_frame_is_not_fps(self):
        self.assertEqual(render.summarize([self.row(1)]), [])

    def test_spike_count(self):
        result = render.summarize([self.row(0), self.row(.01), self.row(.02), self.row(.12)])
        self.assertEqual(result[0]["intervalsOver33_33Ms"], 1)
        self.assertGreater(result[0]["intervalP99Ms"], 90)


if __name__ == "__main__":
    unittest.main()
