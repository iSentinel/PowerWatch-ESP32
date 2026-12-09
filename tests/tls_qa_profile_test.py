"""Independent negative fixtures for dedicated TLS QA build evidence."""
import pathlib
import runpy
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
TOOL = runpy.run_path(str(ROOT / "tools/verify_tls_qa_profile.py"))
SOURCE = pathlib.Path("/fixture/repo")
CONFIG = '''CONFIG_IDF_TARGET="esp32s3"
CONFIG_POWERWATCH_TLS_FIXTURE_QA=y
# CONFIG_POWERWATCH_TLS_READ_ONLY_QA is not set
# CONFIG_POWERWATCH_LOCAL_HYBRID is not set
# CONFIG_POWERWATCH_SCHEDULE_PREVIEW is not set
# CONFIG_POWERWATCH_LOCAL_MANAGEMENT_QA is not set
# CONFIG_POWERWATCH_HA_QA is not set
# CONFIG_POWERWATCH_ESPNOW_QA is not set
# CONFIG_POWERWATCH_HISTORY_QA is not set
# CONFIG_POWERWATCH_SD_PROBE is not set
'''
SYMBOLS = '''40370000 00000010 T app_main
40370010 00000010 T pw_tls_fixture_qa_compile_anchor
40370020 00000010 T powerwatch::management::FixtureTlsPin::verify(void*)
40370030 00000010 T powerwatch::management::FixtureTlsHandshake::step()
40370040 00000010 T powerwatch::management::FixtureTlsContext::setup(int)
40370050 00000010 T powerwatch::management::FixtureTlsBio::send(void*)
40370060 00000010 T powerwatch::management::FixtureTlsSocket::start(unsigned short)
40370070 00000010 T powerwatch::management::FixtureTlsLoopback::start(unsigned short)
'''


class ProfileTests(unittest.TestCase):
    def test_config_exact(self):
        TOOL["verify_config"](CONFIG)
        TOOL["verify_config"](CONFIG + "# CONFIG_POWERWATCH_HISTORY_LIVE is not set\n")
        for bad in (
            CONFIG.replace("CONFIG_POWERWATCH_TLS_FIXTURE_QA=y",
                           "# CONFIG_POWERWATCH_TLS_FIXTURE_QA is not set"),
            CONFIG.replace("# CONFIG_POWERWATCH_LOCAL_HYBRID is not set",
                           "CONFIG_POWERWATCH_LOCAL_HYBRID=y"),
            CONFIG + "CONFIG_POWERWATCH_HISTORY_LIVE=y\n",
            CONFIG + "CONFIG_POWERWATCH_OTHER=y\n",
            CONFIG + "CONFIG_POWERWATCH_TLS_FIXTURE_QA=y\n",
            CONFIG.replace('esp32s3', 'esp32'),
        ):
            with self.assertRaises(ValueError):
                TOOL["verify_config"](bad)

    def test_read_only_profile(self):
        config = CONFIG.replace("CONFIG_POWERWATCH_TLS_FIXTURE_QA=y",
                                "# CONFIG_POWERWATCH_TLS_FIXTURE_QA is not set").replace(
            "# CONFIG_POWERWATCH_TLS_READ_ONLY_QA is not set",
            "CONFIG_POWERWATCH_TLS_READ_ONLY_QA=y")
        TOOL["verify_config"](config, "read-only")
        with self.assertRaises(ValueError):
            TOOL["verify_config"](config)
        with self.assertRaises(ValueError):
            TOOL["verify_config"](config.replace("# CONFIG_POWERWATCH_TLS_FIXTURE_QA is not set",
                                                "CONFIG_POWERWATCH_TLS_FIXTURE_QA=y"), "read-only")
        commands = [{"directory": str(SOURCE), "file": "main/tls_read_only_qa.cpp"}]
        TOOL["verify_sources"](commands, SOURCE, "read-only")
        with self.assertRaises(ValueError):
            TOOL["verify_sources"](commands, SOURCE)
        passive = ("40370000 00000010 T app_main\n"
                   "40370010 00000010 T powerwatch::management::read_fixture_source_passive()\n")
        TOOL["verify_symbols"](passive, "read-only")
        for name in ("pw_tls_fixture_qa_compile_anchor", "lwip_socket",
                     "nvs_set_blob", "bootloader_random_enable",
                     "powerwatch::management::FixtureTlsLoopback::start(int)",
                     "powerwatch::management::read_fixture_source_state()"):
            with self.subTest(name=name), self.assertRaises(ValueError):
                TOOL["verify_symbols"](passive + f"40370020 00000010 T {name}\n", "read-only")

    def test_only_dedicated_source(self):
        entry = {"directory": "/fixture/repo/build",
                 "file": "../main/tls_fixture_qa.cpp"}
        commands = [entry, {"directory": "/sdk", "file": "esp_tls.c"}]
        TOOL["verify_sources"](commands, SOURCE)
        for bad in ([], [entry, entry],
                    commands + [{"directory": str(SOURCE), "file": "main/main.cpp"}],
                    [{"directory": str(SOURCE), "file": "main/ha_qa.cpp"}]):
            with self.assertRaises(ValueError):
                TOOL["verify_sources"](bad, SOURCE)

    def test_disarmed_rf_adc_isolation(self):
        for name in (
            "esp_wifi_init", "esp_wifi_start", "esp_now_init",
            "esp_bt_controller_enable", "esp_bluedroid_init",
            "esp_phy_enable", "esp_ieee802154_enable",
            "adc_oneshot_new_unit", "adc_continuous_start",
            "adc1_get_raw", "bootloader_random_enable",
            "bootloader_random_disable", "esp_wifi_start.constprop.0",
            "powerwatch::management::FixtureEntropySource::sample(int)",
            "powerwatch::management::FixtureBootIdentity::establish(int)",
            "powerwatch::management::FixtureEntropyObserver::check(void*)",
            "powerwatch::management::FixtureBootNvs::write(int)",
            "powerwatch::management::FixtureTlsAdmissionOwner::start(int)",
        ):
            with self.subTest(name=name), self.assertRaises(ValueError):
                TOOL["verify_symbols"](SYMBOLS + f"40370080 00000010 T {name}\n")
        # Generic RNG is used by TLS and is not itself an RF/ADC startup API.
        TOOL["verify_symbols"](SYMBOLS + "40370080 00000010 T esp_fill_random\n")

    def test_required_linked_symbols(self):
        TOOL["verify_symbols"](SYMBOLS)
        for bad in (
            SYMBOLS.replace(" T app_main", " U app_main"),
            SYMBOLS.replace(" T pw_tls_fixture_qa_compile_anchor", " U pw_tls_fixture_qa_compile_anchor"),
            SYMBOLS.replace("FixtureTlsPin::verify(", "FixtureTlsPin::other("),
            SYMBOLS + "40370080 00000010 T app_main\n",
            SYMBOLS + "40370080 00000010 T powerwatch::start_station_if_configured(int)\n",
            SYMBOLS + "40370080 00000010 T pw_history_qa\n",
        ):
            with self.assertRaises(ValueError):
                TOOL["verify_symbols"](bad)


if __name__ == "__main__":
    unittest.main()
