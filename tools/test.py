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
            resource_probe = pathlib.Path(directory) / "resource_probe_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_resources", "-Itests/mock_sdk",
                "-Icomponents/local_management/include", "tests/resource_probe_test.cpp", "-o", str(resource_probe),
            ], cwd=ROOT, check=True)
            subprocess.run([str(resource_probe)], check=True, timeout=10)
            tls_resources = pathlib.Path(directory) / "fixture_tls_resources_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Itests/mock_resources", "-Itests/mock_sdk",
                "-Icomponents/local_management/include", "tests/fixture_tls_resources_test.cpp",
                "-o", str(tls_resources),
            ], cwd=ROOT, check=True)
            subprocess.run([str(tls_resources)], check=True, timeout=10)
            stack_probe = pathlib.Path(directory) / "worker_stack_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_resources", "-Itests/mock_sdk",
                "-Icomponents/power_core/include", "tests/worker_stack_test.cpp",
                "-o", str(stack_probe),
            ], cwd=ROOT, check=True)
            subprocess.run([str(stack_probe)], check=True, timeout=10)

            subprocess.run(["python3", "tests/resource_log_test.py"],
                           cwd=ROOT, check=True, timeout=10)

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
            clock_owner = pathlib.Path(directory) / "qualified_clock_owner_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-pthread", "-Icomponents/network_policy/include",
                "tests/qualified_clock_owner_test.cpp", "-o", str(clock_owner),
            ], cwd=ROOT, check=True)
            subprocess.run([str(clock_owner)], check=True, timeout=10)
            capture = pathlib.Path(directory) / "time_capture_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "tests/time_capture_test.cpp", "-o", str(capture),
            ], cwd=ROOT, check=True)
            subprocess.run([str(capture)], check=True)
            external_time = pathlib.Path(directory) / "external_time_sample_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "tests/external_time_sample_test.cpp", "-o", str(external_time),
            ], cwd=ROOT, check=True)
            subprocess.run([str(external_time)], check=True)
            ntp_estimate = pathlib.Path(directory) / "ntp_response_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/clock_service/include",
                "components/clock_service/ntp_response.cpp",
                "tests/ntp_response_test.cpp", "-o", str(ntp_estimate),
            ], cwd=ROOT, check=True)
            subprocess.run([str(ntp_estimate)], check=True)




            adapter = pathlib.Path(directory) / "https_adapter_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_sdk",
                "-Icomponents/integration_policy/include",
                "-Icomponents/https_transport/include",
                "-Icomponents/network_policy/include",
                "-Icomponents/integration_runtime/include",
                "components/https_transport/https_transport.cpp",
                "tests/https_adapter_test.cpp", "-o", str(adapter),
            ], cwd=ROOT, check=True)
            subprocess.run([str(adapter)], check=True)
            worker = pathlib.Path(directory) / "https_worker_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_transport_worker", "-Itests/mock_sdk",
                "-Icomponents/integration_policy/include",
                "-Icomponents/https_transport/include",
                "-Icomponents/integration_runtime/include",
                "-Icomponents/power_core/include",
                "components/integration_runtime/transport_worker.cpp",
                "tests/https_worker_test.cpp", "-o", str(worker),
            ], cwd=ROOT, check=True)
            subprocess.run([str(worker)], check=True, timeout=10)
            subprocess.run([str(worker), "--start-failure"], check=True, timeout=10)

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
            power_adapter = pathlib.Path(directory) / "power_check_adapter_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_shelly_worker", "-Itests/mock_transport_worker",
                "-Itests/mock_sdk", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/integration_policy/include",
                "-Icomponents/integration_runtime/include",
                "-Icomponents/icmp_probe/include", "-Icomponents/https_transport/include",
                "components/power_core/power_state.cpp",
                "components/integration_runtime/power_check_runtime.cpp",
                "tests/power_check_adapter_test.cpp", "-o", str(power_adapter),
            ], cwd=ROOT, check=True)
            subprocess.run([str(power_adapter)], check=True, timeout=10)
            health_worker = pathlib.Path(directory) / "healthchecks_worker_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_transport_worker", "-Itests/mock_sdk",
                "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/integration_policy/include",
                "-Icomponents/integration_runtime/include",
                "-Icomponents/icmp_probe/include", "-Icomponents/https_transport/include",
                "components/power_core/power_state.cpp",
                "components/integration_runtime/power_check_runtime.cpp",
                "components/integration_runtime/transport_worker.cpp",
                "tests/healthchecks_worker_test.cpp", "-o", str(health_worker),
            ], cwd=ROOT, check=True)
            subprocess.run([str(health_worker)], check=True, timeout=10)
            subprocess.run([str(health_worker), "--bad-reply"], check=True, timeout=10)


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
            fixture_pin = pathlib.Path(directory) / "fixture_tls_pin_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_sdk", "-Icomponents/network_policy/include",
                "-Icomponents/local_management/include",
                "components/local_management/fixture_tls_pin.cpp",
                "tests/fixture_tls_pin_test.cpp", "-l:libcrypto.so.3", "-o", str(fixture_pin),
            ], cwd=ROOT, check=True)
            subprocess.run([str(fixture_pin)], check=True)
            fixture_handshake = pathlib.Path(directory) / "fixture_tls_handshake_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_sdk", "-Icomponents/network_policy/include",
                "-Icomponents/local_management/include",
                "components/local_management/fixture_tls_pin.cpp",
                "components/local_management/fixture_tls_handshake.cpp",
                "tests/fixture_tls_handshake_test.cpp", "-l:libcrypto.so.3",
                "-o", str(fixture_handshake),
            ], cwd=ROOT, check=True)
            subprocess.run([str(fixture_handshake)], check=True)
            fixture_bio = pathlib.Path(directory) / "fixture_tls_bio_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Itests/mock_sdk", "-Icomponents/local_management/include",
                "components/local_management/fixture_tls_bio.cpp",
                "tests/fixture_tls_bio_test.cpp", "-o", str(fixture_bio),
            ], cwd=ROOT, check=True)
            subprocess.run([str(fixture_bio)], check=True)
            fixture_socket = pathlib.Path(directory) / "fixture_tls_socket_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Itests/mock_sdk", "-Icomponents/network_policy/include",
                "-Icomponents/local_management/include",
                "components/local_management/fixture_tls_socket.cpp",
                "tests/fixture_tls_socket_test.cpp", "-o", str(fixture_socket),
            ], cwd=ROOT, check=True)
            subprocess.run([str(fixture_socket)], check=True, timeout=15)
            fixture_admission = pathlib.Path(directory) / "fixture_tls_admission_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Icomponents/network_policy/include", "-Icomponents/local_management/include",
                "tests/fixture_tls_admission_test.cpp", "-o", str(fixture_admission),
            ], cwd=ROOT, check=True)
            subprocess.run([str(fixture_admission)], check=True)
            fixture_epoch = pathlib.Path(directory) / "fixture_boot_epoch_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Icomponents/network_policy/include", "-Icomponents/local_management/include",
                "tests/fixture_boot_epoch_test.cpp", "-o", str(fixture_epoch),
            ], cwd=ROOT, check=True)
            subprocess.run([str(fixture_epoch)], check=True)
            fixture_identity = pathlib.Path(directory) / "fixture_board_identity_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Itests/mock_identity", "-Itests/mock_sdk", "-Icomponents/local_management/include",
                "components/local_management/fixture_board_identity.cpp",
                "tests/fixture_board_identity_test.cpp", "-l:libcrypto.so.3", "-o", str(fixture_identity),
            ], cwd=ROOT, check=True)
            subprocess.run([str(fixture_identity)], check=True)
            fixture_entropy = pathlib.Path(directory) / "fixture_boot_entropy_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Itests/mock_identity", "-Icomponents/local_management/include",
                "components/local_management/fixture_boot_entropy.cpp",
                "tests/fixture_boot_entropy_test.cpp", "-o", str(fixture_entropy),
            ], cwd=ROOT, check=True)
            subprocess.run([str(fixture_entropy)], check=True)
            fixture_source = pathlib.Path(directory) / "fixture_entropy_source_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Itests/mock_identity", "-Icomponents/local_management/include",
                "components/local_management/fixture_boot_entropy.cpp",
                "components/local_management/fixture_entropy_source.cpp",
                "tests/fixture_entropy_source_test.cpp", "-pthread", "-o", str(fixture_source),
            ], cwd=ROOT, check=True)
            for mode in ("success", "rng", "cleanup"):
                subprocess.run([str(fixture_source), mode], check=True, timeout=10)
            for at in range(1, 6):
                for fault in range(7 if at == 1 else 8):
                    subprocess.run([str(fixture_source), "fault", str(at), str(fault)],
                                   check=True, timeout=10)
            print("TLS entropy source lifecycle: PASS (39 evidence faults, boot latch, cleanup)")
            fixture_boot_identity = pathlib.Path(directory) / "fixture_boot_identity_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Itests/mock_identity", "-Itests/mock_sdk", "-Icomponents/network_policy/include",
                "-Icomponents/local_management/include",
                *[f"components/local_management/{name}.cpp" for name in
                  ("fixture_board_identity", "fixture_boot_entropy", "fixture_entropy_source",
                   "fixture_boot_codec", "fixture_boot_store", "fixture_boot_identity")],
                "tests/fixture_boot_identity_test.cpp", "-l:libcrypto.so.3", "-pthread",
                "-o", str(fixture_boot_identity),
            ], cwd=ROOT, check=True)
            for mode in ("valid", "board", "trust", "rng", "cleanup", "after-entropy",
                         "write", "readback", "after-write"):
                subprocess.run([str(fixture_boot_identity), mode], check=True, timeout=10)
            print("TLS boot identity orchestration: PASS (9 isolated scenarios)")
            fixture_evidence = pathlib.Path(directory) / "fixture_entropy_evidence_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Itests/mock_identity", "-Icomponents/local_management/include",
                "components/local_management/fixture_entropy_evidence.cpp",
                "tests/fixture_entropy_evidence_test.cpp", "-o", str(fixture_evidence),
            ], cwd=ROOT, check=True)
            subprocess.run([str(fixture_evidence)], check=True)
            passive = pathlib.Path(directory) / "fixture_passive_startup_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Itests/mock_identity", "-Itests/mock_resources",
                "-Icomponents/local_management/include",
                "components/local_management/fixture_entropy_evidence.cpp",
                "main/tls_read_only_qa.cpp", "tests/fixture_passive_startup_test.cpp",
                "-o", str(passive),
            ], cwd=ROOT, check=True)
            subprocess.run([str(passive)], check=True)
            print("TLS passive startup: PASS (3 states, no ADC peripheral reads)")
            observed_source = pathlib.Path(directory) / "fixture_entropy_observed_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Itests/mock_identity", "-Icomponents/local_management/include",
                *[f"components/local_management/{name}.cpp" for name in
                  ("fixture_entropy_evidence", "fixture_entropy_source", "fixture_boot_entropy")],
                "tests/fixture_entropy_observed_test.cpp", "-pthread", "-o", str(observed_source),
            ], cwd=ROOT, check=True)
            for mode in ("valid", "before", "initial", "reset", "partial",
                         "during", "rng", "cleanup", "after"):
                subprocess.run([str(observed_source), mode], check=True, timeout=10)
            print("TLS observed source lifecycle: PASS (9 isolated scenarios)")
            fixture_codec = pathlib.Path(directory) / "fixture_boot_codec_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Icomponents/network_policy/include", "-Icomponents/local_management/include",
                "components/local_management/fixture_boot_codec.cpp",
                "tests/fixture_boot_codec_test.cpp", "-o", str(fixture_codec),
            ], cwd=ROOT, check=True)
            subprocess.run([str(fixture_codec)], check=True)
            fixture_store = pathlib.Path(directory) / "fixture_boot_store_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Icomponents/network_policy/include", "-Icomponents/local_management/include",
                "components/local_management/fixture_boot_codec.cpp",
                "components/local_management/fixture_boot_store.cpp",
                "tests/fixture_boot_store_test.cpp", "-o", str(fixture_store),
            ], cwd=ROOT, check=True)
            subprocess.run([str(fixture_store)], check=True)
            fixture_nvs = pathlib.Path(directory) / "fixture_boot_nvs_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Itests/mock_sdk", "-Icomponents/network_policy/include",
                "-Icomponents/local_management/include",
                "components/local_management/fixture_boot_codec.cpp",
                "components/local_management/fixture_boot_nvs.cpp",
                "components/local_management/fixture_boot_store.cpp",
                "tests/fixture_boot_nvs_test.cpp", "-pthread", "-o", str(fixture_nvs),
            ], cwd=ROOT, check=True)
            subprocess.run([str(fixture_nvs)], check=True)
            subprocess.run(["python3", "tests/tls_boot_record_review_test.py"], cwd=ROOT, check=True)
            fixture_plan = pathlib.Path(directory) / "fixture_tls_plan_native"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                "-Itests/mock_sdk", "-Icomponents/network_policy/include",
                "-Icomponents/local_management/include",
                "components/local_management/fixture_tls_plan.cpp",
                "tests/fixture_tls_plan_native.cpp", "-l:libcrypto.so.3", "-o", str(fixture_plan),
            ], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/tls_plan_binding_test.py", str(fixture_plan)],
                           cwd=ROOT, check=True, timeout=30)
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
            subprocess.run(["python3","tests/minute_record_test.py",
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
            cardless_cycle = pathlib.Path(directory) / "cardless_local_cycle_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Icomponents/network_policy/include",
                "-Icomponents/power_core/include", "-Icomponents/shelly_rpc/include",
                "-Icomponents/integration_policy/include",
                "-Icomponents/integration_runtime/include",
                "-Icomponents/board_geek/include",
                "-Icomponents/telegram_policy/include",
                "components/power_core/power_state.cpp",
                "components/board_geek/monitor_model.cpp",
                "tests/cardless_local_cycle_test.cpp", "-o", str(cardless_cycle),
            ], cwd=ROOT, check=True)
            subprocess.run([str(cardless_cycle)], check=True, timeout=10)
            shelly_worker = pathlib.Path(directory) / "shelly_worker_test"
            subprocess.run([
                args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-pedantic", "-Itests/mock_shelly_worker", "-Itests/mock_sdk",
                "-Icomponents/network_policy/include", "-Icomponents/power_core/include",
                "-Icomponents/shelly_rpc/include",
                "components/power_core/power_state.cpp",
                "components/shelly_rpc/shelly_digest.cpp",
                "components/shelly_rpc/shelly_worker.cpp",
                "tests/shelly_worker_test.cpp", "-o", str(shelly_worker),
            ], cwd=ROOT, check=True)
            subprocess.run([str(shelly_worker)], check=True, timeout=10)
            subprocess.run([str(shelly_worker), "--start-failure"], check=True, timeout=10)


            subprocess.run(["python3", "tests/partition_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/firmware_artifact_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/sdk_log_policy_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/log_canaries_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/ota_manifest_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/ota_signature_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/ota_p256_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/ota_boot_policy_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/ota_journal_codec_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/ota_journal_native_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/tls_fixture_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/tls_fixture_identity_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/tls_timing_review_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/tls_sessions_review_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/tls_qa_profile_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/tls_hardware_preflight_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/tls_passive_log_test.py"], cwd=ROOT, check=True)
            subprocess.run(["python3", "tests/tls_fixture_plan_test.py"], cwd=ROOT, check=True)
        except (OSError, subprocess.CalledProcessError) as exc:
            parser.exit(1, f"Host QA: FAIL: {exc}\n")
    print("Host QA: PASS")


if __name__ == "__main__":
    main()
