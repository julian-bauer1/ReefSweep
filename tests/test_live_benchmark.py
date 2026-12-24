"""Unit tests for the optional host-only latency benchmark."""
import importlib.util
from pathlib import Path
import unittest

module_path = Path(__file__).resolve().parents[1] / 'scripts/benchmark_live.py'
spec = importlib.util.spec_from_file_location('reef_live_bench', module_path)
bench = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bench)


class LiveBenchmarkTest(unittest.TestCase):
    def test_percentile_interpolation(self):
        self.assertEqual(bench.percentile([10, 40, 20, 30], .5), 25)
        self.assertEqual(bench.percentile([5], .95), 5)

    def test_successful_position(self):
        self.assertEqual(bench.extract_position(b'{"ok":true,"position_deg":-25.875}'), -25.875)

    def test_incorrect_position_is_not_accepted(self):
        for raw in (b'{"ok":false}', b'{"ok":true,"position_deg":"nan"}',
                    b'{"ok":true,"position_deg":true}', b'{"ok":true,"position_deg":1e999}'):
            with self.assertRaises((ValueError, OverflowError)):
                bench.extract_position(raw)


if __name__ == '__main__':
    unittest.main()
