#!/usr/bin/env python3
"""Compile and run host checks without installing dependencies."""
import argparse
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]


def main():
    """Run the pure C++ domain tests."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        executable = pathlib.Path(directory) / "power_state_test"
        command = [
            args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
            "-pedantic", "-Icomponents/power_core/include",
            "components/power_core/power_state.cpp",
            "tests/power_state_test.cpp", "-o", str(executable),
        ]
        try:
            subprocess.run(command, cwd=ROOT, check=True)
            subprocess.run([str(executable)], check=True)
            history = pathlib.Path(directory) / "voltage_history_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "tests/voltage_history_test.cpp", "-o", str(history),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history)], check=True)
            history_record = pathlib.Path(directory) / "history_record_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "tests/history_record_test.cpp", "-o", str(history_record),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_record)], check=True)
            history_stream = pathlib.Path(directory) / "history_stream_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "tests/history_stream_test.cpp", "-o", str(history_stream),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_stream)], check=True)
            history_header = pathlib.Path(directory) / "history_header_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "tests/history_header_test.cpp", "-o", str(history_header),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_header)], check=True)
            history_segment = pathlib.Path(directory) / "history_segment_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "tests/history_segment_test.cpp", "-o", str(history_segment),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_segment)], check=True)
            history_reader = pathlib.Path(directory) / "history_reader_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "tests/history_reader_test.cpp", "-o", str(history_reader),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_reader)], check=True)
            history_extent = pathlib.Path(directory) / "history_extent_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "tests/history_extent_test.cpp", "-o", str(history_extent),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_extent)], check=True)
            history_retention = pathlib.Path(directory) / "history_retention_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "tests/history_retention_test.cpp", "-o", str(history_retention),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_retention)], check=True)
            history_owner = pathlib.Path(directory) / "history_inspection_owner_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "tests/history_inspection_owner_test.cpp", "-o", str(history_owner),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_owner)], check=True)
            history_coordinator = pathlib.Path(directory) / "history_read_coordinator_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-pthread", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "tests/history_read_coordinator_test.cpp", "-o", str(history_coordinator),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_coordinator)], check=True, timeout=30)
            history_capacity = pathlib.Path(directory) / "history_reader_capacity_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-pthread", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "tests/history_reader_capacity_test.cpp", "-o", str(history_capacity),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_capacity)], check=True, timeout=30)
            history_session = pathlib.Path(directory) / "history_reader_session_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "tests/history_reader_session_test.cpp", "-o", str(history_session),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_session)], check=True, timeout=30)
            history_task = pathlib.Path(directory) / "history_read_task_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "tests/history_read_task_test.cpp", "-o", str(history_task),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_task)], check=True, timeout=30)
            history_close = pathlib.Path(directory) / "history_close_error_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "tests/history_close_error_test.cpp", "-o", str(history_close),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_close)], check=True, timeout=30)
            history_schedule = pathlib.Path(directory) / "history_step_schedule_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "tests/history_step_schedule_test.cpp", "-o", str(history_schedule),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_schedule)], check=True, timeout=30)
            history_service = pathlib.Path(directory) / "history_read_service_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "tests/history_read_service_test.cpp", "-o", str(history_service),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_service)], check=True, timeout=30)
            history_dispatch = pathlib.Path(directory) / "history_read_dispatch_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "tests/history_read_dispatch_test.cpp", "-o", str(history_dispatch),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_dispatch)], check=True, timeout=30)
            history_adapter = pathlib.Path(directory) / "history_task_adapter_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include", "-Itests/mock_sdk",
                "tests/history_task_adapter_test.cpp", "-o", str(history_adapter),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_adapter)], check=True, timeout=30)
            history_sdk = pathlib.Path(directory) / "history_sdk_task_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "-Icomponents/integration_runtime/include", "-Itests/mock_sdk",
                "tests/history_sdk_task_test.cpp", "-o", str(history_sdk),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_sdk)], check=True, timeout=30)
            history_memory = pathlib.Path(directory) / "history_memory_runtime_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "-Icomponents/integration_runtime/include", "-Itests/mock_sdk",
                "-Itests/history_sdk_compile/main",
                "tests/history_memory_runtime_test.cpp",
                "tests/history_sdk_compile/main/runtime_fixture.cpp",
                "-o", str(history_memory),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_memory)], check=True, timeout=30)
            history_entry = pathlib.Path(directory) / "history_runtime_entry_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/history_sdk_compile/main",
                "tests/history_runtime_entry_test.cpp",
                "tests/history_sdk_compile/main/runtime_entry.cpp",
                "-o", str(history_entry),
            ], cwd=ROOT, check=True)
            entry = subprocess.run([str(history_entry)], check=True, timeout=30,
                                   capture_output=True, text=True)
            print(entry.stdout, end="")
            if (entry.stdout.count("HISTORY_QA overall=PASS") != 1
                    or entry.stdout.count("HISTORY_QA overall=FAIL") != 1
                    or entry.stdout.count("HISTORY_QA case=") != 6):
                raise RuntimeError("history QA entry result mismatch")
            outage = pathlib.Path(directory) / "outage_policy_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "components/power_core/power_state.cpp",
                "tests/outage_policy_test.cpp", "-o", str(outage),
            ], cwd=ROOT, check=True)
            subprocess.run([str(outage)], check=True)
            monitor = pathlib.Path(directory) / "monitor_model_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/board_geek/include",
                "components/power_core/power_state.cpp",
                "components/board_geek/monitor_model.cpp",
                "tests/monitor_model_test.cpp", "-o", str(monitor),
            ], cwd=ROOT, check=True)
            subprocess.run([str(monitor)], check=True)
            raster = pathlib.Path(directory) / "monitor_raster_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/board_geek/include",
                "components/power_core/power_state.cpp",
                "components/board_geek/monitor_model.cpp",
                "components/board_geek/monitor_raster.cpp",
                "tests/monitor_raster_test.cpp", "-o", str(raster),
            ], cwd=ROOT, check=True)
            subprocess.run([str(raster)], check=True)
            controls = pathlib.Path(directory) / "monitor_controls_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/board_geek/include",
                "tests/monitor_controls_test.cpp", "-o", str(controls),
            ], cwd=ROOT, check=True)
            subprocess.run([str(controls)], check=True)
            diagnostics = pathlib.Path(directory) / "diagnostic_cadence_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "tests/diagnostic_cadence_test.cpp", "-o", str(diagnostics),
            ], cwd=ROOT, check=True)
            subprocess.run([str(diagnostics)], check=True)
            subprocess.run(["python3","tests/board_profile_test.py",
                            "--cxx",args.cxx], cwd=ROOT, check=True)
            messages = pathlib.Path(directory) / "message_policy_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/telegram_policy/include",
                "tests/message_policy_test.cpp", "-o", str(messages),
            ], cwd=ROOT, check=True)
            subprocess.run([str(messages)], check=True)
            cadence = pathlib.Path(directory) / "periodic_cadence_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/telegram_policy/include",
                "tests/periodic_cadence_test.cpp", "-o", str(cadence),
            ], cwd=ROOT, check=True)
            subprocess.run([str(cadence)], check=True)
            delivery = pathlib.Path(directory) / "delivery_transaction_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/telegram_policy/include",
                "tests/delivery_transaction_test.cpp", "-o", str(delivery),
            ], cwd=ROOT, check=True)
            subprocess.run([str(delivery)], check=True)
            tg_retry = pathlib.Path(directory) / "delivery_retry_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/telegram_policy/include",
                "tests/delivery_retry_test.cpp", "-o", str(tg_retry),
            ], cwd=ROOT, check=True)
            subprocess.run([str(tg_retry)], check=True)
            tg_record = pathlib.Path(directory) / "delivery_record_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/telegram_policy/include",
                "tests/delivery_record_test.cpp", "-o", str(tg_record),
            ], cwd=ROOT, check=True)
            subprocess.run([str(tg_record)], check=True)
            boot_rebind = pathlib.Path(directory) / "boot_rebind_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/telegram_policy/include",
                "tests/boot_rebind_test.cpp", "-o", str(boot_rebind),
            ], cwd=ROOT, check=True)
            subprocess.run([str(boot_rebind)], check=True)
            owner = pathlib.Path(directory) / "delivery_owner_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/telegram_policy/include",
                "tests/delivery_owner_test.cpp", "-o", str(owner),
            ], cwd=ROOT, check=True)
            subprocess.run([str(owner)], check=True)
            bot_request = pathlib.Path(directory) / "bot_request_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/telegram_policy/include",
                "tests/bot_request_test.cpp", "-o", str(bot_request),
            ], cwd=ROOT, check=True)
            subprocess.run([str(bot_request)], check=True)
            bot_post = pathlib.Path(directory) / "bot_post_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_sdk", "-Icomponents/power_core/include",
                "-Icomponents/telegram_policy/include",
                "-Icomponents/network_policy/include", "-Icomponents/shelly_rpc/include",
                "components/telegram_policy/bot_post.cpp",
                "tests/bot_post_test.cpp", "-o", str(bot_post),
            ], cwd=ROOT, check=True)
            subprocess.run([str(bot_post)], check=True)
            telegram_profile = pathlib.Path(directory) / "telegram_profile_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_sdk", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include", "-Icomponents/telegram_policy/include",
                "components/telegram_policy/telegram_profile.cpp",
                "tests/telegram_profile_test.cpp", "-o", str(telegram_profile),
            ], cwd=ROOT, check=True)
            subprocess.run([str(telegram_profile)], check=True)
            subprocess.run(["python3","tests/telegram_provision_test.py"], cwd=ROOT, check=True)
            voltage_text = pathlib.Path(directory) / "voltage_text_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/telegram_policy/include",
                "components/power_core/power_state.cpp",
                "tests/voltage_text_test.cpp", "-o", str(voltage_text),
            ], cwd=ROOT, check=True)
            subprocess.run([str(voltage_text)], check=True)
            periodic_measurement = pathlib.Path(directory) / "periodic_measurement_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/telegram_policy/include",
                "components/power_core/power_state.cpp",
                "tests/periodic_measurement_test.cpp", "-o", str(periodic_measurement),
            ], cwd=ROOT, check=True)
            subprocess.run([str(periodic_measurement)], check=True)
            delivery_nvs = pathlib.Path(directory) / "delivery_nvs_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-pthread", "-Itests/mock_sdk",
                "-Icomponents/power_core/include",
                "-Icomponents/telegram_policy/include",
                "components/telegram_policy/delivery_nvs.cpp",
                "tests/delivery_nvs_test.cpp", "-o", str(delivery_nvs),
            ], cwd=ROOT, check=True)
            subprocess.run([str(delivery_nvs)], check=True)
            button = pathlib.Path(directory) / "button_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "tests/button_test.cpp", "-o", str(button),
            ], cwd=ROOT, check=True)
            subprocess.run([str(button)], check=True)
            settings = pathlib.Path(directory) / "settings_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/settings/include",
                "tests/settings_test.cpp", "-o", str(settings),
            ], cwd=ROOT, check=True)
            subprocess.run([str(settings)], check=True)
            wifi = pathlib.Path(directory) / "wifi_policy_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "tests/wifi_policy_test.cpp", "-o", str(wifi),
            ], cwd=ROOT, check=True)
            subprocess.run([str(wifi)], check=True)
            credentials = pathlib.Path(directory) / "wifi_credentials_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "tests/wifi_credentials_test.cpp", "-o", str(credentials),
            ], cwd=ROOT, check=True)
            subprocess.run([str(credentials)], check=True)
            record = pathlib.Path(directory) / "wifi_record_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "tests/wifi_record_test.cpp", "-o", str(record),
            ], cwd=ROOT, check=True)
            subprocess.run([str(record)], check=True)
            subprocess.run(["python3", "tests/provision_wifi_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/hybrid_provision_test.py"], cwd=ROOT, check=True)
            scheduler = pathlib.Path(directory) / "service_scheduler_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/integration_policy/include",
                "tests/service_scheduler_test.cpp", "-o", str(scheduler),
            ], cwd=ROOT, check=True)
            subprocess.run([str(scheduler)], check=True)
            https = pathlib.Path(directory) / "https_policy_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/integration_policy/include",
                "tests/https_policy_test.cpp", "-o", str(https),
            ], cwd=ROOT, check=True)
            subprocess.run([str(https)], check=True)
            retry = pathlib.Path(directory) / "retry_after_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/integration_policy/include",
                "tests/retry_after_test.cpp", "-o", str(retry),
            ], cwd=ROOT, check=True)
            subprocess.run([str(retry)], check=True)
            heartbeat = pathlib.Path(directory) / "heartbeat_policy_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/integration_policy/include",
                "tests/heartbeat_policy_test.cpp", "-o", str(heartbeat),
            ], cwd=ROOT, check=True)
            subprocess.run([str(heartbeat)], check=True)
            reply = pathlib.Path(directory) / "reply_token_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/integration_policy/include",
                "tests/reply_token_test.cpp", "-o", str(reply),
            ], cwd=ROOT, check=True)
            subprocess.run([str(reply)], check=True)
            dispatch = pathlib.Path(directory) / "dispatch_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/integration_policy/include",
                "tests/dispatch_test.cpp", "-o", str(dispatch),
            ], cwd=ROOT, check=True)
            subprocess.run([str(dispatch)], check=True)
            clock = pathlib.Path(directory) / "clock_policy_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "tests/clock_policy_test.cpp", "-o", str(clock),
            ], cwd=ROOT, check=True)
            subprocess.run([str(clock)], check=True)
            qualified_time = pathlib.Path(directory) / "qualified_time_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "tests/qualified_time_test.cpp", "-o", str(qualified_time),
            ], cwd=ROOT, check=True)
            subprocess.run([str(qualified_time)], check=True)
            adapter = pathlib.Path(directory) / "https_adapter_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_sdk",
                "-Icomponents/integration_policy/include",
                "-Icomponents/https_transport/include",
                "-Icomponents/integration_runtime/include",
                "components/https_transport/https_transport.cpp",
                "tests/https_adapter_test.cpp", "-o", str(adapter),
            ], cwd=ROOT, check=True)
            subprocess.run([str(adapter)], check=True)
            mailbox = pathlib.Path(directory) / "transport_mailbox_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-pthread",
                "-Icomponents/integration_policy/include",
                "-Icomponents/integration_runtime/include",
                "tests/transport_mailbox_test.cpp", "-o", str(mailbox),
            ], cwd=ROOT, check=True)
            subprocess.run([str(mailbox)], check=True, timeout=20)
            supervisor = pathlib.Path(directory) / "runtime_supervisor_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/integration_policy/include",
                "-Icomponents/integration_runtime/include",
                "tests/runtime_supervisor_test.cpp", "-o", str(supervisor),
            ], cwd=ROOT, check=True)
            subprocess.run([str(supervisor)], check=True)
            ping = pathlib.Path(directory) / "ping_policy_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "tests/ping_policy_test.cpp", "-o", str(ping),
            ], cwd=ROOT, check=True)
            subprocess.run([str(ping)], check=True)
            readiness = pathlib.Path(directory) / "network_readiness_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "tests/network_readiness_test.cpp", "-o", str(readiness),
            ], cwd=ROOT, check=True)
            subprocess.run([str(readiness)], check=True)
            icmp = pathlib.Path(directory) / "icmp_packet_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "tests/icmp_packet_test.cpp", "-o", str(icmp),
            ], cwd=ROOT, check=True)
            subprocess.run([str(icmp)], check=True)
            subnet = pathlib.Path(directory) / "local_subnet_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "tests/local_subnet_test.cpp", "-o", str(subnet),
            ], cwd=ROOT, check=True)
            subprocess.run([str(subnet)], check=True)
            ping_runtime = pathlib.Path(directory) / "ping_runtime_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "tests/ping_runtime_test.cpp", "-o", str(ping_runtime),
            ], cwd=ROOT, check=True)
            subprocess.run([str(ping_runtime)], check=True)
            ping_snapshot = pathlib.Path(directory) / "ping_snapshot_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "tests/ping_snapshot_test.cpp", "-o", str(ping_snapshot),
            ], cwd=ROOT, check=True)
            subprocess.run([str(ping_snapshot)], check=True)
            shelly_health = pathlib.Path(directory) / "shelly_health_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include",
                "-Icomponents/integration_policy/include",
                "tests/shelly_health_test.cpp", "-o", str(shelly_health),
            ], cwd=ROOT, check=True)
            subprocess.run([str(shelly_health)], check=True)
            pair = pathlib.Path(directory) / "paired_ping_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "tests/paired_ping_test.cpp", "-o", str(pair),
            ], cwd=ROOT, check=True)
            subprocess.run([str(pair)], check=True)
            hybrid = pathlib.Path(directory) / "hybrid_monitor_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include",
                "-Icomponents/shelly_rpc/include",
                "-Icomponents/integration_policy/include",
                "components/power_core/power_state.cpp",
                "tests/hybrid_monitor_test.cpp", "-o", str(hybrid),
            ], cwd=ROOT, check=True)
            subprocess.run([str(hybrid)], check=True)
            profile = pathlib.Path(directory) / "hybrid_profile_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_sdk", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/integration_policy/include",
                "-Icomponents/integration_runtime/include",
                "components/integration_runtime/hybrid_nvs.cpp",
                "tests/hybrid_profile_test.cpp", "-o", str(profile),
            ], cwd=ROOT, check=True)
            subprocess.run([str(profile)], check=True)
            credentials = pathlib.Path(directory) / "shelly_profile_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_sdk", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "components/shelly_rpc/shelly_profile.cpp",
                "components/shelly_rpc/shelly_digest.cpp",
                "tests/shelly_profile_test.cpp", "-o", str(credentials),
            ], cwd=ROOT, check=True)
            subprocess.run([str(credentials)], check=True)
            local = pathlib.Path(directory) / "local_hybrid_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_sdk", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/integration_policy/include",
                "-Icomponents/integration_runtime/include",
                "components/shelly_rpc/shelly_profile.cpp",
                "components/shelly_rpc/shelly_digest.cpp",
                "tests/local_hybrid_test.cpp", "-o", str(local),
            ], cwd=ROOT, check=True)
            subprocess.run([str(local)], check=True)
            hybrid_runtime = pathlib.Path(directory) / "hybrid_supervisor_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/integration_policy/include",
                "-Icomponents/integration_runtime/include",
                "components/power_core/power_state.cpp",
                "tests/hybrid_supervisor_test.cpp", "-o", str(hybrid_runtime),
            ], cwd=ROOT, check=True)
            subprocess.run([str(hybrid_runtime)], check=True)
            power_runtime = pathlib.Path(directory) / "power_check_runtime_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/integration_policy/include",
                "-Icomponents/integration_runtime/include",
                "components/power_core/power_state.cpp",
                "tests/power_check_runtime_test.cpp", "-o", str(power_runtime),
            ], cwd=ROOT, check=True)
            subprocess.run([str(power_runtime)], check=True)
            telegram_worker = pathlib.Path(directory) / "telegram_lifecycle_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/telegram_policy/include",
                "-Icomponents/integration_runtime/include",
                "tests/telegram_lifecycle_test.cpp", "-o", str(telegram_worker),
            ], cwd=ROOT, check=True)
            subprocess.run([str(telegram_worker)], check=True)
            arbiter = pathlib.Path(directory) / "outbound_lease_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-pthread", "-Icomponents/integration_runtime/include",
                "tests/outbound_lease_test.cpp", "-o", str(arbiter),
            ], cwd=ROOT, check=True)
            subprocess.run([str(arbiter)], check=True)
            schedule = pathlib.Path(directory) / "energy_schedule_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/energy_schedule/include",
                "components/energy_schedule/energy_schedule.cpp",
                "tests/energy_schedule_test.cpp", "-o", str(schedule),
            ], cwd=ROOT, check=True)
            subprocess.run([str(schedule)], check=True)
            schedule_cache = pathlib.Path(directory) / "schedule_cache_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/energy_schedule/include",
                "components/energy_schedule/energy_schedule.cpp",
                "components/energy_schedule/schedule_cache.cpp",
                "tests/schedule_cache_test.cpp", "-o", str(schedule_cache),
            ], cwd=ROOT, check=True)
            subprocess.run([str(schedule_cache)], check=True)
            subprocess.run(["python3","tests/kyiv_time_test.py",
                            "--cxx",args.cxx], cwd=ROOT, check=True)
            local_schedule = pathlib.Path(directory) / "local_schedule_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/energy_schedule/include",
                "components/energy_schedule/energy_schedule.cpp",
                "components/energy_schedule/kyiv_time.cpp",
                "components/energy_schedule/local_schedule.cpp",
                "tests/local_schedule_test.cpp", "-o", str(local_schedule),
            ], cwd=ROOT, check=True)
            subprocess.run([str(local_schedule)], check=True)
            yasno = pathlib.Path(directory) / "yasno_day_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/energy_schedule/include",
                "components/energy_schedule/energy_schedule.cpp",
                "components/energy_schedule/kyiv_time.cpp",
                "components/energy_schedule/yasno_day.cpp",
                "tests/yasno_day_test.cpp", "-o", str(yasno),
            ], cwd=ROOT, check=True)
            subprocess.run([str(yasno)], check=True)
            batch = pathlib.Path(directory) / "yasno_batch_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/energy_schedule/include",
                "components/energy_schedule/energy_schedule.cpp",
                "components/energy_schedule/schedule_cache.cpp",
                "components/energy_schedule/kyiv_time.cpp",
                "components/energy_schedule/yasno_day.cpp",
                "components/energy_schedule/yasno_batch.cpp",
                "tests/yasno_batch_test.cpp", "-o", str(batch),
            ], cwd=ROOT, check=True)
            subprocess.run([str(batch)], check=True)
            schedule_profile = pathlib.Path(directory) / "schedule_profile_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/energy_schedule/include",
                "components/energy_schedule/energy_schedule.cpp",
                "components/energy_schedule/schedule_profile.cpp",
                "tests/schedule_profile_test.cpp", "-o", str(schedule_profile),
            ], cwd=ROOT, check=True)
            subprocess.run([str(schedule_profile)], check=True)
            status = pathlib.Path(directory) / "device_status_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/energy_schedule/include", "-Icomponents/local_management/include",
                "components/power_core/power_state.cpp",
                "components/energy_schedule/energy_schedule.cpp",
                "components/energy_schedule/schedule_cache.cpp",
                "components/local_management/device_status.cpp",
                "tests/device_status_test.cpp", "-o", str(status),
            ], cwd=ROOT, check=True)
            subprocess.run([str(status)], check=True)
            resources = pathlib.Path(directory) / "resource_diagnostics_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/energy_schedule/include", "-Icomponents/local_management/include",
                "tests/resource_diagnostics_test.cpp", "-o", str(resources),
            ], cwd=ROOT, check=True)
            subprocess.run([str(resources)], check=True)
            subprocess.run(["python3","tests/status_json_test.py",
                            "--cxx",args.cxx], cwd=ROOT, check=True)
            subprocess.run(["python3","tests/status_csv_test.py",
                            "--cxx",args.cxx], cwd=ROOT, check=True)
            subprocess.run(["python3","tests/history_csv_test.py",
                            "--cxx",args.cxx], cwd=ROOT, check=True, timeout=30)
            history_export = pathlib.Path(directory) / "history_export_snapshot_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include",
                "-Icomponents/local_management/include",
                "tests/history_export_snapshot_test.cpp", "-o", str(history_export),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_export)], check=True, timeout=30)
            history_export_session = pathlib.Path(directory) / "history_export_session_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/network_policy/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/energy_schedule/include", "-Icomponents/local_management/include",
                "components/local_management/read_session.cpp",
                "tests/history_export_session_test.cpp", "-o", str(history_export_session),
            ], cwd=ROOT, check=True)
            subprocess.run([str(history_export_session)], check=True, timeout=30)
            subprocess.run(["python3","tests/configuration_view_test.py",
                            "--cxx",args.cxx], cwd=ROOT, check=True)
            subprocess.run(["python3","tests/ha_voltage_test.py",
                            "--cxx",args.cxx], cwd=ROOT, check=True)
            espnow_voltage = pathlib.Path(directory) / "espnow_voltage_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic",
                *[f"-Icomponents/{name}/include" for name in (
                    "espnow_projection", "local_management", "network_policy",
                    "power_core", "shelly_rpc", "energy_schedule")],
                "components/espnow_projection/espnow_voltage.cpp",
                "tests/espnow_voltage_test.cpp", "-o", str(espnow_voltage),
            ], cwd=ROOT, check=True)
            subprocess.run([str(espnow_voltage)], check=True)
            espnow_receiver = pathlib.Path(directory) / "espnow_receiver_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic",
                *[f"-Icomponents/{name}/include" for name in (
                    "espnow_projection", "local_management", "network_policy",
                    "power_core", "shelly_rpc", "energy_schedule")],
                "components/espnow_projection/espnow_voltage.cpp",
                "components/espnow_projection/espnow_receiver.cpp",
                "components/espnow_projection/espnow_smoke.cpp",
                "components/espnow_projection/espnow_session.cpp",
                "tests/espnow_receiver_test.cpp", "-o", str(espnow_receiver),
            ], cwd=ROOT, check=True)
            subprocess.run([str(espnow_receiver)], check=True)
            espnow_session = pathlib.Path(directory) / "espnow_session_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic",
                *[f"-Icomponents/{name}/include" for name in (
                    "espnow_projection", "local_management", "network_policy",
                    "power_core", "shelly_rpc", "energy_schedule")],
                "components/espnow_projection/espnow_session.cpp",
                "tests/espnow_session_test.cpp", "-o", str(espnow_session),
            ], cwd=ROOT, check=True)
            subprocess.run([str(espnow_session)], check=True)
            subprocess.run(["python3", "tests/espnow_checkpoint_test.py",
                            "--cxx", args.cxx], cwd=ROOT, check=True)
            ha_startup = pathlib.Path(directory) / "ha_startup_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Wformat", "-Werror=format-security",
                *[f"-Icomponents/{name}/include" for name in (
                    "ha_projection", "local_management", "network_policy",
                    "power_core", "shelly_rpc", "energy_schedule")],
                "components/ha_projection/ha_voltage.cpp",
                "components/ha_projection/ha_startup.cpp",
                "tests/ha_startup_test.cpp", "-o", str(ha_startup),
            ], cwd=ROOT, check=True)
            subprocess.run([str(ha_startup)], check=True)
            ha_connection = pathlib.Path(directory) / "ha_connection_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Wformat", "-Werror=format-security", "-pthread",
                *[f"-Icomponents/{name}/include" for name in (
                    "ha_projection", "local_management", "network_policy",
                    "power_core", "shelly_rpc", "energy_schedule")],
                "components/ha_projection/ha_voltage.cpp",
                "components/ha_projection/ha_startup.cpp",
                "components/ha_projection/ha_periodic.cpp",
                "components/ha_projection/ha_qa_smoke.cpp",
                "components/ha_projection/mqtt_confirmation.cpp",
                "components/ha_projection/mqtt_events.cpp",
                "components/ha_projection/mqtt_dispatch.cpp",
                "tests/ha_connection_test.cpp", "-o", str(ha_connection),
            ], cwd=ROOT, check=True)
            subprocess.run([str(ha_connection)], check=True)
            mqtt_confirmation = pathlib.Path(directory) / "mqtt_confirmation_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                *[f"-Icomponents/{name}/include" for name in (
                    "ha_projection", "local_management", "network_policy",
                    "power_core", "shelly_rpc", "energy_schedule")],
                "components/ha_projection/mqtt_confirmation.cpp",
                "tests/mqtt_confirmation_test.cpp", "-o", str(mqtt_confirmation),
            ], cwd=ROOT, check=True)
            subprocess.run([str(mqtt_confirmation)], check=True)
            mqtt_events = pathlib.Path(directory) / "mqtt_events_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-pthread", "-Icomponents/ha_projection/include",
                "components/ha_projection/mqtt_events.cpp",
                "tests/mqtt_events_test.cpp", "-o", str(mqtt_events),
            ], cwd=ROOT, check=True)
            subprocess.run([str(mqtt_events)], check=True)
            mqtt_sdk = pathlib.Path(directory) / "mqtt_sdk_events_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-pthread", "-Itests/mock_sdk",
                "-Icomponents/ha_projection/include",
                "components/ha_projection/mqtt_events.cpp",
                "components/ha_projection/mqtt_sdk_events.cpp",
                "tests/mqtt_sdk_events_test.cpp", "-o", str(mqtt_sdk),
            ], cwd=ROOT, check=True)
            subprocess.run([str(mqtt_sdk)], check=True)
            mqtt_qa = pathlib.Path(directory) / "mqtt_sdk_qa_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-pthread", "-Itests/mock_sdk",
                "-Icomponents/ha_projection/include",
                "components/ha_projection/mqtt_events.cpp",
                "components/ha_projection/mqtt_sdk_events.cpp",
                "components/ha_projection/mqtt_sdk_qa.cpp",
                "tests/mqtt_sdk_qa_test.cpp", "-o", str(mqtt_qa),
            ], cwd=ROOT, check=True)
            subprocess.run([str(mqtt_qa)], check=True)
            subprocess.run(["python3","tests/status_html_test.py",
                            "--cxx",args.cxx], cwd=ROOT, check=True)
            route = pathlib.Path(directory) / "read_route_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/energy_schedule/include", "-Icomponents/local_management/include",
                "components/local_management/status_json.cpp",
                "components/local_management/status_html.cpp",
                "components/local_management/read_route.cpp",
                "tests/read_route_test.cpp", "-o", str(route),
            ], cwd=ROOT, check=True)
            subprocess.run([str(route)], check=True)
            snapshot = pathlib.Path(directory) / "status_snapshot_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-pthread", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/energy_schedule/include", "-Icomponents/local_management/include",
                "components/local_management/status_snapshot.cpp",
                "tests/status_snapshot_test.cpp", "-o", str(snapshot),
            ], cwd=ROOT, check=True)
            subprocess.run([str(snapshot)], check=True, timeout=20)
            subprocess.run(["python3","tests/read_response_test.py",
                            "--cxx",args.cxx], cwd=ROOT, check=True)
            session = pathlib.Path(directory) / "read_session_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/energy_schedule/include", "-Icomponents/local_management/include",
                "components/local_management/read_session.cpp",
                "tests/read_session_test.cpp", "-o", str(session),
            ], cwd=ROOT, check=True)
            subprocess.run([str(session)], check=True)
            exchange = pathlib.Path(directory) / "read_exchange_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/energy_schedule/include", "-Icomponents/local_management/include",
                "components/local_management/read_session.cpp",
                "components/local_management/read_response.cpp",
                "components/local_management/read_route.cpp",
                "components/local_management/status_snapshot.cpp",
                "components/local_management/status_html.cpp",
                "components/local_management/status_json.cpp",
                "tests/read_exchange_test.cpp", "-o", str(exchange),
            ], cwd=ROOT, check=True)
            subprocess.run([str(exchange)], check=True)
            request = pathlib.Path(directory) / "read_request_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/local_management/include",
                "components/local_management/read_request.cpp",
                "tests/read_request_test.cpp", "-o", str(request),
            ], cwd=ROOT, check=True)
            subprocess.run([str(request)], check=True)
            frame = pathlib.Path(directory) / "request_frame_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/local_management/include",
                "components/local_management/read_request.cpp",
                "components/local_management/request_frame.cpp",
                "tests/request_frame_test.cpp", "-o", str(frame),
            ], cwd=ROOT, check=True)
            subprocess.run([str(frame)], check=True)
            connection = pathlib.Path(directory) / "read_connection_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-pthread", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/energy_schedule/include", "-Icomponents/local_management/include",
                *[f"components/local_management/{name}.cpp" for name in (
                    "read_session", "read_request", "request_frame", "read_response",
                    "read_route", "status_snapshot", "status_html", "status_json")],
                "tests/read_connection_test.cpp", "-o", str(connection),
            ], cwd=ROOT, check=True)
            subprocess.run([str(connection)], check=True)
            workspace = pathlib.Path(directory) / "management_workspace_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/energy_schedule/include", "-Icomponents/local_management/include",
                "tests/management_workspace_test.cpp", "-o", str(workspace),
            ], cwd=ROOT, check=True)
            subprocess.run([str(workspace)], check=True)
            reader = pathlib.Path(directory) / "mbedtls_reader_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_sdk", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/energy_schedule/include", "-Icomponents/local_management/include",
                "components/local_management/mbedtls_reader.cpp",
                "tests/mbedtls_reader_test.cpp", "-l:libcrypto.so.3", "-o", str(reader),
            ], cwd=ROOT, check=True)
            subprocess.run([str(reader)], check=True)
            subprocess.run(["python3","tests/mtls_memory_test.py"],
                            cwd=ROOT, check=True, timeout=60)
            schedule_display = pathlib.Path(directory) / "schedule_display_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/energy_schedule/include",
                "components/energy_schedule/energy_schedule.cpp",
                "components/energy_schedule/schedule_cache.cpp",
                "components/energy_schedule/kyiv_time.cpp",
                "components/energy_schedule/schedule_display.cpp",
                "tests/schedule_display_test.cpp", "-o", str(schedule_display),
            ], cwd=ROOT, check=True)
            subprocess.run([str(schedule_display)], check=True)
            timeline = pathlib.Path(directory) / "schedule_timeline_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/energy_schedule/include",
                "components/energy_schedule/energy_schedule.cpp",
                "components/energy_schedule/schedule_cache.cpp",
                "tests/schedule_timeline_test.cpp", "-o", str(timeline),
            ], cwd=ROOT, check=True)
            subprocess.run([str(timeline)], check=True)
            subprocess.run(["python3","tests/schedule_raster_test.py",
                            "--cxx",args.cxx], cwd=ROOT, check=True)
            subprocess.run(["python3","tests/schedule_report_test.py",
                            "--cxx",args.cxx], cwd=ROOT, check=True)
            subprocess.run(["python3","tests/indexed_png_test.py",
                            "--cxx",args.cxx], cwd=ROOT, check=True)
            subprocess.run(["python3","tests/voltage_report_test.py",
                            "--cxx",args.cxx], cwd=ROOT, check=True)
            subprocess.run(["python3","tests/photo_multipart_test.py",
                            "--cxx",args.cxx], cwd=ROOT, check=True)
            media = pathlib.Path(directory) / "media_request_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/power_core/include",
                "-Icomponents/telegram_policy/include", "-Icomponents/report_graphics/include",
                "components/report_graphics/indexed_png.cpp",
                "components/report_graphics/report_font.cpp",
                "components/report_graphics/voltage_report.cpp",
                "components/report_graphics/photo_multipart.cpp",
                "tests/media_request_test.cpp", "-o", str(media),
            ], cwd=ROOT, check=True)
            subprocess.run([str(media)], check=True)
            hybrid_lcd = pathlib.Path(directory) / "hybrid_display_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/integration_policy/include",
                "-Icomponents/integration_runtime/include",
                "-Icomponents/board_geek/include",
                "components/power_core/power_state.cpp",
                "components/board_geek/monitor_model.cpp",
                "tests/hybrid_display_test.cpp", "-o", str(hybrid_lcd),
            ], cwd=ROOT, check=True)
            subprocess.run([str(hybrid_lcd)], check=True)
            subprocess.run(["python3", "tests/history_runtime_transcript_test.py"], cwd=ROOT, check=True, timeout=30)
            subprocess.run(["python3", "tests/partition_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/firmware_artifact_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/ota_manifest_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/ota_signature_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/ota_boot_policy_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/tls_fixture_test.py"], cwd=ROOT, check=True)
        except (OSError, subprocess.CalledProcessError) as exc:
            parser.exit(1, f"Host QA: FAIL: {exc}\n")
    print("Host QA: PASS")


if __name__ == "__main__":
    main()
