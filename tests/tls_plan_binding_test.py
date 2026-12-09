"""Differential Python/C++ checks using synthetic plan bytes only."""
import hashlib
import json
import pathlib
import runpy
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
PY = runpy.run_path(str(ROOT / "tools/verify_tls_fixture_plan.py"))
FIX = runpy.run_path(str(ROOT / "tests/tls_fixture_plan_test.py"))


def compare(exe, data, expected=None):
    """Require equivalent rejection or exact conversion of all fields."""
    expected = expected or hashlib.sha256(data).hexdigest()
    result = subprocess.run([str(exe), expected], input=data,
                            capture_output=True, timeout=5)
    try:
        PY["verify"](data, expected)
    except ValueError:
        assert result.returncode == 1 and not result.stdout, result.returncode
        return
    plan = json.loads(data)
    values = [expected] + [str(plan[key]) for key in
              ("board", "boot", "commit", "root", "leaf", "port",
               "not_before_ms", "expires_ms")]
    assert result.returncode == 0, result.returncode
    assert result.stdout.decode("ascii").splitlines() == values


def run(exe):
    """Exercise canonical ordering, exact fields, overflow and digest faults."""
    base = FIX["fixture"]()
    encode = FIX["encode"]
    data = encode(base)
    compare(exe, data)
    compare(exe, data, "0" * 64)
    for bad in (data[:-1], data + b"\n", b" " + data, b"\xff" + data,
                data.replace(b'"schema":1', b'"schema":1,"schema":1'),
                data.replace(b'"port":8443', b'"port":08443'),
                data.replace(b'"port":8443', b'"port":8443.0'),
                b"x" * 4097):
        compare(exe, bad)
    for key, value in (
        ("port", 1023), ("port", 65536), ("port", 1024), ("port", 65535),
        ("board", "0" * 32), ("boot", "F" * 32), ("root", base["leaf"]),
        ("commit", "a" * 39), ("expires_ms", 61001),
        ("expires_ms", 1000), ("expires_ms", 1 << 64),
        ("scope", "LAN"), ("schema", True), ("extra", "x"),
    ):
        compare(exe, encode(dict(base, **{key: value})))
    compare(exe, encode(dict(base, not_before_ms=(1 << 64)-2,
                             expires_ms=(1 << 64)-1)))
    # Each field must be copied exactly even when all values differ.
    compare(exe, encode(dict(base, board="12"*16, boot="34"*16,
                             commit="56"*20, root="78"*32, leaf="9a"*32)))
    print("TLS canonical plan Python/C++ binding: PASS (26 vectors)")


if __name__ == "__main__":
    run(pathlib.Path(sys.argv[1]))
