"""Exercise a disposable loopback HTTPS fixture, not ESP32 or live services."""
import http.client
import http.server
import pathlib
import ssl
import socket
import subprocess
import tempfile
import threading
import unittest


# Raw wire vectors bypass HTTP server normalization. They are deliberately
# invalid in some cases and must never be served by a production endpoint.
WIRE = {
    "/wire/length": b"Content-Length: 2\r\n\r\nOK",
    "/wire/chunked": b"Transfer-Encoding: chunked\r\n\r\n1\r\nO\r\n1\r\nK\r\n0\r\n\r\n",
    "/wire/duplicate": b"Content-Length: 2\r\nContent-Length: 2\r\n\r\nOK",
    "/wire/conflict": b"Content-Length: 2\r\nTransfer-Encoding: chunked\r\n\r\n2\r\nOK\r\n0\r\n\r\n",
    "/wire/short": b"Content-Length: 3\r\n\r\nOK",
    "/wire/long": b"Content-Length: 1\r\n\r\nOK",
    "/wire/unterminated": b"Transfer-Encoding: chunked\r\n\r\n2\r\nOK\r\n",
    "/wire/missing": b"\r\nOK",
    "/wire/invalid": b"Content-Length: 2,2\r\n\r\nOK",
}
WIRE_PREFIX = b"HTTP/1.1 200 OK\r\nConnection: close\r\n"


class Fixture(http.server.BaseHTTPRequestHandler):
    """Small synthetic heartbeat/HTTP failure endpoint."""

    def log_message(self, *_args):
        """Never log request paths."""

    def do_GET(self):
        """Return deterministic responses without external dependencies."""
        path = self.path.split("?", 1)[0]
        if path in ("/stall/header", "/stall/body"):
            if path == "/stall/body":
                self.wfile.write(WIRE_PREFIX + b"Content-Length: 2\r\n\r\n")
            self.server.stall_entered.set()
            self.server.stall_release.wait(5)
            self.close_connection = True
            return
        if path in WIRE:
            self.wfile.write(WIRE_PREFIX + WIRE[path])
            self.close_connection = True
            return
        responses = {
            "/ok": (200, b"OK", {}),
            "/bad": (200, b"NO", {}),
            "/large": (200, bytes(8193), {}),
            "/rate": (429, b"retry", {"Retry-After": "120"}),
            "/redirect": (302, b"", {"Location": "https://example.invalid/"}),
        }
        status, body, headers = responses.get(path, (404, b"", {}))
        self.send_response(status)
        self.send_header("Content-Length", str(len(body)))
        for key, value in headers.items():
            self.send_header(key, value)
        self.end_headers()
        self.wfile.write(body)


