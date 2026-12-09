#!/usr/bin/env python3
"""Check the selected ESP-IDF component compile-time log suppression."""
import argparse
import json
import shlex
from pathlib import Path

COMPONENTS = {
    "esp_http_client": "esp_http_client.c",
    "tcp_transport": "transport_ssl.c",
    "esp-tls": "esp_tls.c",
}


def verify(commands, sdkconfig, idf_path):
    """Require the exact local-level definition in every selected SDK TU."""
    lines = sdkconfig.splitlines()
    if [line for line in lines if line.startswith(
            ("CONFIG_MBEDTLS_DEBUG=", "# CONFIG_MBEDTLS_DEBUG "))] != [
                "# CONFIG_MBEDTLS_DEBUG is not set"]:
        raise ValueError("mbedTLS debug must be disabled")
    roots = {name: idf_path / "components" / name for name in COMPONENTS}
    found = {name: set() for name in COMPONENTS}
    for entry in commands:
        source = (Path(entry["directory"]) / entry["file"]).resolve()
        for name, root in roots.items():
            if not source.is_relative_to(root.resolve()):
                continue
            args = entry.get("arguments")
            if args is None:
                args = shlex.split(entry["command"])
            flags = [arg for arg in args if "LOG_LOCAL_LEVEL" in arg]
            if flags != ["-DLOG_LOCAL_LEVEL=0"]:
                raise ValueError(f"SDK local log limit mismatch: {name}")
            found[name].add(source.name)
    for name, required in COMPONENTS.items():
        if required not in found[name]:
            raise ValueError(f"Missing SDK compile evidence: {name}")
    return {name: len(files) for name, files in found.items()}


def main():
    """Inspect build metadata only; never run or echo compiler commands."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("compile_commands", type=Path)
    parser.add_argument("sdkconfig", type=Path)
    parser.add_argument("--idf-path", type=Path, required=True)
    args = parser.parse_args()
    try:
        counts = verify(json.loads(args.compile_commands.read_text()),
                        args.sdkconfig.read_text(), args.idf_path)
    except (OSError, ValueError, KeyError, TypeError) as exc:
        parser.exit(1, f"SDK log policy: FAIL ({type(exc).__name__})\n")
    print("SDK log policy: PASS", counts)


if __name__ == "__main__":
    main()
