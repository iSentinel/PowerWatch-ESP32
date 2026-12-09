"""Build the pinned SDK mbedTLS sources natively and run memory TLS fixtures."""
import argparse
import hashlib
import json
import sys
import os
import pathlib
import subprocess
import socket
import ssl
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
    server = leaf(folder, "server", trusted, "serverAuth", "server")
    leaf(folder, "alternate-server", trusted, "serverAuth", "server")
    (folder / "fixture-ca.sha256").write_bytes(fingerprint(trusted[0]))
    run(["openssl", "x509", "-in", trusted[0], "-outform", "DER",
         "-out", folder / "fixture-ca.der"])
    (folder / "server.sha256").write_bytes(fingerprint(server[0]))
    reader = leaf(folder, "reader", trusted, "clientAuth", "reader")
    leaf(folder, "unlisted", trusted, "clientAuth", "reader")
    leaf(folder, "untrusted", other, "clientAuth", "reader")
    leaf(folder, "wrong", trusted, "serverAuth", "reader")
    (folder / "reader.sha256").write_bytes(fingerprint(reader[0]))


def signature_probe(source, build, work):
    """Run independent OpenSSL P-256 fixtures against pinned native mbedTLS."""
    folder = work / "signature-probe"
    folder.mkdir(mode=0o700)
    for name in ("p256", "other"):
        key = folder / f"{name}.pem"
        run(["openssl", "genpkey", "-algorithm", "EC", "-pkeyopt",
             "ec_paramgen_curve:prime256v1", "-out", key])
        run(["openssl", "pkey", "-in", key, "-pubout", "-outform", "DER",
             "-out", folder / f"{name}.der"])
    message = folder / "message"
    message.write_bytes(b"PowerWatch native signature capability fixture\\x00"
                        b"synthetic bytes only")
    run(["openssl", "dgst", "-sha256", "-sign", folder / "p256.pem",
         "-out", folder / "signature", message])
    exe = folder / "probe"
    run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
         "-UNDEBUG", f"-I{source / 'include'}", "tests/ota_mbedtls_fixture.cpp",
         build / "library/libmbedcrypto.a", "-pthread", "-o", exe])
    run([exe, folder], timeout=30)

    profile_probe(source, build, folder)
    tls_approval_probe(source, build, folder)


def tls_approval_probe(source, build, folder):
    """Use ephemeral OpenSSL keys and independently signed canonical bytes."""
    plan = {"schema": 1, "scope": "ONE_BOOT_LOOPBACK_TLS_HANDSHAKE_ONLY",
            "board": "12"*16, "boot": "34"*16, "commit": "56"*20,
            "root": "78"*32, "leaf": "9a"*32, "port": 8443,
            "not_before_ms": 1000, "expires_ms": 61000}
    raw = (json.dumps(plan, sort_keys=True, separators=(",", ":")) + "\n").encode("ascii")
    for name, data in (("plan", raw), ("malformed", raw+b"\n")):
        (folder / name).write_bytes(data)
        (folder / (name+".sha256")).write_bytes(hashlib.sha256(data).digest())
        message = folder / "approval-message"
        message.write_bytes(b"PowerWatch TLS fixture approval P256 v1\x00"+data)
        run(["openssl", "dgst", "-sha256", "-sign", folder / "p256.pem",
             "-out", folder / (name+".sig"), message])
    message.write_bytes(b"PowerWatch OTA manifest P256 v2\x00"+raw)
    run(["openssl", "dgst", "-sha256", "-sign", folder / "p256.pem",
         "-out", folder / "ota.sig", message])
    exe = folder / "tls-approval"
    run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
         "-UNDEBUG", f"-I{source / 'include'}",
         *[f"-Icomponents/{name}/include" for name in
           ("local_management", "network_policy", "ota_reliability")],
         "components/local_management/fixture_tls_plan.cpp",
         "components/local_management/fixture_tls_signature.cpp",
         "components/local_management/fixture_tls_trust.cpp",
         "components/ota_reliability/ota_p256.cpp",
         "tests/fixture_tls_signature_native.cpp",
         build / "library/libmbedcrypto.a", "-pthread", "-o", exe])
    run([exe, folder], timeout=30)


