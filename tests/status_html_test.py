"""Independently parse the offline Ukrainian dashboard."""
import argparse
import pathlib
import subprocess
import tempfile
from html.parser import HTMLParser

ROOT = pathlib.Path(__file__).resolve().parents[1]


class Page(HTMLParser):
    """Collect text and reject active/external content or invalid nesting."""

    def __init__(self):
        super().__init__()
        self.stack = []
        self.text = []
        self.values = []
        self.lang = None

    def handle_starttag(self, tag, attrs):
        assert tag not in {"script", "iframe", "form", "link", "img", "object"}
        assert not any(k.startswith("on") or k in {"src", "href"} for k, _ in attrs)
        if tag == "html":
            self.lang = dict(attrs).get("lang")
        if tag != "meta":
            self.stack.append(tag)

    def handle_endtag(self, tag):
        assert self.stack and self.stack.pop() == tag

    def handle_data(self, data):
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


def main():
    """Compile temporary fixture and parse emitted pages."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        tmp = pathlib.Path(directory)
        exe = tmp / "fixture"
        subprocess.run([
            args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-Icomponents/local_management/include", "-Icomponents/shelly_rpc/include",
            "-Icomponents/power_core/include", "-Icomponents/network_policy/include",
            "-Icomponents/energy_schedule/include",
            "components/local_management/status_html.cpp",
            "tests/status_html_fixture.cpp", "-o", str(exe),
        ], cwd=ROOT, check=True)
        normal, denied = tmp / "normal.html", tmp / "denied.html"
        stale, zero = tmp / "stale.html", tmp / "zero.html"
        subprocess.run([str(exe), str(normal), str(denied), str(stale), str(zero)], check=True)
        check(normal, ["230.2", "0.0", "--"],
              ["Не всі фази", "За графіком немає світла", "123456", "90.0",
               "Вік знімка ресурсів, мс"], [])
        check(denied, ["--"]*3, ["Немає даних", "Екстрені відключення"],
              ["Не всі фази", "За графіком немає світла", "123456"])
        check(stale, ["--"]*3, ["Немає даних"], ["123456", "Вік знімка ресурсів, мс"])
        check(zero, ["--"]*3, ["Частка найбільшого вільного блока RAM, % --",
              "Вік знімка ресурсів, мс 0"], ["123456"])
    print("Dashboard HTML parser: PASS (language, nesting, null/zero, forecast, no active content)")


if __name__ == "__main__":
    main()