def create_certificate(directory):
    """Generate a disposable self-signed localhost trust anchor."""
    cert, key = directory / "cert.pem", directory / "key.pem"
    subprocess.run([
        "openssl", "req", "-x509", "-newkey", "rsa:2048", "-nodes",
        "-days", "1", "-subj", "/CN=localhost",
        "-addext", "subjectAltName=DNS:localhost",
        "-keyout", str(key), "-out", str(cert),
    ], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return cert, key


class TlsFixtureTests(unittest.TestCase):
    """Check actual host TLS verification and deterministic fixture behavior."""

    @classmethod
    def setUpClass(cls):
        cls.temp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.temp.cleanup)
        cert, key = create_certificate(pathlib.Path(cls.temp.name))
        cls.context = ssl.create_default_context(cafile=str(cert))
        cls.server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Fixture)
        cls.addClassCleanup(cls.server.server_close)
        cls.server.stall_entered = threading.Event()
        cls.server.stall_release = threading.Event()
        server_context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        server_context.minimum_version = ssl.TLSVersion.TLSv1_2
        server_context.maximum_version = ssl.TLSVersion.TLSv1_2
        server_context.load_cert_chain(cert, key)
        cls.server.socket = server_context.wrap_socket(
            cls.server.socket, server_side=True
        )
        cls.thread = threading.Thread(target=cls.server.serve_forever, daemon=True)
        cls.thread.start()
        cls.addClassCleanup(cls.thread.join, 3)
        cls.addClassCleanup(cls.server.shutdown)

    def fetch(self, path, context=None, host="localhost"):
        """Read only the loopback fixture; no automatic redirect following."""
        conn = http.client.HTTPSConnection(
            host, self.server.server_port,
            context=context or self.context, timeout=3,
        )
        try:
            conn.request("GET", path)
            response = conn.getresponse()
            return response.status, response.read(8194), dict(response.getheaders())
        finally:
            conn.close()

    def raw_fetch(self, path):
        """Capture exact bounded wire bytes after verified loopback TLS."""
        with socket.create_connection(("127.0.0.1", self.server.server_port),
                                      timeout=3) as stream:
            with self.context.wrap_socket(stream, server_hostname="localhost") as tls:
                self.assertEqual(tls.version(), "TLSv1.2")
                tls.sendall(b"GET " + path.encode("ascii") +
                            b" HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n")
                data = bytearray()
                while len(data) < 4096:
                    part = tls.recv(4096 - len(data))
                    if not part:
                        return bytes(data)
                    data.extend(part)
        self.fail("Wire response exceeded fixture bound")

    def test_exact_wire_vectors(self):
        # Independent expected bytes for the significant malformed cases.
        expected = {
            "/wire/duplicate": b"Content-Length: 2\r\nContent-Length: 2\r\n\r\nOK",
            "/wire/conflict": b"Content-Length: 2\r\nTransfer-Encoding: chunked\r\n\r\n2\r\nOK\r\n0\r\n\r\n",
            "/wire/short": b"Content-Length: 3\r\n\r\nOK",
            "/wire/long": b"Content-Length: 1\r\n\r\nOK",
            "/wire/unterminated": b"Transfer-Encoding: chunked\r\n\r\n2\r\nOK\r\n",
            "/wire/missing": b"\r\nOK",
            "/wire/invalid": b"Content-Length: 2,2\r\n\r\nOK",
            "/wire/length": b"Content-Length: 2\r\n\r\nOK",
            "/wire/chunked": b"Transfer-Encoding: chunked\r\n\r\n1\r\nO\r\n1\r\nK\r\n0\r\n\r\n",
        }
        self.assertEqual(set(expected), set(WIRE))
        for path, response in expected.items():
            with self.subTest(path=path):
                self.assertEqual(self.raw_fetch(path),
                                 b"HTTP/1.1 200 OK\r\nConnection: close\r\n" + response)

    def test_host_chunked_decode_and_truncation(self):
        self.assertEqual(self.fetch("/wire/chunked")[:2], (200, b"OK"))
        # Bounded read(n) can return a short body without IncompleteRead.
        status, body, headers = self.fetch("/wire/short")
        self.assertEqual((status, body, headers["Content-Length"]), (200, b"OK", "3"))
        self.assertLess(len(body), int(headers["Content-Length"]))
        with self.assertRaises(http.client.IncompleteRead):
            self.fetch("/wire/unterminated")

    def test_synthetic_query_not_reflected(self):
        value = "PWQA-synthetic-query-canary"
        response = self.raw_fetch("/wire/length?" + value)
        self.assertNotIn(value.encode(), response)
        self.assertTrue(response.endswith(b"\r\n\r\nOK"))

    def test_stalled_response(self):
        # The server never emits the missing stage until the client timeout.
        # Explicit events avoid sleep-based assumptions about request arrival.
        for stage in ("header", "body"):
            with self.subTest(stage=stage):
                self.server.stall_entered.clear()
                self.server.stall_release.clear()
                conn = http.client.HTTPSConnection(
                    "localhost", self.server.server_port, context=self.context, timeout=3)
                try:
                    conn.request("GET", "/stall/" + stage)
                    self.assertTrue(self.server.stall_entered.wait(3))
                    conn.sock.settimeout(0.2)
                    if stage == "body":
                        response = conn.getresponse()
                        self.assertEqual(response.status, 200)
                    with self.assertRaises(TimeoutError):
                        if stage == "header":
                            conn.getresponse()
                        else:
                            response.read(2)
                finally:
                    self.server.stall_release.set()
                    conn.close()
                self.assertEqual(self.fetch("/ok")[:2], (200, b"OK"))

    def test_success(self):
        self.assertEqual(self.fetch("/ok")[:2], (200, b"OK"))

    def test_wrong_body(self):
        self.assertEqual(self.fetch("/bad")[:2], (200, b"NO"))

    def test_large_body(self):
        self.assertEqual(len(self.fetch("/large")[1]), 8193)

    def test_rate_limit(self):
        status, _, headers = self.fetch("/rate")
        self.assertEqual(status, 429)
        self.assertEqual(headers["Retry-After"], "120")

    def test_redirect_not_followed(self):
        status, _, headers = self.fetch("/redirect")
        self.assertEqual(status, 302)
        self.assertEqual(headers["Location"], "https://example.invalid/")

    def test_untrusted_certificate(self):
        with self.assertRaises(ssl.SSLCertVerificationError):
            self.fetch("/ok", ssl.create_default_context())

    def test_hostname_mismatch(self):
        with self.assertRaises(ssl.SSLCertVerificationError):
            self.fetch("/ok", host="127.0.0.1")


if __name__ == "__main__":
    unittest.main(verbosity=2)
