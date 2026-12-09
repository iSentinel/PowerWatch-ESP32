"""Synthetic compile metadata tests; no SDK or live endpoints required."""
import pathlib
import runpy
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
VERIFY = runpy.run_path(str(ROOT / "tools/verify_sdk_log_policy.py"))["verify"]
IDF = pathlib.Path("/synthetic/idf")
CONFIG = "# CONFIG_MBEDTLS_DEBUG is not set\n"


class SdkLogTests(unittest.TestCase):
    def fixture(self):
        return [
            {"directory": str(IDF), "file": f"components/{name}/{source}",
             "command": "cc -DLOG_LOCAL_LEVEL=0 -c fixture.c"}
            for name, source in (("esp_http_client", "esp_http_client.c"),
                                 ("tcp_transport", "transport_ssl.c"),
                                 ("esp-tls", "esp_tls.c"))
        ]

    def test_selected_components(self):
        self.assertEqual(len(VERIFY(self.fixture(), CONFIG, IDF)), 3)

    def test_missing_or_conflicting_definition(self):
        for flag in ("", "-DLOG_LOCAL_LEVEL=3",
                     "-DLOG_LOCAL_LEVEL=0 -DLOG_LOCAL_LEVEL=4",
                     "-DLOG_LOCAL_LEVEL=0 -ULOG_LOCAL_LEVEL"):
            commands = self.fixture()
            commands[0]["command"] = f"cc {flag} -c fixture.c"
            with self.subTest(flag=flag), self.assertRaises(ValueError):
                VERIFY(commands, CONFIG, IDF)

    def test_missing_component_and_debug(self):
        with self.assertRaises(ValueError):
            VERIFY(self.fixture()[:-1], CONFIG, IDF)
        for config in ("", "CONFIG_MBEDTLS_DEBUG=y", CONFIG + "CONFIG_MBEDTLS_DEBUG=y"):
            with self.subTest(config=config), self.assertRaises(ValueError):
                VERIFY(self.fixture(), config, IDF)

    def test_additional_translation_unit(self):
        commands = self.fixture()
        commands.append({"directory": str(IDF),
                         "file": "components/esp_http_client/other.c",
                         "arguments": ["cc", "-DLOG_LOCAL_LEVEL=3"]})
        with self.assertRaises(ValueError):
            VERIFY(commands, CONFIG, IDF)


if __name__ == "__main__":
    unittest.main()
