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

    def test_worker_minima_and_missing(self):
        text = ("I (1000) pw_stack: worker=shelly stack_min=2048 configured=8192\n"
                "I (999) pw_stack: worker=telegram stack_min=4096 configured=12288\n"
                "I (61000) pw_stack: worker=shelly stack_min=1024 configured=8192")
        result = summarize(text)["worker_stack"]["workers"]
        self.assertEqual(result["shelly"]["min_free_bytes"], 1024)
        self.assertEqual(result["shelly"]["valid_samples"], 2)
        self.assertEqual(result["telegram"]["timestamp_regressions"], 0)
        self.assertIsNone(result["https"]["min_free_bytes"])
        self.assertEqual(result["https"]["valid_samples"], 0)

    def test_worker_zero_unavailable_and_bad_config(self):
        text = ("W (1) pw_stack: worker=https sample unavailable\n"
                "I (2) pw_stack: worker=https stack_min=0 configured=8192\n"
                "I (3) pw_stack: worker=https stack_min=1 configured=12288\n"
                "I (4) pw_stack: worker=https stack_min=8193 configured=8192")
        report = summarize(text)["worker_stack"]
        item = report["workers"]["https"]
        self.assertEqual(item["unavailable_samples"], 1)
        self.assertEqual(item["zero_samples"], 1)
        self.assertEqual(item["min_free_bytes"], 0)
        self.assertEqual(item["malformed_samples"], 2)
        self.assertTrue(TOOL["stack_errors"](report))

    def test_worker_regression_and_untrusted_names(self):
        text = ("I (10) pw_stack: worker=telegram stack_min=1 configured=12288\n"
                "W (9) pw_stack: worker=telegram sample unavailable\n"
                "I (11) pw_stack: worker=FAKE_SECRET stack_min=1 configured=1")
        report = summarize(text)["worker_stack"]
        self.assertEqual(report["workers"]["telegram"]["timestamp_regressions"], 1)
        self.assertEqual(report["unattributed_malformed_samples"], 1)
        self.assertNotIn("FAKE_SECRET", str(report))
        self.assertTrue(TOOL["stack_errors"](report))

    def test_no_workers_is_not_a_pass_claim(self):
        report = summarize(f"I (1) pw_resources: {SAMPLE}")
        self.assertFalse(TOOL["stack_errors"](report["worker_stack"]))
        self.assertFalse(report["worker_stack_qualified"])
        self.assertFalse(report["physical_acceptance"])

    def test_required_coverage_counts_distinct_valid_timestamps(self):
        sample = "I (1) pw_stack: worker=shelly stack_min=1024 configured=8192"
        text = "\n".join((sample, sample, sample.replace("(1)", "(60001)"),
                          "W (120001) pw_stack: worker=shelly sample unavailable"))
        result = summarize(text)["worker_stack"]
        self.assertEqual(result["workers"]["shelly"]["valid_samples"], 3)
        self.assertEqual(result["workers"]["shelly"]["distinct_timestamps"], 2)
        coverage = TOOL["worker_coverage"](result, ["shelly", "https", "shelly"], 2)
        self.assertTrue(coverage["shelly"]["sufficient"])
        self.assertFalse(coverage["https"]["sufficient"])
        self.assertFalse(TOOL["worker_coverage"](result, ["shelly"], 3)["shelly"]["sufficient"])

    def test_colored_and_plain_records(self):
        sample = f"I (1) pw_resources: {SAMPLE}"
        worker = "I (2) pw_stack: worker=shelly stack_min=1024 configured=8192"
        warning = "W (3) pw_resources: sample unavailable"
        plain = "\n".join((sample, worker, warning))
        colored = "\n".join((f"\x1b[0;32m{sample}\x1b[0m",
                              f"\x1b[32m{worker}\x1b[0m",
                              f"\x1b[0;33m{warning}\x1b[0m"))
        self.assertEqual(summarize(colored), summarize(plain))

    def test_damaged_tagged_lines_are_not_silently_ignored(self):
        good = f"I (1) pw_resources: {SAMPLE}"
        for bad in (f"I (bad) pw_resources: {SAMPLE}",
                    f"\x1b[0;32m{good}", f" {good}",
                    f"I (1234567890123) pw_resources: {SAMPLE}"):
            result = summarize(good + "\n" + bad)
            self.assertEqual(result["valid_samples"], 1)
            self.assertEqual(result["malformed_samples"], 1)
        result = summarize("I (bad) pw_stack: FAKE_SECRET")
        stack = result["worker_stack"]
        self.assertTrue(TOOL["stack_errors"](stack))
        self.assertNotIn("FAKE_SECRET", str(result))

    def test_conflicting_resource_timestamp(self):
        good = f"I (1000) pw_resources: {SAMPLE}"
        for conflict in (good.replace("1024", "512"),
                         "W (1000) pw_resources: sample unavailable"):
            report = summarize("\n".join((good, good, conflict)))
            self.assertEqual(report["valid_samples"], 2)
            self.assertEqual(report["malformed_samples"], 1)
            self.assertEqual(report["minimum_observed"]["main_stack_min"], 1024)

    def test_conflicting_worker_timestamp(self):
        good = "I (1000) pw_stack: worker=shelly stack_min=1024 configured=8192"
        other = "I (1000) pw_stack: worker=https stack_min=512 configured=8192"
        for conflict in (good.replace("1024", "512"),
                         "W (1000) pw_stack: worker=shelly sample unavailable"):
            report = summarize("\n".join((good, other, good, conflict)))
            stack = report["worker_stack"]
            item = stack["workers"]["shelly"]
            self.assertEqual(item["valid_samples"], 2)
            self.assertEqual(item["distinct_timestamps"], 1)
            self.assertEqual(item["malformed_samples"], 1)
            self.assertEqual(item["min_free_bytes"], 1024)
            self.assertTrue(TOOL["stack_errors"](stack))

    def test_distinct_main_resource_coverage(self):
        good = f"I (1000) pw_resources: {SAMPLE}"
        text = "\n".join((good, good, "W (2000) pw_resources: sample unavailable",
                          good.replace("(1000)", "(61000)")))
        report = summarize(text)
        self.assertEqual(report["valid_samples"], 3)
        self.assertEqual(report["distinct_timestamps"], 2)
        self.assertFalse(report["physical_acceptance"])

    def test_main_resource_coverage_cli(self):
        import json
        import subprocess
        import sys
        import tempfile

        tool = pathlib.Path(__file__).resolve().parents[1] / "tools/review_resource_log.py"
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "fixture.log"
            good = f"I (1000) pw_resources: {SAMPLE}"
            path.write_text(good + "\n" + good + "\n")
            command = [sys.executable, str(tool), str(path)]
            for minimum, expected in ((1, 0), (2, 1)):
                result = subprocess.run(command + ["--minimum-resource-samples",
                                        str(minimum)], capture_output=True, text=True)
                self.assertEqual(result.returncode, expected)
                report = json.loads(result.stdout)
                self.assertEqual(report["distinct_timestamps"], 1)
                self.assertEqual(report["required_resource_coverage"]["sufficient"],
                                 minimum == 1)
            result = subprocess.run(command + ["--minimum-resource-samples", "0"],
                                    capture_output=True, text=True)
            self.assertEqual(result.returncode, 2)

    def test_resource_window_distinct_valid_only(self):
        sample = f"I (1000) pw_resources: {SAMPLE}"
        report = summarize("\n".join((
            sample, sample, sample.replace("(1000)", "(61000)"),
            "W (121000) pw_resources: sample unavailable",
            sample.replace("(1000)", "(181000)"),
        )))
        self.assertEqual(report["valid_span_ms"], 180000)
        self.assertEqual(report["max_valid_gap_ms"], 120000)
        window = TOOL["resource_window"]
        self.assertTrue(window(report, 180000, 120000)["sufficient"])
        self.assertFalse(window(report, 180001, 120000)["sufficient"])
        self.assertFalse(window(report, 180000, 119999)["sufficient"])
        self.assertFalse(window(summarize(sample), 0, 120000)["sufficient"])
        self.assertFalse(window(summarize(""), 0, None)["sufficient"])

    def test_resource_window_cli(self):
        import json
        import subprocess
        import sys
        import tempfile

        tool = pathlib.Path(__file__).resolve().parents[1] / "tools/review_resource_log.py"
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "fixture.log"
            path.write_text("\n".join(f"I ({t}) pw_resources: {SAMPLE}"
                                      for t in (1000, 61000, 121000)))
            command = [sys.executable, str(tool), str(path)]
            for span, gap, expected in ((120000, 60000, 0),
                                         (120001, 60000, 1),
                                         (120000, 59999, 1)):
                result = subprocess.run(command + [
                    "--minimum-resource-span-ms", str(span),
                    "--maximum-resource-gap-ms", str(gap)],
                    capture_output=True, text=True)
                self.assertEqual(result.returncode, expected)
                report = json.loads(result.stdout)
                self.assertFalse(report["physical_acceptance"])
                self.assertEqual(report["required_resource_window"]["sufficient"],
                                 expected == 0)
            for flag, value in (("--minimum-resource-span-ms", "-1"),
                                ("--maximum-resource-gap-ms", "0")):
                result = subprocess.run(command + [flag, value],
                                        capture_output=True, text=True)
                self.assertEqual(result.returncode, 2)

    def test_worker_windows_independent(self):
        shelly = "I (1000) pw_stack: worker=shelly stack_min=1024 configured=8192"
        telegram = "I (1000) pw_stack: worker=telegram stack_min=2048 configured=12288"
        report = summarize("\n".join((
            shelly, telegram, shelly,
            shelly.replace("(1000)", "(61000)"),
            "W (121000) pw_stack: worker=shelly sample unavailable",
            telegram.replace("(1000)", "(121000)"),
            shelly.replace("(1000)", "(181000)"),
        )))["worker_stack"]["workers"]
        self.assertEqual(report["shelly"]["valid_span_ms"], 180000)
        self.assertEqual(report["shelly"]["max_valid_gap_ms"], 120000)
        self.assertEqual(report["telegram"]["valid_span_ms"], 120000)
        self.assertIsNone(report["https"]["valid_span_ms"])
        self.assertFalse(TOOL["resource_window"](report["shelly"], 180000, 119999)["sufficient"])

    def test_worker_window_cli(self):
        import json
        import subprocess
        import sys
        import tempfile

        tool = pathlib.Path(__file__).resolve().parents[1] / "tools/review_resource_log.py"
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "fixture.log"
            lines = [f"I (1000) pw_resources: {SAMPLE}"]
            lines.extend(f"I ({t}) pw_stack: worker=shelly stack_min=1024 configured=8192"
                         for t in (1000, 61000, 121000))
            path.write_text("\n".join(lines))
            cmd = [sys.executable, str(tool), str(path)]
            for span, gap, expected in ((120000, 60000, 0),
                                         (120001, 60000, 1),
                                         (120000, 59999, 1)):
                result = subprocess.run(cmd + ["--require-worker", "shelly",
                    "--minimum-worker-span-ms", str(span),
                    "--maximum-worker-gap-ms", str(gap)],
                    capture_output=True, text=True)
                self.assertEqual(result.returncode, expected)
                self.assertEqual(json.loads(result.stdout)["required_worker_windows"]
                                 ["shelly"]["sufficient"], expected == 0)
            result = subprocess.run(cmd + ["--maximum-worker-gap-ms", "60000"],
                                    capture_output=True, text=True)
            self.assertEqual(result.returncode, 2)

    def test_shared_observation_window(self):
        def main(t):
            return f"I ({t}) pw_resources: {SAMPLE}"
        def worker(t, name="shelly", size=8192):
            return f"I ({t}) pw_stack: worker={name} stack_min=1024 configured={size}"

        report = summarize("\n".join((
            main(1000), worker(61000), worker(61000),
            main(121000), worker(121000, "telegram", 12288),
            worker(181000), main(241000),
            worker(241000, "telegram", 12288),
        )))
        window = TOOL["shared_window"]
        result = window(report, ["shelly", "telegram"], 60000)
        self.assertEqual(result["observed_shared_span_ms"], 60000)
        self.assertTrue(result["sufficient"])
        self.assertFalse(window(report, ["shelly", "telegram"], 60001)["sufficient"])
        self.assertFalse(window(report, ["https"], 1)["sufficient"])
        disjoint = summarize("\n".join((main(1000), main(61000),
                                        worker(121000), worker(181000))))
        self.assertIsNone(window(disjoint, ["shelly"], 1)["observed_shared_span_ms"])
        self.assertFalse(window(disjoint, ["shelly"], 1)["sufficient"])

    def test_shared_window_cli(self):
        import json
        import subprocess
        import sys
        import tempfile

        tool = pathlib.Path(__file__).resolve().parents[1] / "tools/review_resource_log.py"
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "fixture.log"
            lines = [f"I ({t}) pw_resources: {SAMPLE}" for t in (1000, 121000)]
            lines += [f"I ({t}) pw_stack: worker=shelly stack_min=1024 configured=8192"
                      for t in (61000, 181000)]
            path.write_text("\n".join(lines))
            cmd = [sys.executable, str(tool), str(path)]
            for span, expected in ((60000, 0), (60001, 1)):
                result = subprocess.run(cmd + ["--require-worker", "shelly",
                    "--minimum-shared-span-ms", str(span)],
                    capture_output=True, text=True)
                self.assertEqual(result.returncode, expected)
                self.assertEqual(json.loads(result.stdout)["required_shared_window"]
                                 ["sufficient"], expected == 0)
            for flags in (["--minimum-shared-span-ms", "1"],
                          ["--require-worker", "shelly", "--minimum-shared-span-ms", "0"]):
                self.assertEqual(subprocess.run(cmd + flags, capture_output=True).returncode, 2)

    def test_acceptance_profile_cli(self):
        import json
        import subprocess
        import sys
        import tempfile

        tool = pathlib.Path(__file__).resolve().parents[1] / "tools/review_resource_log.py"
        sizes = {"shelly": 8192, "telegram": 12288, "https": 8192}
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "fixture.log"
            for minutes, workers in ((10, ()), (10, ("shelly",)),
                                     (30, tuple(sizes))):
                span = minutes * 60000
                flags = ["--minimum-resource-samples", str(minutes + 1),
                         "--minimum-resource-span-ms", str(span),
                         "--maximum-resource-gap-ms", "65000"]
                if workers:
                    flags += ["--minimum-worker-samples", str(minutes + 1),
                              "--minimum-worker-span-ms", str(span),
                              "--maximum-worker-gap-ms", "65000",
                              "--minimum-shared-span-ms", str(span - 3000)]
                for worker in workers:
                    flags += ["--require-worker", worker]
                lines = []
                for t in range(1000, span + 1001, 60000):
                    lines.append((t, f"I ({t}) pw_resources: {SAMPLE}"))
                    for offset, name in enumerate(workers, 1):
                        stamp = t + offset * 1000
                        lines.append((stamp, f"I ({stamp}) pw_stack: worker={name} "
                                             f"stack_min=1024 configured={sizes[name]}"))
                command = [sys.executable, str(tool), str(path)] + flags
                for missing in (False, True):
                    omitted = f"({61000 + (1000 if workers else 0)})"
                    selected = [line for _, line in sorted(lines)
                                if not (missing and omitted in line)]
                    path.write_text("\n".join(selected))
                    result = subprocess.run(command, capture_output=True, text=True)
                    self.assertEqual(result.returncode, int(missing))
                    report = json.loads(result.stdout)
                    self.assertFalse(report["physical_acceptance"])
                    self.assertFalse(report["worker_stack_qualified"])

    def test_zero_main_stack_retained_and_rejected(self):
        import json
        import subprocess
        import sys
        import tempfile

        zero = SAMPLE.replace("main_stack_min=1024", "main_stack_min=0")
        text = f"I (1000) pw_resources: {SAMPLE}\nI (61000) pw_resources: {zero}"
        report = summarize(text)
        self.assertEqual(report["valid_samples"], 2)
        self.assertEqual(report["zero_main_stack_samples"], 1)
        self.assertEqual(report["minimum_observed"]["main_stack_min"], 0)
        self.assertEqual(report["malformed_samples"], 0)
        self.assertFalse(report["physical_acceptance"])
        tool = pathlib.Path(__file__).resolve().parents[1] / "tools/review_resource_log.py"
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "fixture.log"
            path.write_text(text)
            result = subprocess.run([sys.executable, str(tool), str(path)],
                                    capture_output=True, text=True)
            self.assertEqual(result.returncode, 1)
            self.assertEqual(json.loads(result.stdout)["zero_main_stack_samples"], 1)
            path.write_text(f"I (1000) pw_resources: {SAMPLE}")
            result = subprocess.run([sys.executable, str(tool), str(path)],
                                    capture_output=True, text=True)
            self.assertEqual(result.returncode, 0)
            self.assertEqual(json.loads(result.stdout)["zero_main_stack_samples"], 0)

    def test_forbidden_worker_observations(self):
        good = f"I (1) pw_resources: {SAMPLE}"
        records = (
            "I (2) pw_stack: worker=telegram stack_min=1024 configured=12288",
            "W (2) pw_stack: worker=telegram sample unavailable",
            "I (2) pw_stack: worker=telegram stack_min=1 configured=8192",
        )
        for record in records:
            with self.subTest(record=record):
                report = summarize(good + "\n" + record)["worker_stack"]
                result = TOOL["forbidden_worker_observations"](
                    report, ["telegram", "telegram", "https"])
                self.assertEqual(result["telegram"]["observed_records"], 1)
                self.assertFalse(result["telegram"]["sufficient"])
                self.assertTrue(result["https"]["sufficient"])

    def test_forbidden_worker_cli(self):
        import json
        import subprocess
        import sys
        import tempfile

        tool = pathlib.Path(__file__).resolve().parents[1] / "tools/review_resource_log.py"
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "fixture.log"
            main = f"I (1) pw_resources: {SAMPLE}"
            shelly = "I (2) pw_stack: worker=shelly stack_min=1024 configured=8192"
            https = "W (3) pw_stack: worker=https sample unavailable"
            cmd = [sys.executable, str(tool), str(path), "--forbid-worker", "https",
                   "--forbid-worker", "telegram"]
            for lines, expected in (((main, shelly), 0), ((main, shelly, https), 1)):
                path.write_text("\n".join(lines))
                result = subprocess.run(cmd, capture_output=True, text=True)
                self.assertEqual(result.returncode, expected)
                report = json.loads(result.stdout)
                self.assertEqual(report["forbidden_worker_observations"]
                                 ["https"]["sufficient"], expected == 0)
                self.assertFalse(report["physical_acceptance"])
            result = subprocess.run(cmd + ["--require-worker", "https"],
                                    capture_output=True)
            self.assertEqual(result.returncode, 2)

    def test_explicit_memory_floors(self):
        report = summarize(f"I (1) pw_resources: {SAMPLE}\n"
                           "I (2) pw_stack: worker=https stack_min=512 configured=8192")
        gates = TOOL["resource_floors"](report, {"internal_min": 40000,
                                                "internal_largest": 30001},
                                         {"https": 512, "telegram": 1})
        self.assertTrue(gates["internal_min"]["sufficient"])
        self.assertFalse(gates["internal_largest"]["sufficient"])
        self.assertTrue(gates["worker_https"]["sufficient"])
        self.assertIsNone(gates["worker_telegram"]["observed_bytes"])
        self.assertFalse(gates["worker_telegram"]["sufficient"])
        self.assertFalse(report["physical_acceptance"])

    def test_memory_floors_cli(self):
        import json
        import subprocess
        import sys
        import tempfile

        tool = pathlib.Path(__file__).resolve().parents[1] / "tools/review_resource_log.py"
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "fixture.log"
            path.write_text(f"I (1) pw_resources: {SAMPLE}\n"
                            "I (2) pw_stack: worker=https stack_min=512 configured=8192")
            cmd = [sys.executable, str(tool), str(path), "--require-worker", "https",
                   "--minimum-worker-samples", "1"]
            for flags, expected in (
                (["--minimum-memory", "internal_min", "40000",
                  "--minimum-worker-stack", "https", "512"], 0),
                (["--minimum-memory", "internal_min", "40001"], 1),
                (["--minimum-worker-stack", "https", "513"], 1),
                (["--minimum-worker-stack", "telegram", "1"], 2),
                (["--minimum-worker-stack", "https", "8193"], 2),
                (["--minimum-memory", "capture_us", "1"], 2),
                (["--minimum-memory", "internal_min", "0"], 2),
                (["--minimum-memory", "internal_min", "4294967296"], 2),
                (["--minimum-memory", "internal_min", "1",
                  "--minimum-memory", "internal_min", "2"], 2),
            ):
                result = subprocess.run(cmd + flags, capture_output=True, text=True)
                self.assertEqual(result.returncode, expected)
                if expected != 2:
                    self.assertFalse(json.loads(result.stdout)["physical_acceptance"])

    def test_empty(self):
        result = summarize("")
        self.assertEqual(result["valid_samples"], 0)
        self.assertIsNone(result["max_capture_us"])


if __name__ == "__main__":
    unittest.main()
