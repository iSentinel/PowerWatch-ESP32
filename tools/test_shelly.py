#!/usr/bin/env python3
"""Host tests built against the same cJSON source as the pinned ESP-IDF.

These tests need the cJSON folder from an ESP-IDF checkout, so they are
kept apart from tools/test.py. CI runs them inside the ESP-IDF image:

    python3 tools/test_shelly.py --cjson-dir "$IDF_PATH/components/json/cJSON"
"""

import argparse
import dataclasses
import pathlib
import subprocess
import tempfile

from host_build import ROOT, CppTest, build_and_run

# Placeholder for the cJSON header folder; replaced at run time.
CJSON = "<cjson>"
CRYPTO = ("-l:libcrypto.so.3",)
POWER_STATE = "components/power_core/power_state.cpp"
KYIV_TIME = "components/energy_schedule/kyiv_time.cpp"
BOT_REPLY = "components/telegram_policy/bot_reply.cpp"
SHELLY_DECODE = "components/shelly_rpc/shelly_decode.cpp"
SHELLY_DIGEST = "components/shelly_rpc/shelly_digest.cpp"
REPORT_SOURCES = (
    "components/report_graphics/indexed_png.cpp",
    "components/report_graphics/report_font.cpp",
    "components/report_graphics/voltage_report.cpp",
    "components/report_graphics/photo_multipart.cpp",
)

# Each entry: (test, True if the test links the cJSON object).
CJSON_TESTS = (
    (
        CppTest(
            "shelly_decode_test",
            includes=(CJSON, "power_core", "shelly_rpc"),
            sources=(POWER_STATE, SHELLY_DECODE),
            timeout=10,
        ),
        True,
    ),
    (
        CppTest(
            "shelly_transport_test",
            includes=(
                "pw_common",
                "tests/mock_sdk",
                CJSON,
                "power_core",
                "network_policy",
                "shelly_rpc",
            ),
            sources=(
                POWER_STATE,
                SHELLY_DECODE,
                "components/shelly_rpc/shelly_transport.cpp",
                SHELLY_DIGEST,
            ),
            libs=CRYPTO,
            timeout=10,
        ),
        True,
    ),
    (
        CppTest(
            "shelly_digest_test",
            includes=(
                "pw_common",
                "shelly_rpc",
            ),
            sources=(SHELLY_DIGEST,),
            libs=CRYPTO,
            timeout=10,
        ),
        False,
    ),
    (
        CppTest(
            "measurement_runtime_test",
            includes=("pw_common", "shelly_rpc", "power_core"),
            sources=(POWER_STATE,),
            timeout=10,
        ),
        False,
    ),
    (
        CppTest(
            "bot_reply_test",
            includes=(CJSON, "power_core", "telegram_policy"),
            sources=(BOT_REPLY,),
            timeout=10,
        ),
        True,
    ),
    (
        CppTest(
            "bot_commands_test",
            includes=(
                CJSON,
                "pw_common",
                "power_core",
                "network_policy",
                "shelly_rpc",
                "telegram_policy",
            ),
            sources=(POWER_STATE, BOT_REPLY),
            timeout=10,
        ),
        True,
    ),
    (
        CppTest(
            "delivery_chain_test",
            includes=(
                CJSON,
                "power_core",
                "network_policy",
                "shelly_rpc",
                "telegram_policy",
                "energy_schedule",
            ),
            sources=(POWER_STATE, BOT_REPLY, KYIV_TIME),
            timeout=10,
        ),
        True,
    ),
    (
        CppTest(
            "telegram_runtime_test",
            includes=(
                "tests/mock_sdk",
                CJSON,
                "pw_common",
                "power_core",
                "network_policy",
                "shelly_rpc",
                "telegram_policy",
                "energy_schedule",
                "report_graphics",
            ),
            sources=(
                POWER_STATE,
                BOT_REPLY,
                KYIV_TIME,
                *REPORT_SOURCES,
                "components/telegram_policy/bot_post.cpp",
                "components/telegram_policy/delivery_nvs.cpp",
                "components/telegram_policy/telegram_profile.cpp",
                "components/telegram_policy/voltage_csv.cpp",
                "components/telegram_policy/voltage_day.cpp",
            ),
            timeout=10,
        ),
        True,
    ),
    (
        CppTest(
            "media_chain_test",
            includes=(
                CJSON,
                "power_core",
                "network_policy",
                "shelly_rpc",
                "telegram_policy",
                "report_graphics",
            ),
            sources=(POWER_STATE, BOT_REPLY, *REPORT_SOURCES),
            timeout=20,
        ),
        True,
    ),
)


def parse_args() -> argparse.Namespace:
    """Read the command-line options."""
    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument(
        "--cjson-dir",
        type=pathlib.Path,
        required=True,
        help="folder with cJSON.c and cJSON.h from ESP-IDF",
    )
    parser.add_argument(
        "--cxx", default="g++", help="C++ compiler to use (default: g++)"
    )
    parser.add_argument(
        "--cc", default="gcc", help="C compiler for cJSON (default: gcc)"
    )
    return parser.parse_args()


def with_cjson(test: CppTest, cjson_dir: pathlib.Path) -> CppTest:
    """Return a copy of the test with the real cJSON header folder."""
    includes = tuple(
        str(cjson_dir) if folder == CJSON else folder
        for folder in test.includes
    )
    return dataclasses.replace(test, includes=includes)


def main() -> None:
    """Compile cJSON once, then build and run every test that needs it."""
    args = parse_args()
    cjson_dir = args.cjson_dir.resolve()
    with tempfile.TemporaryDirectory() as directory:
        work_dir = pathlib.Path(directory)
        cjson_object = work_dir / "cJSON.o"
        subprocess.run(
            [
                args.cc,
                "-std=c99",
                "-c",
                str(cjson_dir / "cJSON.c"),
                "-o",
                str(cjson_object),
            ],
            cwd=ROOT,
            check=True,
        )
        for test, needs_cjson in CJSON_TESTS:
            objects = [str(cjson_object)] if needs_cjson else []
            build_and_run(
                args.cxx, with_cjson(test, cjson_dir), work_dir, objects
            )


if __name__ == "__main__":
    main()
