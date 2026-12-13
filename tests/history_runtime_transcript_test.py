"""Synthetic transcript checks; no target execution or evidence attestation."""
import pathlib
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from verify_history_runtime import HEADER, MAX_BYTES, verify_transcript


def case(name, steps, polls, stack=2048, elapsed=100_000, tick=50):
    """Construct a synthetic case line."""
    return (
        f"HISTORY_QA case={name} result=PASS polls={polls} steps={steps} "
        f"stack_bytes={stack} elapsed_us={elapsed} max_tick_ms={tick}"
    )


LINES = [
    HEADER,
    case("clean", 7, 7),
    case("cancel", 2, 3),
    case("corrupt", 3, 3),
    "HISTORY_QA overall=PASS",
]


def transcript(lines=LINES):
    """Return a complete ASCII report."""
    return ("\n".join(lines) + "\n").encode("ascii")


class TranscriptTests(unittest.TestCase):
    def test_valid(self):
        verify_transcript(transcript())
        verify_transcript(transcript().replace(b"\n", b"\r\n"))
        lines = LINES.copy()
        lines[1] = case("clean", 7, 128, 8192, 1_999_999, 50)
        verify_transcript(transcript(lines))

    def test_structure(self):
        invalid = [
            b"", b"x" * (MAX_BYTES + 1), b"\xff",
            transcript()[:-1], transcript() + b"\n",
            transcript(LINES[:-1]), transcript(LINES + [LINES[-1]]),
            transcript([LINES[0], LINES[1], LINES[1], *LINES[3:]]),
            transcript([LINES[0], LINES[2], LINES[1], *LINES[3:]]),
            transcript().replace(b"overall=PASS", b"overall=FAIL"),
            transcript().replace(b"result=PASS", b"result=FAIL", 1),
            transcript().replace(b"steps=7", b"steps=7 steps=7"),
            transcript().replace(b"\n", b"\r"),
        ]
        for raw in invalid:
            with self.subTest(raw=raw[:80]), self.assertRaises(ValueError):
                verify_transcript(raw)

    def test_gates(self):
        invalid = [
            case("clean", 6, 7), case("clean", 7, 6),
            case("clean", 7, 129), case("clean", 7, 7, 2047),
            case("clean", 7, 7, 8193),
            case("clean", 7, 7, elapsed=2_000_000),
            case("clean", 7, 7, tick=51),
            case("clean", 7, 7, elapsed=1, tick=50),
        ]
        for line in invalid:
            with self.subTest(line=line), self.assertRaises(ValueError):
                verify_transcript(transcript([LINES[0], line, *LINES[2:]]))
        lines = LINES.copy()
        lines[2] = case("cancel", 2, 2)
        with self.assertRaises(ValueError):
            verify_transcript(transcript(lines))

    def test_cli(self):
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "qa.log"
            for raw, code in ((transcript(), 0), (b"incomplete", 1)):
                path.write_bytes(raw)
                result = subprocess.run(
                    [sys.executable, str(ROOT / "tools/verify_history_runtime.py"),
                     str(path)], capture_output=True, timeout=10, check=False,
                )
                self.assertEqual(result.returncode, code)
                if not code:
                    self.assertIn(b"origin unverified", result.stdout)


if __name__ == "__main__":
    unittest.main()