def profile_probe(source, build, folder):
    """Cross-check the exact v2 domain and production C++ authentication code."""
    sys.path.insert(0, str(ROOT / "tools"))
    import ota_manifest
    raw = ota_manifest.canonical({
        "schema": 1, "project": "powerwatch", "board": "waveshare_s3_geek",
        "profile": "release", "kind": "app-only", "version": "1.2.3",
        "sequence": 8, "commit": "a" * 40, "image_size": 3,
        "image_sha256": hashlib.sha256(b"app").hexdigest(),
        "partition_sha256": "b" * 64,
    })
    (folder / "manifest").write_bytes(raw)
    (folder / "pin").write_bytes(hashlib.sha256((folder / "p256.der").read_bytes()).digest())
    for name, domain in (("manifest", b"PowerWatch OTA manifest P256 v2\x00"),
                         ("legacy", b"PowerWatch OTA manifest v1\x00")):
        message = folder / "profile-message"
        message.write_bytes(domain + raw)
        run(["openssl", "dgst", "-sha256", "-sign", folder / "p256.pem",
             "-out", folder / (name + ".sig"), message])
    exe = folder / "profile-probe"
    run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
         "-UNDEBUG", f"-I{source / 'include'}", "-Icomponents/ota_reliability/include",
         "components/ota_reliability/ota_p256.cpp", "tests/ota_p256_native_fixture.cpp",
         build / "library/libmbedcrypto.a", "-pthread", "-o", exe])
    run([exe, folder], timeout=30)


def ntp_cmac_probe(source, build, work):
    """Compare fixed RFC 8573 packets against independent OpenSSL CMAC."""
    folder = work / "ntp-cmac"
    folder.mkdir(mode=0o700)
    packets = bytearray()
    key = "2b7e151628aed2a6abf7158809cf4f3c"  # RFC 4493 public test key
    for index in range(16):
        header = bytes([0x24, 2]) + bytes((index * 17 + j) % 256
                                         for j in range(46))
        data = folder / "header"
        data.write_bytes(header)
        mac = subprocess.check_output([
            "openssl", "mac", "-macopt", "cipher:AES-128-CBC",
            "-macopt", "hexkey:" + key, "-in", str(data), "CMAC",
        ], timeout=10)
        digest = bytes.fromhex(mac.decode().strip())
        assert len(digest) == 16
        packets.extend(header + bytes.fromhex("01020304") + digest)
    path = folder / "packets"
    path.write_bytes(packets)
    exe = folder / "probe"
    run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
         "-UNDEBUG", f"-I{source / 'include'}", "-Icomponents/clock_service/include",
         "components/clock_service/ntp_cmac.cpp", "tests/ntp_cmac_native_fixture.cpp",
         build / "library/libmbedcrypto.a", "-pthread", "-o", exe])
    run([exe, path], timeout=30)
    session = folder / "session"
    run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
         "-UNDEBUG", f"-I{source / 'include'}", "-Icomponents/clock_service/include",
         "-Icomponents/network_policy/include",
         "components/clock_service/ntp_cmac.cpp",
         "components/clock_service/ntp_response.cpp",
         "components/clock_service/ntp_session.cpp",
         "tests/ntp_session_native_fixture.cpp",
         build / "library/libmbedcrypto.a", "-pthread", "-o", session])
    run([session], timeout=30)



