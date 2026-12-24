"""Validate offline HTTP response bytes with the standard email parser."""

import argparse
import json
import pathlib
import subprocess
import sys
import tempfile
from email import policy
from email.parser import BytesParser

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from host_build import CppTest, build_program  # noqa: E402


def verify(path, expected):
    """Validate exact response framing and mandatory security headers."""
    status, rest = path.read_bytes().split(b"\r\n", 1)
    assert int(status.split()[1]) == expected
    raw_headers, body = rest.split(b"\r\n\r\n", 1)
    headers = BytesParser(policy=policy.default).parsebytes(
        raw_headers + b"\r\n\r\n"
    )
    assert not headers.defects
    names = [name.lower() for name in headers]
    assert len(names) == len(set(names))
    assert int(headers["Content-Length"]) == len(body)
    assert headers["Connection"] == "close"
    assert headers["Cache-Control"] == "no-store"
    assert headers["X-Content-Type-Options"] == "nosniff"
    assert headers["X-Frame-Options"] == "DENY"
    assert headers["Referrer-Policy"] == "no-referrer"
    assert "default-src 'none'" in headers["Content-Security-Policy"]
    assert "frame-ancestors 'none'" in headers["Content-Security-Policy"]
    assert "Transfer-Encoding" not in headers and "Set-Cookie" not in headers
    assert headers["Allow"] == ("GET" if expected == 405 else None)
    if expected != 200:
        assert not body
    return headers, body


FIXTURE = CppTest(
    "read_response_fixture",
    includes=(
        "local_management",
        "shelly_rpc",
        "power_core",
        "network_policy",
        "energy_schedule",
    ),
    sources=tuple(
        f"components/local_management/{name}.cpp"
        for name in (
            "status_json",
            "status_html",
            "read_route",
            "status_snapshot",
            "read_response",
        )
    ),
)
# Response file name -> expected HTTP status code.
RESPONSES = (
    ("html", 200),
    ("json", 200),
    ("denied", 403),
    ("method", 405),
    ("missing", 404),
    ("stale", 503),
    ("disabled", 503),
)


def check_body(name, headers, body):
    """Check the content of the two successful responses."""
    if name == "html":
        assert headers.get_content_type() == "text/html"
        assert "Не всі фази" in body.decode("utf-8")
    if name == "json":
        assert headers.get_content_type() == "application/json"
        voltages = json.loads(body)["measurement"]["voltage_v"]
        assert voltages == [230.2, 0, None]


def main():
    """Compile fixtures and independently parse all seven responses."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        work = pathlib.Path(directory)
        exe = work / "fixture"
        build_program(args.cxx, FIXTURE, exe)
        subprocess.run([str(exe), str(work)], check=True)
        for name, code in RESPONSES:
            headers, body = verify(work / (name + ".http"), code)
            check_body(name, headers, body)
    print(
        "Read response parser: PASS (7 responses, exact lengths, security "
        "headers)"
    )


if __name__ == "__main__":
    main()
