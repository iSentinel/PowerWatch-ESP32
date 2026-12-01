"""Independent JSON check for a non-secret configuration inventory."""
import argparse
import json
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
KEYS = ("wifi", "shelly", "telegram", "healthchecks", "schedule")


def main():
    """Compile the fixture and check exact fields and freshness semantics."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        exe = pathlib.Path(directory) / "fixture"
        subprocess.run([
            args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-Icomponents/local_management/include",
            "components/local_management/configuration_view.cpp",
            "tests/configuration_view_fixture.cpp", "-o", str(exe),
        ], cwd=ROOT, check=True)
        lines = subprocess.check_output([str(exe)], text=True).splitlines()
    blank, valid, stale = map(json.loads, lines)
    for item in (blank, valid, stale):
        assert set(item) == {"schema", "configuration"} and item["schema"] == 1
        assert tuple(item["configuration"]) == KEYS
        for entry in item["configuration"].values():
            assert set(entry) == {"intent", "profile"}
    assert blank == stale
    assert all(v == {"intent": "unknown", "profile": "unknown"}
               for v in blank["configuration"].values())
    expected = (("enabled", "configured"), ("enabled", "missing"),
                ("disabled", "invalid"), ("unknown", "disabled"),
                ("disabled", "configured"))
    for key, (intent, profile) in zip(KEYS, expected):
        assert valid["configuration"][key] == {"intent": intent, "profile": profile}
    print("Configuration inventory: PASS (fixed schema, independent states, freshness, capacity)")


if __name__ == "__main__":
    main()