def loopback_plan(certs, port, prior=False):
    """Synthetic host-only plan bound to ephemeral port and real DER pins."""
    plan = {"schema": 1, "scope": "ONE_BOOT_LOOPBACK_TLS_HANDSHAKE_ONLY",
            "board": "12"*16, "boot": ("0000000000000001"+"34"*8 if prior else
                                      "0000000000000002"+"78"*8), "commit": "56"*20,
            "root": (certs / "fixture-ca.sha256").read_bytes().hex(),
            "leaf": (certs / "server.sha256").read_bytes().hex(),
            "port": port, "not_before_ms": 1000, "expires_ms": 61000}
    data = (json.dumps(plan, sort_keys=True, separators=(",", ":")) + "\n").encode("ascii")
    path = certs / "loopback-plan.json"
    path.write_bytes(data)
    reviewed = hashlib.sha256(data).hexdigest()
    run(["python3", "tools/verify_tls_fixture_plan.py", path,
         "--expected-sha256", reviewed])
    message = certs / "approval-message"
    message.write_bytes(b"PowerWatch TLS fixture approval P256 v1\x00" + data)
    run(["openssl", "dgst", "-sha256", "-sign", certs / "approval.pem",
         "-out", str(path)+".sig", message])
    return path, reviewed


def rejected_loopback_approval(exe, certs, pin):
    """Verify each invalid approval fails before reaching the TCP listener."""
    for mode in ("tampered", "bad-signature", "bad-key-pin",
                 "prior-boot", "boot-commit", "boot-readback"):
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as listener:
            listener.bind(("127.0.0.1", 0))
            listener.listen(1)
            listener.setblocking(False)
            path, reviewed = loopback_plan(certs, listener.getsockname()[1], mode=="prior-boot")
            supplied_pin = pin
            if mode == "tampered":
                path.write_bytes(path.read_bytes().replace(b'"schema":1', b'"schema":2'))
            elif mode == "bad-signature":
                sig = pathlib.Path(str(path)+".sig")
                data = sig.read_bytes()
                sig.write_bytes(data[:-1] + bytes([data[-1] ^ 1]))
            elif mode == "bad-key-pin":
                supplied_pin = "0"*64
            result = subprocess.run([str(exe), str(certs), str(path), mode,
                                     reviewed, supplied_pin], cwd=ROOT,
                                    check=True, capture_output=True, timeout=5)
            marker = (b"Native signed prior boot denied before TLS context: PASS" if mode == "prior-boot"
                      else b"Native uncertain boot denied before owner creation: PASS"
                      if mode in ("boot-commit", "boot-readback")
                      else b"Native invalid approval denied before owner creation: PASS")
            assert marker in result.stdout
            try:
                peer, _ = listener.accept()
            except BlockingIOError:
                print(f"Native {mode} denied before TCP: PASS", flush=True)
            else:
                peer.close()
                raise AssertionError("Invalid approval opened TCP connection")


def loopback_case(exe, certs, mode, pin):
    """Run native client against private TLS 1.2 server on ephemeral loopback."""
    server = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    server.minimum_version = ssl.TLSVersion.TLSv1_2
    server.maximum_version = ssl.TLSVersion.TLSv1_2
    name = "alternate-server" if mode == "alternate" else "server"
    server.load_cert_chain(certs / (name + ".pem"), certs / (name + ".key"))
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as listener:
        listener.bind(("127.0.0.1", 0))
        listener.listen(1)
        listener.settimeout(3)
        path, reviewed = loopback_plan(certs, listener.getsockname()[1])
        process = subprocess.Popen([str(exe), str(certs), str(path), mode, reviewed, pin],
                                   cwd=ROOT, stdout=subprocess.PIPE,
                                   stderr=subprocess.PIPE)
        try:
            peer, _ = listener.accept()
            with peer:
                peer.settimeout(3)
                try:
                    with server.wrap_socket(peer, server_side=True) as tls:
                        assert mode == "valid"
                        assert tls.version() == "TLSv1.2"
                        assert tls.recv(1) == b""
                except ssl.SSLError:
                    if mode == "valid":
                        raise
            output, error = process.communicate(timeout=5)
            assert process.returncode == 0, error.decode("utf-8", "replace")
            assert b"Native QA TLS loopback session: PASS" in output
            print(output.decode("ascii").strip(), flush=True)
            return output.decode("ascii")
        finally:
            if process.poll() is None:
                process.kill()
                process.communicate(timeout=5)


