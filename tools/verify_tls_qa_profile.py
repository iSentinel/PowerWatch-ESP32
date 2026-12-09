#!/usr/bin/env python3
"""Check disarmed TLS QA build metadata; never authorize flashing."""
import argparse
import json
import re
from pathlib import Path

DISABLED = ("LOCAL_HYBRID", "SCHEDULE_PREVIEW", "LOCAL_MANAGEMENT_QA",
            "HA_QA", "ESPNOW_QA", "HISTORY_QA", "SD_PROBE")
REQUIRED_METHODS = ("FixtureTlsPin::verify", "FixtureTlsHandshake::step",
                    "FixtureTlsContext::setup", "FixtureTlsBio::send",
                    "FixtureTlsSocket::start", "FixtureTlsLoopback::start")
FORBIDDEN = re.compile(
    r"start_station_if_configured|load_hybrid_profile|start_paired_ping_worker|"
    r"start_shelly_worker|start_telegram_worker|probe_settings|monitor_loop|"
    r"pw_management_qa|pw_ha_qa|pw_espnow_qa|pw_history_|probe_sd|"
    r"HistoryCollector::|SdHistoryMount|HistoryFileStore|esp_mqtt_client_start"
)
# The current profile is compile-only, not an entropy diagnostic image.
# Reject actual linked entry points, not SDK component/archive names.
ISOLATION = re.compile(
    r"^(?:esp_wifi_(?:init|start|connect)|esp_now_init|"
    r"esp_bt_controller_(?:init|enable)|esp_bluedroid_(?:init|enable)|"
    r"esp_phy_enable|esp_ieee802154_enable|"
    r"adc_oneshot_(?:new_unit|config_channel|read)|"
    r"adc_continuous_(?:new_handle|config|start|read)|"
    r"adc[12]_(?:config_width|config_channel_atten|get_raw)|"
    r"bootloader_random_enable|bootloader_random_disable)"
    r"(?:$|[. (])"
)
ACTIVE_QA = ("FixtureEntropySource::", "FixtureBootEntropy::",
             "FixtureEntropyObserver::", "FixtureBootIdentity::",
             "FixtureBootTransaction::", "FixtureBootNvs::",
             "FixtureTlsAdmissionOwner::", "read_fixture_source_state(",
             "read_fixture_board_id(", "authenticate_fixture_tls_plan(")

TEXT_SYMBOL = re.compile(r"^[0-9a-fA-F]+\s+(?:[0-9a-fA-F]+\s+)?[TtWw]\s+(.+)$")


def verify_config(config, profile="fixture"):
    """Require exactly the dedicated option and explicit ordinary exclusions."""
    lines = config.splitlines()
    actual = [line for line in lines if line.startswith(
        ("CONFIG_POWERWATCH_", "# CONFIG_POWERWATCH_"))]
    option = "TLS_READ_ONLY_QA" if profile == "read-only" else "TLS_FIXTURE_QA"
    other = "TLS_FIXTURE_QA" if profile == "read-only" else "TLS_READ_ONLY_QA"
    expected = {f"CONFIG_POWERWATCH_{option}=y",
                f"# CONFIG_POWERWATCH_{other} is not set"}
    expected.update(f"# CONFIG_POWERWATCH_{name} is not set" for name in DISABLED)
    # HISTORY_LIVE may be hidden by the disabled LOCAL_HYBRID dependency.
    if "# CONFIG_POWERWATCH_HISTORY_LIVE is not set" in actual:
        expected.add("# CONFIG_POWERWATCH_HISTORY_LIVE is not set")
    if set(actual) != expected or len(actual) != len(expected):
        raise ValueError("TLS QA effective configuration mismatch")
    if [line for line in lines if line.startswith("CONFIG_IDF_TARGET=")] != [
            'CONFIG_IDF_TARGET="esp32s3"']:
        raise ValueError("TLS QA target mismatch")


def verify_sources(commands, root, profile="fixture"):
    """Inspect actual translation units, not flags or inferred source lists."""
    main = (root / "main").resolve()
    selected = []
    for entry in commands:
        source = (Path(entry["directory"]) / entry["file"]).resolve()
        if source.is_relative_to(main):
            selected.append(source.relative_to(main).as_posix())
    expected = "tls_read_only_qa.cpp" if profile == "read-only" else "tls_fixture_qa.cpp"
    if selected != [expected]:
        raise ValueError("TLS QA startup translation unit mismatch")


def verify_symbols(symbols, profile="fixture"):
    """Require the disarmed anchor and actual linked TLS code."""
    names = [match[1] for line in symbols.splitlines()
             if (match := TEXT_SYMBOL.fullmatch(line.strip()))]
    if names.count("app_main") != 1:
        raise ValueError("TLS QA entry symbol missing or ambiguous")
    if profile == "read-only":
        if not any(name.startswith("powerwatch::management::read_fixture_source_passive(")
                   for name in names):
            raise ValueError("Passive observation symbol missing")
        for name in names:
            if (name.startswith(("pw_tls_fixture_qa_compile_anchor",
                                 "powerwatch::management::FixtureTls",
                                 "powerwatch::management::FixtureBoot",
                                 "powerwatch::management::parse_fixture_tls_plan("))
                    or re.match(r"^(?:lwip_socket|lwip_connect|mbedtls_ssl_handshake|"
                                r"nvs_set_blob|nvs_commit)(?:$|[. (])", name)):
                raise ValueError("Unexpected linked active diagnostic symbol")
    else:
        if names.count("pw_tls_fixture_qa_compile_anchor") != 1:
            raise ValueError("TLS QA anchor missing or ambiguous")
        for method in REQUIRED_METHODS:
            prefix = f"powerwatch::management::{method}("
            if not any(name.startswith(prefix) for name in names):
                raise ValueError("TLS QA linked method missing")
        if any("read_fixture_source_passive(" in name for name in names):
            raise ValueError("Unexpected passive diagnostic entry point")
    if FORBIDDEN.search(symbols):
        raise ValueError("Unexpected ordinary startup or integration symbol")
    for name in names:
        if ISOLATION.match(name) or any(
                name.startswith("powerwatch::management::" + token)
                for token in ACTIVE_QA):
            raise ValueError("Unexpected linked RF/ADC or active QA entry point")


def main():
    """Read build outputs only; no commands, flashing or certificate material."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sdkconfig", type=Path)
    parser.add_argument("compile_commands", type=Path)
    parser.add_argument("symbols", type=Path)
    parser.add_argument("--source-root", type=Path, required=True)
    parser.add_argument("--profile", choices=("fixture", "read-only"), default="fixture")
    args = parser.parse_args()
    try:
        verify_config(args.sdkconfig.read_text(), args.profile)
        verify_sources(json.loads(args.compile_commands.read_text()), args.source_root, args.profile)
        verify_symbols(args.symbols.read_text(), args.profile)
    except (OSError, ValueError, KeyError, TypeError) as exc:
        parser.exit(1, f"Disarmed TLS QA build metadata: FAIL ({type(exc).__name__})\n")
    print("Disarmed TLS QA build metadata: PASS (config, source, linked symbols; not flashed)")


if __name__ == "__main__":
    main()
