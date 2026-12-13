"""Independently parse the offline Ukrainian dashboard."""

import argparse
import pathlib
import subprocess
import sys
import tempfile
from html.parser import HTMLParser

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from host_build import CppTest, build_program  # noqa: E402


class Page(HTMLParser):
    """Collect text and reject active/external content or invalid nesting."""

    def __init__(self):
        """Start with an empty tag stack and no collected text."""
        super().__init__()
        self.stack = []
        self.text = []
        self.values = []
        self.lang = None

    def handle_starttag(self, tag, attrs):
        """Reject active content and remember the open tag."""
        assert tag not in {"script", "iframe", "form", "link", "img", "object"}
        assert not any(
            k.startswith("on") or k in {"src", "href"} for k, _ in attrs
        )
        if tag == "html":
            self.lang = dict(attrs).get("lang")
        if tag != "meta":
            self.stack.append(tag)

    def handle_endtag(self, tag):
        """Check that tags close in the order they were opened."""
        assert self.stack and self.stack.pop() == tag

    def handle_data(self, data):
        """Collect visible text for later checks."""
        if self.stack and self.stack[-1] == "strong":
            self.values.append(data)
        if not self.stack or self.stack[-1] != "style":
            self.text.append(data)


def check(path, values, required, forbidden):
    """Verify phase text, language and selected state labels."""
    page = Page()
    page.feed(path.read_text(encoding="utf-8"))
    page.close()
    assert not page.stack and page.lang == "uk"
    assert page.values == values
    text = " ".join(page.text)
    for value in required:
        assert value in text
    for value in forbidden:
        assert value not in text


FIXTURE = CppTest(
    "status_html_fixture",
    includes=(
        "local_management",
        "shelly_rpc",
        "power_core",
        "network_policy",
        "energy_schedule",
    ),
    sources=("components/local_management/status_html.cpp",),
)
# Page name -> (expected voltages, text that must appear, text that
# must not appear).
EXPECTED_PAGES = {
    "normal": (
        ["230.2", "0.0", "--"],
        [
            "Не всі фази",
            "За графіком немає світла",
            "123456",
            "90.0",
            "Вік знімка ресурсів, мс",
        ],
        [],
    ),
    "denied": (
        ["--"] * 3,
        ["Немає даних", "Екстрені відключення"],
        ["Не всі фази", "За графіком немає світла", "123456"],
    ),
    "stale": (
        ["--"] * 3,
        ["Немає даних"],
        ["123456", "Вік знімка ресурсів, мс"],
    ),
    "zero": (
        ["--"] * 3,
        [
            "Частка найбільшого вільного блока RAM, % --",
            "Вік знімка ресурсів, мс 0",
        ],
        ["123456"],
    ),
}


def main():
    """Compile temporary fixture and parse emitted pages."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        tmp = pathlib.Path(directory)
        exe = tmp / "fixture"
        build_program(args.cxx, FIXTURE, exe)
        pages = {name: tmp / f"{name}.html" for name in EXPECTED_PAGES}
        subprocess.run([str(exe), *map(str, pages.values())], check=True)
        for name, expected in EXPECTED_PAGES.items():
            check(pages[name], *expected)
    print(
        "Dashboard HTML parser: PASS (language, nesting, null/zero, "
        "forecast, no active content)"
    )


if __name__ == "__main__":
    main()
