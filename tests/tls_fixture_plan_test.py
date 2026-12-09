"""Offline canonical plan fixtures; no real identity or authorization."""
import hashlib
import json
import pathlib
import runpy
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
VERIFY = runpy.run_path(str(ROOT / "tools/verify_tls_fixture_plan.py"))["verify"]


def fixture():
    return {"schema": 1, "scope": "ONE_BOOT_LOOPBACK_TLS_HANDSHAKE_ONLY",
            "commit": "a" * 40, "board": "b" * 32, "boot": "c" * 32,
            "root": "d" * 64, "leaf": "e" * 64, "port": 8443,
            "not_before_ms": 1000, "expires_ms": 61000}


def encode(plan):
    return (json.dumps(plan, separators=(",", ":"), sort_keys=True) + "\n").encode()


def digest(data):
    return hashlib.sha256(data).hexdigest()


class PlanTests(unittest.TestCase):
    def test_valid_not_authorization(self):
        data = encode(fixture())
        result = VERIFY(data, digest(data))
        self.assertTrue(result["offline_plan_valid"])
        self.assertFalse(result["owner_approval_verified"])
        self.assertFalse(result["runtime_authorized"])
        self.assertFalse(result["physical_acceptance"])

    def test_independent_digest(self):
        plan = fixture()
        expected = digest(encode(plan))
        plan["port"] += 1
        with self.assertRaises(ValueError):
            VERIFY(encode(plan), expected)

    def test_canonical_bytes(self):
        data = encode(fixture())
        for bad in (data.rstrip(), data + b"\n", b" " + data,
                    data.replace(b'"schema":1', b'"schema":1,"schema":1'),
                    b"[" + data + b"]", b"x" * 4097):
            with self.assertRaises(ValueError):
                VERIFY(bad, digest(bad))

    def test_strict_fields(self):
        for key, value in (
            ("schema", True), ("scope", "LAN"), ("port", True),
            ("port", 1023), ("port", 65536), ("board", "0" * 32),
            ("boot", "F" * 32), ("root", "e" * 64),
            ("commit", "a" * 39), ("expires_ms", 61001),
            ("expires_ms", 1000), ("not_before_ms", -1),
            ("not_before_ms", 1000.0), ("expires_ms", 1 << 64),
            ("extra", "unexpected"),
        ):
            plan = fixture()
            plan[key] = value
            data = encode(plan)
            with self.subTest(key=key), self.assertRaises(ValueError):
                VERIFY(data, digest(data))

    def test_cli(self):
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "plan.json"
            data = encode(fixture())
            path.write_bytes(data)
            cmd = [sys.executable, str(ROOT / "tools/verify_tls_fixture_plan.py"),
                   str(path), "--expected-sha256", digest(data)]
            result = subprocess.run(cmd, capture_output=True)
            self.assertEqual(result.returncode, 0)
            self.assertFalse(json.loads(result.stdout)["runtime_authorized"])
            self.assertNotIn(data, result.stdout + result.stderr)
            path.write_bytes(data + b"\n")
            self.assertEqual(subprocess.run(cmd, capture_output=True).returncode, 1)
            path.unlink()
            path.symlink_to(ROOT / "ROADMAP.md")
            self.assertEqual(subprocess.run(cmd, capture_output=True).returncode, 1)


if __name__ == "__main__":
    unittest.main()
