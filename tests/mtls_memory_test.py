"""Qualify synthetic host mTLS evidence in memory, without opening sockets."""

import hashlib
import pathlib
import ssl
import subprocess
import tempfile
import unittest

# OpenSSL options for a new unencrypted P-256 key.
NEW_EC_KEY = (
    "-newkey",
    "ec",
    "-pkeyopt",
    "ec_paramgen_curve:prime256v1",
    "-nodes",
)


def openssl(*args):
    """Run OpenSSL without emitting certificate or key material."""
    subprocess.run(
        ["openssl", *map(str, args)],
        check=True,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        timeout=15,
    )


def ca(folder, name):
    """Generate a disposable CA for the isolated fixture."""
    key = folder / (name + ".key")
    cert = folder / (name + ".pem")
    openssl(
        *("req", "-x509", *NEW_EC_KEY, "-days", "1", "-subj", "/CN=" + name),
        *("-addext", "basicConstraints=critical,CA:TRUE"),
        *("-addext", "keyUsage=critical,keyCertSign,cRLSign"),
        *("-keyout", key, "-out", cert),
    )
    return cert, key


def leaf(folder, name, issuer, usage, common_name):
    """Issue a disposable certificate with an explicit extended usage."""
    key = folder / (name + ".key")
    cert = folder / (name + ".pem")
    csr = folder / (name + ".csr")
    ext = folder / (name + ".ext")
    ext.write_text(
        "basicConstraints=critical,CA:FALSE\n"
        "keyUsage=critical,digitalSignature\n"
        f"extendedKeyUsage={usage}\n"
        "subjectAltName=DNS:powerwatch.invalid\n",
        encoding="ascii",
    )
    openssl(
        *("req", "-new", *NEW_EC_KEY, "-subj", "/CN=" + common_name),
        *("-keyout", key, "-out", csr),
    )
    openssl(
        *("x509", "-req", "-in", csr),
        *("-CA", issuer[0], "-CAkey", issuer[1], "-CAcreateserial"),
        *("-days", "1", "-extfile", ext, "-out", cert),
    )
    return cert, key


def fingerprint(cert):
    """Fingerprint the exact DER leaf, never its display name."""
    der = ssl.PEM_cert_to_DER_cert(cert.read_text(encoding="ascii"))
    return hashlib.sha256(der).digest()


def handshake(server_context, client_context, hostname):
    """Drive a bounded TLS handshake through paired memory BIOs."""
    server_in, server_out = ssl.MemoryBIO(), ssl.MemoryBIO()
    client_in, client_out = ssl.MemoryBIO(), ssl.MemoryBIO()
    server = server_context.wrap_bio(server_in, server_out, server_side=True)
    client = client_context.wrap_bio(
        client_in, client_out, server_hostname=hostname
    )
    completed = [False, False]
    for _ in range(64):
        for index, peer in enumerate((client, server)):
            if not completed[index]:
                try:
                    peer.do_handshake()
                    completed[index] = True
                except (ssl.SSLWantReadError, ssl.SSLWantWriteError):
                    pass
        server_in.write(client_out.read())
        client_in.write(server_out.read())
        if all(completed):
            return server, client, server_in, client_out
    raise AssertionError("Handshake did not converge")


class MutualTlsTests(unittest.TestCase):
    """Test trust, role and endpoint verification with actual host TLS."""

    @classmethod
    def setUpClass(cls):
        """Create the disposable CA and certificates once for all tests."""
        cls.temp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.temp.cleanup)
        folder = pathlib.Path(cls.temp.name)
        trusted = ca(folder, "fixture-ca")
        other = ca(folder, "other-ca")
        cls.trust = trusted[0]
        cls.other_trust = other[0]
        cls.server_cert = leaf(
            folder, "server", trusted, "serverAuth", "server"
        )
        cls.reader = leaf(folder, "reader", trusted, "clientAuth", "reader")
        cls.same_name = leaf(
            folder, "unlisted", trusted, "clientAuth", "reader"
        )
        cls.untrusted = leaf(
            folder, "untrusted", other, "clientAuth", "reader"
        )
        cls.wrong_usage = leaf(
            folder, "wrong", trusted, "serverAuth", "reader"
        )
        cls.allowed = fingerprint(cls.reader[0])

    def connect(self, credential, hostname="powerwatch.invalid", trust=None):
        """Create independent contexts, no session reuse or external I/O."""
        server = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        server.minimum_version = ssl.TLSVersion.TLSv1_2
        server.verify_mode = ssl.CERT_REQUIRED
        server.load_verify_locations(cafile=str(self.trust))
        server.load_cert_chain(*self.server_cert)
        server.num_tickets = 0
        client = ssl.create_default_context(cafile=str(trust or self.trust))
        client.minimum_version = ssl.TLSVersion.TLSv1_2
        if credential is not None:
            client.load_cert_chain(*credential)
        return handshake(server, client, hostname)

    def test_verified_reader(self):
        server, client, server_in, client_out = self.connect(self.reader)
        der = server.getpeercert(binary_form=True)
        self.assertEqual(hashlib.sha256(der).digest(), self.allowed)
        self.assertFalse(server.session_reused)
        self.assertIn(server.version(), ("TLSv1.2", "TLSv1.3"))
        self.assertEqual(client.write(b"fixture"), 7)
        server_in.write(client_out.read())
        self.assertEqual(server.read(7), b"fixture")

    def test_trusted_but_unlisted(self):
        server, _, _, _ = self.connect(self.same_name)
        self.assertNotEqual(
            hashlib.sha256(server.getpeercert(binary_form=True)).digest(),
            self.allowed,
        )

    def test_missing_certificate(self):
        with self.assertRaises(ssl.SSLError):
            self.connect(None)

    def test_untrusted_certificate(self):
        with self.assertRaises(ssl.SSLError):
            self.connect(self.untrusted)

    def test_wrong_client_usage(self):
        with self.assertRaises(ssl.SSLError):
            self.connect(self.wrong_usage)

    def test_wrong_server_identity(self):
        with self.assertRaises(ssl.SSLError):
            self.connect(self.reader, hostname="wrong.invalid")

    def test_untrusted_server(self):
        with self.assertRaises(ssl.SSLError):
            self.connect(self.reader, trust=self.other_trust)


if __name__ == "__main__":
    unittest.main(verbosity=2)
