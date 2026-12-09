"""Strict scenario-bound native TLS evidence review fixtures."""
import pathlib
import runpy
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
REVIEW = runpy.run_path(str(ROOT / "tools/review_tls_sessions.py"))["review"]


def record(case, outcome, timing, budget, mask, total=None):
    line = (f"TLS fixture session: case={case} outcome={outcome} timing={timing} "
            f"budget={budget} attempted={mask} available={mask} source=synthetic")
    if total is not None:
        line += f" setup=0 connect={total} handshake=0 cleanup=0 total={total}"
    return line


CASES = [
    record("valid", "admitted", "valid", 1, 31, 55),
    record("alternate", "denied", "valid", 1, 31, 8),
    record("cancel", "denied", "valid", 1, 27, 0),
    record("deadline", "denied", "valid", 0, 27, 10000),
    record("rollback", "denied", "invalid", 0, 27),
]


class SessionTests(unittest.TestCase):
    def check(self, cases):
        return REVIEW("\n".join(cases))

    def test_exact_set(self):
        result = self.check(CASES)
        self.assertTrue(result["native_session_review_passed"])
        self.assertFalse(result["physical_acceptance"])
        self.assertEqual(result["resource_source"], "synthetic")

    def test_missing_and_duplicate(self):
        self.assertFalse(self.check(CASES[:-1])["native_session_review_passed"])
        result = self.check(CASES + CASES[:1])
        self.assertEqual(result["duplicate_records"], 1)
        self.assertFalse(result["native_session_review_passed"])

    def test_misattributed_evidence(self):
        for altered in (CASES[0].replace("admitted", "denied"),
                        CASES[0].replace("available=31", "available=27"),
                        CASES[0].replace("source=synthetic", "source=device"),
                        CASES[0].replace("total=55", "total=56"),
                        CASES[0].replace("case=valid", "case=alternate")):
            result = self.check([altered] + CASES[1:])
            self.assertEqual(result["invalid_records"], 1)
            self.assertFalse(result["native_session_review_passed"])

    def test_deadline_and_rollback(self):
        for index, altered in (
            (3, CASES[3].replace("10000", "9999")),
            (4, CASES[4] + " setup=0 connect=0 handshake=0 cleanup=0 total=0"),
            (4, CASES[4].replace("timing=invalid", "timing=valid")),
        ):
            rows = CASES.copy()
            rows[index] = altered
            self.assertEqual(self.check(rows)["invalid_records"], 1)


if __name__ == "__main__":
    unittest.main()
