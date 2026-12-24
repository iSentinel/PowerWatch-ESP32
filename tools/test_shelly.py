#!/usr/bin/env python3
"""Host test against the same cJSON source as the pinned ESP-IDF."""
import argparse
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]


def test_telegram_runtime(source, obj, tmp):
    """Exercise actual runtime, NVS adapter and SDK POST with synthetic I/O."""
    exe = pathlib.Path(tmp) / "telegram_runtime_test"
    subprocess.run([
        "g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
        "-Icomponents/pw_common/include",
        "-Itests/mock_sdk", "-I" + str(source),
        "-Icomponents/power_core/include", "-Icomponents/network_policy/include",
        "-Icomponents/shelly_rpc/include", "-Icomponents/telegram_policy/include", "-Icomponents/energy_schedule/include",
        "components/energy_schedule/kyiv_time.cpp",
        "components/power_core/power_state.cpp",
        "components/telegram_policy/bot_reply.cpp",
        "components/telegram_policy/bot_post.cpp",
        "components/telegram_policy/delivery_nvs.cpp",
        "components/telegram_policy/telegram_profile.cpp",
        "tests/telegram_runtime_test.cpp", str(obj), "-o", str(exe),
    ], cwd=ROOT, check=True)
    subprocess.run([str(exe)], check=True, timeout=10)


def test_media_chain(source, obj, tmp):
    """Exercise the independent media chain with real PNG/MIME and cJSON."""
    exe = pathlib.Path(tmp) / "media_chain_test"
    subprocess.run([
        "g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
        "-I" + str(source), "-Icomponents/power_core/include",
        "-Icomponents/network_policy/include", "-Icomponents/shelly_rpc/include",
        "-Icomponents/telegram_policy/include", "-Icomponents/report_graphics/include",
        "components/power_core/power_state.cpp",
        "components/telegram_policy/bot_reply.cpp",
        "components/report_graphics/indexed_png.cpp",
        "components/report_graphics/report_font.cpp",
        "components/report_graphics/voltage_report.cpp",
        "components/report_graphics/photo_multipart.cpp",
        "tests/media_chain_test.cpp", str(obj), "-o", str(exe),
    ], cwd=ROOT, check=True)
    subprocess.run([str(exe)], check=True, timeout=20)


def main():
    """Compile actual cJSON and firmware decoder in an isolated directory."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cjson-dir", type=pathlib.Path, required=True)
    args = parser.parse_args()
    source = args.cjson_dir.resolve()
    with tempfile.TemporaryDirectory() as tmp:
        obj = pathlib.Path(tmp) / "cJSON.o"
        exe = pathlib.Path(tmp) / "shelly_decode_test"
        subprocess.run(["gcc", "-std=c99", "-c", str(source / "cJSON.c"),
                        "-o", str(obj)], check=True)
        subprocess.run([
            "g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-I" + str(source), "-Icomponents/power_core/include",
            "-Icomponents/shelly_rpc/include", "components/power_core/power_state.cpp",
            "components/shelly_rpc/shelly_decode.cpp", "tests/shelly_decode_test.cpp",
            str(obj), "-o", str(exe),
        ], cwd=ROOT, check=True)
        subprocess.run([str(exe)], check=True, timeout=10)
        transport = pathlib.Path(tmp) / "shelly_transport_test"
        subprocess.run([
            "g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-Icomponents/pw_common/include",
            "-Itests/mock_sdk", "-I" + str(source),
            "-Icomponents/power_core/include", "-Icomponents/network_policy/include",
            "-Icomponents/shelly_rpc/include", "components/power_core/power_state.cpp",
            "components/shelly_rpc/shelly_decode.cpp",
            "components/shelly_rpc/shelly_transport.cpp", "components/shelly_rpc/shelly_digest.cpp",
            "tests/shelly_transport_test.cpp", str(obj), "-l:libcrypto.so.3", "-o", str(transport),
        ], cwd=ROOT, check=True)
        subprocess.run([str(transport)], check=True, timeout=10)
        digest = pathlib.Path(tmp) / "shelly_digest_test"
        subprocess.run([
            "g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-Icomponents/pw_common/include",
            "-Icomponents/shelly_rpc/include", "components/shelly_rpc/shelly_digest.cpp",
            "tests/shelly_digest_test.cpp", "-l:libcrypto.so.3", "-o", str(digest),
        ], cwd=ROOT, check=True)
        subprocess.run([str(digest)], check=True, timeout=10)
        runtime = pathlib.Path(tmp) / "measurement_runtime_test"
        subprocess.run([
            "g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-Icomponents/shelly_rpc/include", "-Icomponents/power_core/include",
            "components/power_core/power_state.cpp", "tests/measurement_runtime_test.cpp",
            "-o", str(runtime),
        ], cwd=ROOT, check=True)
        subprocess.run([str(runtime)], check=True, timeout=10)
        telegram = pathlib.Path(tmp) / "bot_reply_test"
        subprocess.run([
            "g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-I" + str(source), "-Icomponents/power_core/include",
            "-Icomponents/telegram_policy/include",
            "components/telegram_policy/bot_reply.cpp",
            "tests/bot_reply_test.cpp", str(obj), "-o", str(telegram),
        ], cwd=ROOT, check=True)
        subprocess.run([str(telegram)], check=True, timeout=10)
        commands = pathlib.Path(tmp) / "bot_commands_test"
        subprocess.run([
            "g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-I" + str(source), "-Icomponents/power_core/include",
            "-Icomponents/network_policy/include", "-Icomponents/shelly_rpc/include",
            "-Icomponents/telegram_policy/include",
            "components/power_core/power_state.cpp",
            "components/telegram_policy/bot_reply.cpp",
            "tests/bot_commands_test.cpp", str(obj), "-o", str(commands),
        ], cwd=ROOT, check=True)
        subprocess.run([str(commands)], check=True, timeout=10)
        chain = pathlib.Path(tmp) / "delivery_chain_test"
        subprocess.run([
            "g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-I" + str(source), "-Icomponents/power_core/include",
            "-Icomponents/network_policy/include", "-Icomponents/shelly_rpc/include",
            "-Icomponents/telegram_policy/include", "-Icomponents/energy_schedule/include",
        "components/energy_schedule/kyiv_time.cpp",
            "components/power_core/power_state.cpp",
            "components/telegram_policy/bot_reply.cpp",
            "tests/delivery_chain_test.cpp", str(obj), "-o", str(chain),
        ], cwd=ROOT, check=True)
        subprocess.run([str(chain)], check=True, timeout=10)
        test_telegram_runtime(source, obj, tmp)
        test_media_chain(source, obj, tmp)


if __name__ == "__main__":
    main()
