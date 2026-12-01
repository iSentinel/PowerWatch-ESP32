"""Independently parse the offline multipart body and its PNG payload."""
import argparse
import json
import pathlib
import subprocess
import tempfile
from email import policy
from email.parser import BytesParser

from voltage_report_test import decode, verify

ROOT = pathlib.Path(__file__).resolve().parents[1]


def main():
    """Compile a synthetic fixture; no HTTP, credentials, or persistent output."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        exe = pathlib.Path(tmp) / "photo"
        body = pathlib.Path(tmp) / "multipart.bin"
        subprocess.run([
            args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-Icomponents/report_graphics/include",
            "components/report_graphics/indexed_png.cpp",
            "components/report_graphics/report_font.cpp",
            "components/report_graphics/voltage_report.cpp",
            "components/report_graphics/photo_multipart.cpp",
            "tests/photo_multipart_fixture.cpp", "-o", str(exe),
        ], cwd=ROOT, check=True)
        edit = pathlib.Path(tmp) / "edit.bin"
        subprocess.run([str(exe), str(body), str(edit)], check=True)
        message = BytesParser(policy=policy.default).parsebytes(
            b"Content-Type: multipart/form-data; "
            b"boundary=PowerWatch-V5-Report-7f3a4c9e\r\n"
            b"MIME-Version: 1.0\r\n\r\n" + body.read_bytes()
        )
        assert message.is_multipart() and not message.defects
        parts = list(message.iter_parts())
        assert [p.get_param("name", header="content-disposition") for p in parts] == [
            "chat_id", "caption", "photo"
        ]
        assert parts[0].get_payload(decode=True) == b"-123"
        assert parts[1].get_payload(decode=True).decode("utf-8") == "Напруга"
        assert parts[2].get_filename() == "voltage.png"
        assert parts[2].get_content_type() == "image/png"
        png = parts[2].get_payload(decode=True)
        assert len(png) == 181551
        verify(decode(png))
        edited = BytesParser(policy=policy.default).parsebytes(
            b"Content-Type: multipart/form-data; "
            b"boundary=PowerWatch-V5-Report-7f3a4c9e\r\n"
            b"MIME-Version: 1.0\r\n\r\n" + edit.read_bytes()
        )
        assert edited.is_multipart() and not edited.defects
        fields = {p.get_param("name", header="content-disposition"): p
                  for p in edited.iter_parts()}
        assert list(fields) == ["chat_id", "message_id", "media", "photo"]
        assert fields["chat_id"].get_payload(decode=True) == b"-123"
        assert fields["message_id"].get_payload(decode=True) == b"42"
        assert json.loads(fields["media"].get_payload(decode=True)) == {
            "type": "photo", "media": "attach://photo", "caption": "Напруга"
        }
        assert fields["photo"].get_payload(decode=True) == png
    print("Independent multipart decode: PASS (fields and exact PNG pixels)")


if __name__ == "__main__":
    main()
