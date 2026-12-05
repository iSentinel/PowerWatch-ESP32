"""Offline resource-log review fixtures."""
import pathlib
import runpy
import unittest

TOOL = runpy.run_path(str(pathlib.Path(__file__).resolve().parents[1]
                         / "tools/review_resource_log.py"))
summarize = TOOL["summarize"]
SAMPLE = ("internal_free=50000 internal_min=40000 internal_largest=30000 "
          "psram_free=100000 psram_largest=90000 main_stack_min=1024 "
          "capture_us=100")


class ResourceLogTests(unittest.TestCase):
    def test_minima_and_unavailable(self):
        result = summarize(f"I (1000) pw_resources: {SAMPLE}\n"
                           "W (2000) pw_resources: sample unavailable\n"
                           f"I (61000) pw_resources: {SAMPLE.replace('1024', '512')}")
        self.assertEqual(result["valid_samples"], 2)
        self.assertEqual(result["unavailable_samples"], 1)
        self.assertEqual(result["minimum_observed"]["main_stack_min"], 512)
        self.assertFalse(result["physical_acceptance"])

    def test_invalid_counters(self):
        for changed in (SAMPLE.replace("40000", "60000"),
                        SAMPLE.replace("capture_us=100", "capture_us=10001"),
                        SAMPLE.replace("50000", "4294967296"),
                        SAMPLE + " extra=1"):
            with self.subTest(changed=changed):
                result = summarize(f"I (1) pw_resources: {changed}")
                self.assertEqual(result["malformed_samples"], 1)
                self.assertEqual(result["valid_samples"], 0)

    def test_regression(self):
        result = summarize(f"I (1000) pw_resources: {SAMPLE}\n"
                           f"I (1) pw_resources: {SAMPLE}")
        self.assertEqual(result["timestamp_regressions"], 1)

    def test_ignore_unrelated_and_no_raw_secrets(self):
        result = summarize("unrelated FAKE_SECRET\n"
                           "I (1) pw_resources: FAKE_SECRET")
        self.assertNotIn("FAKE_SECRET", str(result))
        self.assertEqual(result["malformed_samples"], 1)
        self.assertFalse(result["worker_stack_qualified"])

    def test_empty(self):
        result = summarize("")
        self.assertEqual(result["valid_samples"], 0)
        self.assertIsNone(result["max_capture_us"])


if __name__ == "__main__":
    unittest.main()
