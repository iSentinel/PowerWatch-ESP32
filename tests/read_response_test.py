"""Validate offline HTTP response bytes with the standard email parser."""
import argparse
import json
import pathlib
import subprocess
import tempfile
from email import policy
from email.parser import BytesParser

ROOT = pathlib.Path(__file__).resolve().parents[1]


def verify(path, expected):
    """Validate exact response framing and mandatory security headers."""
    status, rest = path.read_bytes().split(b"\r\n", 1)
    assert int(status.split()[1]) == expected
    raw_headers, body = rest.split(b"\r\n\r\n", 1)
    headers = BytesParser(policy=policy.default).parsebytes(
        raw_headers + b"\r\n\r\n")
    assert not headers.defects
    names = [name.lower() for name in headers.keys()]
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


def main():
    """Compile fixtures and independently parse all seven responses."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        work = pathlib.Path(directory)
        exe = work / "fixture"
        sources = ["status_json", "status_html", "read_route",
                   "status_snapshot", "read_response"]
        subprocess.run([
            args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-Icomponents/local_management/include", "-Icomponents/shelly_rpc/include",
            "-Icomponents/power_core/include", "-Icomponents/network_policy/include",
            "-Icomponents/energy_schedule/include",
            *[f"components/local_management/{name}.cpp" for name in sources],
            "tests/read_response_fixture.cpp", "-o", str(exe),
        ], cwd=ROOT, check=True)
        subprocess.run([str(exe), str(work)], check=True)
        for name, code in (("html", 200), ("json", 200), ("denied", 403),
                           ("method", 405), ("missing", 404),
                           ("stale", 503), ("disabled", 503)):
            headers, body = verify(work / (name + ".http"), code)
            if name == "html":
                assert headers.get_content_type() == "text/html"
                assert "Не всі фази" in body.decode("utf-8")
            if name == "json":
                assert headers.get_content_type() == "application/json"
                assert json.loads(body)["measurement"]["voltage_v"] == [230.2, 0, None]
    print("Read response parser: PASS (7 responses, exact lengths, security headers)")


if __name__ == "__main__":
    main()