def loopback_probe(source, build, work, certs):
    """Link the actual QA session owner to native SDK libraries."""
    exe = work / "loopback-fixture"
    run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
         "-UNDEBUG", f"-I{source / 'include'}",
         "-Icomponents/network_policy/include", "-Icomponents/local_management/include",
         "-Icomponents/ota_reliability/include", "-Itests/mock_sdk",
         *[f"components/local_management/fixture_tls_{name}.cpp"
           for name in ("pin", "handshake", "context", "bio", "socket", "loopback", "plan", "signature", "trust")],
         *[f"components/local_management/fixture_boot_{name}.cpp"
           for name in ("codec", "store", "nvs")],
         "tests/fixture_boot_nvs_loopback.cpp",
         "tests/fixture_tls_loopback_native.cpp",
         *[build / "library" / f"lib{name}.a"
           for name in ("mbedtls", "mbedx509", "mbedcrypto")],
         "-pthread", "-o", exe])
    run(["openssl", "genpkey", "-algorithm", "EC", "-pkeyopt",
         "ec_paramgen_curve:prime256v1", "-out", certs / "approval.pem"])
    run(["openssl", "pkey", "-in", certs / "approval.pem", "-pubout",
         "-outform", "DER", "-out", certs / "approval.der"])
    pin = hashlib.sha256((certs / "approval.der").read_bytes()).hexdigest()
    (certs / "approval.sha256").write_bytes(bytes.fromhex(pin))
    rejected_loopback_approval(exe, certs, pin)
    capture = work / "loopback-session.log"
    with capture.open("w", encoding="ascii") as stream:
        for mode in ("valid", "alternate", "cancel", "deadline", "rollback"):
            stream.write(loopback_case(exe, certs, mode, pin))
    run(["python3", "tools/review_tls_sessions.py", capture])
    run(["python3", "tools/review_tls_timing.py", capture,
         "--expected-samples", "4", "--expected-budget-exceeded", "1"])
    print("Native TLS loopback lifecycle: PASS (5 real TCP/TLS cases)", flush=True)


def disarmed_profile_probe(source, build, work):
    """Test the dedicated startup and the permanently denied compile anchor."""
    exe = work / "disarmed-profile"
    run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
         "-UNDEBUG", f"-I{source / 'include'}", "-Itests/mock_resources",
         "-Icomponents/network_policy/include", "-Icomponents/local_management/include",
         *[f"components/local_management/fixture_tls_{name}.cpp"
           for name in ("pin", "handshake", "context", "bio", "socket", "loopback")],
         "main/tls_fixture_qa.cpp", "tests/tls_fixture_profile_native.cpp",
         *[build / "library" / f"lib{name}.a"
           for name in ("mbedtls", "mbedx509", "mbedcrypto")],
         "-Wl,--wrap=socket,--wrap=connect,--wrap=mbedtls_ssl_init",
         "-pthread", "-o", exe])
    run([exe], timeout=10)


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
         "components/local_management/fixture_tls_pin.cpp",
         "components/local_management/fixture_tls_handshake.cpp",
         "components/local_management/fixture_tls_context.cpp",
         "components/local_management/fixture_tls_bio.cpp",
         "tests/mbedtls_native_fixture.cpp",
         *[build / "library" / f"lib{name}.a"
           for name in ("mbedtls", "mbedx509", "mbedcrypto")],
         "-pthread", "-o", exe])
    certs = work / "certs"
    certs.mkdir(mode=0o700)
    fixtures(certs)
    run([exe, certs], timeout=30)
    loopback_probe(source, build, work, certs)
    disarmed_profile_probe(source, build, work)
    plan = work / "plan-binding"
    run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
         "-UNDEBUG", f"-I{source / 'include'}", "-Icomponents/network_policy/include",
         "-Icomponents/local_management/include",
         "components/local_management/fixture_tls_plan.cpp",
         "tests/fixture_tls_plan_native.cpp", build / "library/libmbedcrypto.a",
         "-pthread", "-o", plan])
    run(["python3", "tests/tls_plan_binding_test.py", plan], timeout=30)
    signature_probe(source, build, work)
    ntp_cmac_probe(source, build, work)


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
