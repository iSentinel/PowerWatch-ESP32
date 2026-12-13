"""Exercise a disposable loopback HTTPS fixture, not ESP32 or live services."""

import http.client
import http.server
import pathlib
import ssl
import subprocess
import tempfile
import threading
import unittest


class Fixture(http.server.BaseHTTPRequestHandler):
    """Small synthetic heartbeat/HTTP failure endpoint."""

    def log_message(self, *_args):
        """Never log request paths."""

    def do_GET(self):
        """Return deterministic responses without external dependencies."""
        responses = {
            "/ok": (200, b"OK", {}),
            "/bad": (200, b"NO", {}),
            "/large": (200, bytes(8193), {}),
            "/rate": (429, b"retry", {"Retry-After": "120"}),
            "/redirect": (302, b"", {"Location": "https://example.invalid/"}),
        }
        status, body, headers = responses.get(self.path, (404, b"", {}))
        self.send_response(status)
        self.send_header("Content-Length", str(len(body)))
        for key, value in headers.items():
            self.send_header(key, value)
        self.end_headers()
        self.wfile.write(body)


def create_certificate(directory):
    """Generate a disposable self-signed localhost trust anchor."""
    cert, key = directory / "cert.pem", directory / "key.pem"
    subprocess.run(
        [
            "openssl",
            "req",
            "-x509",
            "-newkey",
            "rsa:2048",
            "-nodes",
            "-days",
            "1",
            "-subj",
            "/CN=localhost",
            "-addext",
            "subjectAltName=DNS:localhost",
            "-keyout",
            str(key),
            "-out",
            str(cert),
        ],
        check=True,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    return cert, key


class TlsFixtureTests(unittest.TestCase):
    """Check actual host TLS verification and deterministic fixture
    behavior.
    """

    @classmethod
    def setUpClass(cls):
        """Create the temporary certificate and start the local server."""
        cls.temp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.temp.cleanup)
        cert, key = create_certificate(pathlib.Path(cls.temp.name))
        cls.context = ssl.create_default_context(cafile=str(cert))
        cls.server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Fixture)
        cls.addClassCleanup(cls.server.server_close)
        server_context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        server_context.minimum_version = ssl.TLSVersion.TLSv1_2
        server_context.load_cert_chain(cert, key)
        cls.server.socket = server_context.wrap_socket(
            cls.server.socket, server_side=True
        )
        cls.thread = threading.Thread(
            target=cls.server.serve_forever, daemon=True
        )
        cls.thread.start()
        cls.addClassCleanup(cls.thread.join, 3)
        cls.addClassCleanup(cls.server.shutdown)

    def fetch(self, path, context=None, host="localhost"):
        """Read only the loopback fixture; no automatic redirect following."""
        conn = http.client.HTTPSConnection(
            host,
            self.server.server_port,
            context=context or self.context,
            timeout=3,
        )
        try:
            conn.request("GET", path)
            response = conn.getresponse()
            return (
                response.status,
                response.read(8194),
                dict(response.getheaders()),
            )
        finally:
            conn.close()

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
