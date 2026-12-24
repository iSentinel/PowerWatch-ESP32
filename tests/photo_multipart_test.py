"""Independently parse the offline multipart body and its PNG payload."""

import argparse
import json
import pathlib
import subprocess
import sys
import tempfile
from email import policy
from email.parser import BytesParser

from voltage_report_test import decode, verify

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from host_build import CppTest, build_program  # noqa: E402

FIXTURE = CppTest(
    "photo_multipart_fixture",
    includes=("report_graphics",),
    sources=(
        "components/report_graphics/indexed_png.cpp",
        "components/report_graphics/report_font.cpp",
        "components/report_graphics/voltage_report.cpp",
        "components/report_graphics/photo_multipart.cpp",
    ),
)
MULTIPART_HEADER = (
    b"Content-Type: multipart/form-data; "
    b"boundary=PowerWatch-V5-Report-7f3a4c9e\r\n"
    b"MIME-Version: 1.0\r\n\r\n"
)


def parse_multipart(path):
    """Parse one saved multipart body and return its fields by name."""
    message = BytesParser(policy=policy.default).parsebytes(
        MULTIPART_HEADER + path.read_bytes()
    )
    assert message.is_multipart() and not message.defects
    parts = list(message.iter_parts())
    names = [p.get_param("name", header="content-disposition") for p in parts]
    assert len(names) == len(set(names)), "duplicate multipart field"
    return dict(zip(names, parts, strict=True))


def check_send(path):
    """Check the sendPhoto body and return its PNG bytes."""
    fields = parse_multipart(path)
    assert list(fields) == ["chat_id", "caption", "photo"]
    assert fields["chat_id"].get_payload(decode=True) == b"-123"
    caption = fields["caption"].get_payload(decode=True).decode("utf-8")
    assert caption == "Напруга"
    assert fields["photo"].get_filename() == "voltage.png"
    assert fields["photo"].get_content_type() == "image/png"
    png = fields["photo"].get_payload(decode=True)
    assert len(png) == 181551
    verify(decode(png))
    return png


def check_edit(path, png):
    """Check the editMessageMedia body against the sent PNG."""
    fields = parse_multipart(path)
    assert list(fields) == ["chat_id", "message_id", "media", "photo"]
    assert fields["chat_id"].get_payload(decode=True) == b"-123"
    assert fields["message_id"].get_payload(decode=True) == b"42"
    assert json.loads(fields["media"].get_payload(decode=True)) == {
        "type": "photo",
        "media": "attach://photo",
        "caption": "Напруга",
    }
    assert fields["photo"].get_payload(decode=True) == png


def main():
    """Compile a synthetic fixture; no HTTP, credentials, or persistent
    output.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        exe = pathlib.Path(tmp) / "photo"
        body = pathlib.Path(tmp) / "multipart.bin"
        edit = pathlib.Path(tmp) / "edit.bin"
        build_program(args.cxx, FIXTURE, exe)
        subprocess.run([str(exe), str(body), str(edit)], check=True)
        check_edit(edit, check_send(body))
    print("Independent multipart decode: PASS (fields and exact PNG pixels)")


if __name__ == "__main__":
    main()
