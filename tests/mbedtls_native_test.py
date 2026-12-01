"""Build the pinned SDK mbedTLS sources natively and run memory TLS fixtures."""
import argparse
import os
import pathlib
import subprocess
import tempfile

from mtls_memory_test import ca, fingerprint, leaf

ROOT = pathlib.Path(__file__).resolve().parents[1]
PIN = "2b96dd8eebe880f304c69976b3c2fa0c5100cbb6"


def run(args, timeout=180):
    """Fail closed on missing tools, build errors or fixture failures."""
    subprocess.run(list(map(str, args)), cwd=ROOT, check=True, timeout=timeout)


def verify_source(source):
    """Require the exact SDK submodule, not its parent repository HEAD."""
    def git(*args):
        return subprocess.check_output(
            ["git", "-C", str(source), *args], text=True, timeout=10).strip()

    assert pathlib.Path(git("rev-parse", "--show-toplevel")).resolve() == source
    assert git("rev-parse", "HEAD") == PIN
    assert not git("status", "--porcelain", "--untracked-files=no")
    print(f"Native mbedTLS source: {PIN}", flush=True)


def fixtures(folder):
    """Generate ephemeral certificates and an independent reader fingerprint."""
    trusted = ca(folder, "fixture-ca")
    other = ca(folder, "other-ca")
    leaf(folder, "server", trusted, "serverAuth", "server")
    reader = leaf(folder, "reader", trusted, "clientAuth", "reader")
    leaf(folder, "unlisted", trusted, "clientAuth", "reader")
    leaf(folder, "untrusted", other, "clientAuth", "reader")
    leaf(folder, "wrong", trusted, "serverAuth", "reader")
    (folder / "reader.sha256").write_bytes(fingerprint(reader[0]))


def build_and_test(source, work):
    """Build native libraries and link the production reader extraction code."""
    build = work / "build"
    run(["cmake", "-S", source, "-B", build,
         "-DCMAKE_C_COMPILER=/usr/bin/gcc", "-DCMAKE_BUILD_TYPE=Release",
         "-DENABLE_PROGRAMS=OFF", "-DENABLE_TESTING=OFF",
         "-DUSE_STATIC_MBEDTLS_LIBRARY=ON", "-DUSE_SHARED_MBEDTLS_LIBRARY=OFF"])
    run(["cmake", "--build", build, "--parallel", "2"], timeout=240)
    exe = work / "fixture"
    run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
         "-UNDEBUG", f"-I{source / 'include'}",
         *[f"-Icomponents/{name}/include" for name in
           ("network_policy", "power_core", "shelly_rpc", "energy_schedule",
            "local_management")],
         "components/local_management/mbedtls_reader.cpp",
         "tests/mbedtls_native_fixture.cpp",
         *[build / "library" / f"lib{name}.a"
           for name in ("mbedtls", "mbedx509", "mbedcrypto")],
         "-pthread", "-o", exe])
    certs = work / "certs"
    certs.mkdir(mode=0o700)
    fixtures(certs)
    run([exe, certs], timeout=30)


def main():
    """Use a private temporary directory for all native QA artifacts."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", required=True, type=pathlib.Path)
    args = parser.parse_args()
    source = args.source.resolve(strict=True)
    verify_source(source)
    os.umask(0o077)
    with tempfile.TemporaryDirectory(prefix="pw-native-mbedtls-") as directory:
        build_and_test(source, pathlib.Path(directory))


if __name__ == "__main__":
    main()
