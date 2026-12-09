"""Disposable public certificate fixtures; no device or network access."""
import hashlib
import pathlib
import runpy
import ssl
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
VERIFY = runpy.run_path(str(ROOT / "tools/verify_tls_fixture_identity.py"))["verify"]
HANDSHAKE = runpy.run_path(str(ROOT / "tests/mtls_memory_test.py"))["handshake"]


def openssl(*args):
    subprocess.run(["openssl", *map(str, args)], check=True, timeout=10,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def make_ca(folder, name):
    cert, key = folder / (name + ".pem"), folder / (name + ".key")
    openssl("req", "-x509", "-newkey", "ec", "-pkeyopt",
            "ec_paramgen_curve:prime256v1", "-nodes", "-days", "1",
            "-subj", "/CN=" + name, "-addext",
            "basicConstraints=critical,CA:TRUE,pathlen:0", "-addext",
            "keyUsage=critical,keyCertSign,cRLSign", "-keyout", key, "-out", cert)
    return cert, key


def make_leaf(folder, name, issuer, san, usage="serverAuth"):
    cert, key, csr, ext = (folder / (name + suffix)
                           for suffix in (".pem", ".key", ".csr", ".ext"))
    ext.write_text("basicConstraints=critical,CA:FALSE\n"
                   "keyUsage=critical,digitalSignature\n"
                   f"extendedKeyUsage={usage}\nsubjectAltName={san}\n"
                   "subjectKeyIdentifier=hash\nauthorityKeyIdentifier=keyid\n")
    openssl("req", "-new", "-newkey", "ec", "-pkeyopt",
            "ec_paramgen_curve:prime256v1", "-nodes", "-subj",
            "/CN=powerwatch.invalid", "-keyout", key, "-out", csr)
    openssl("x509", "-req", "-in", csr, "-CA", issuer[0], "-CAkey", issuer[1],
            "-CAcreateserial", "-days", "1", "-extfile", ext, "-out", cert)
    return cert


def digest(path):
    return hashlib.sha256(ssl.PEM_cert_to_DER_cert(path.read_text())).hexdigest()


class FixtureIdentityTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        tmp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(tmp.cleanup)
        cls.folder = pathlib.Path(tmp.name)
        cls.ca = make_ca(cls.folder, "fixture-root")
        cls.other = make_ca(cls.folder, "other-root")
        cls.leaf = make_leaf(cls.folder, "valid", cls.ca, "DNS:powerwatch.invalid")
        cls.alternate = make_leaf(cls.folder, "alternate", cls.ca,
                                  "DNS:powerwatch.invalid")
        cls.wrong = make_leaf(cls.folder, "wrong", cls.ca, "DNS:other.invalid")
        cls.wild = make_leaf(cls.folder, "wild", cls.ca, "DNS:*.invalid")
        cls.extra = make_leaf(cls.folder, "extra", cls.ca,
                              "DNS:powerwatch.invalid,DNS:other.invalid")
        cls.role = make_leaf(cls.folder, "role", cls.ca,
                             "DNS:powerwatch.invalid", "clientAuth")

    def connect(self, leaf, trust=None, host="powerwatch.invalid"):
        """Use only the selected private root, with no system trust fallback."""
        server = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        client = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
        for context in (client, server):
            context.minimum_version = ssl.TLSVersion.TLSv1_2
            context.maximum_version = ssl.TLSVersion.TLSv1_2
        server.load_cert_chain(leaf, leaf.with_suffix(".key"))
        client.load_verify_locations(cafile=str(trust or self.ca[0]))
        self.assertEqual(client.verify_mode, ssl.CERT_REQUIRED)
        self.assertTrue(client.check_hostname)
        self.assertEqual(client.cert_store_stats()["x509_ca"], 1)
        return HANDSHAKE(server, client, host)

    def test_real_handshake_exact_leaf(self):
        evidence = VERIFY(self.ca[0], self.leaf, digest(self.ca[0]), digest(self.leaf))
        for leaf, expected in ((self.leaf, True), (self.alternate, False)):
            with self.subTest(expected=expected):
                server, client, server_in, client_out = self.connect(leaf)
                self.assertEqual(client.version(), "TLSv1.2")
                self.assertFalse(client.session_reused)
                observed = hashlib.sha256(client.getpeercert(binary_form=True)).hexdigest()
                admitted = observed == evidence["leaf_der_sha256"]
                self.assertEqual(admitted, expected)
                if admitted:
                    client.write(b"QA")
                    server_in.write(client_out.read())
                    self.assertEqual(server.read(2), b"QA")
                else:
                    # No application data is sent for a different valid leaf.
                    self.assertEqual(client_out.pending, 0)
                    with self.assertRaises(ssl.SSLWantReadError):
                        server.read(2)

    def test_real_handshake_no_trust_or_name_fallback(self):
        for trust, hostname in ((self.other[0], "powerwatch.invalid"),
                                (self.ca[0], "other.invalid")):
            with self.subTest(hostname=hostname), self.assertRaises(ssl.SSLCertVerificationError):
                self.connect(self.leaf, trust, hostname)

    def test_exact_chain(self):
        report = VERIFY(self.ca[0], self.leaf, digest(self.ca[0]), digest(self.leaf))
        self.assertTrue(report["host_certificate_checks"])
        self.assertFalse(report["device_admission"])
        self.assertFalse(report["physical_acceptance"])

    def test_no_alternative_identity_or_role(self):
        for leaf in (self.wrong, self.wild, self.extra, self.role):
            with self.subTest(leaf=leaf.name), self.assertRaises(ValueError):
                VERIFY(self.ca[0], leaf, digest(self.ca[0]), digest(leaf))

    def test_wrong_ca_or_digest(self):
        for root, expected in ((self.other[0], digest(self.other[0])),
                               (self.ca[0], "0" * 64)):
            with self.assertRaises(ValueError):
                VERIFY(root, self.leaf, expected, digest(self.leaf))
        with self.assertRaises(ValueError):
            VERIFY(self.ca[0], self.leaf, digest(self.ca[0]), "a" * 64)

    def test_invalid_input(self):
        for data in (self.ca[1].read_bytes(),
                     self.leaf.read_bytes() * 2, b"x" * 8193):
            path = self.folder / "bad.pem"
            path.write_bytes(data)
            with self.assertRaises(ValueError):
                VERIFY(self.ca[0], path, digest(self.ca[0]), "a" * 64)
        path.unlink()
        path.symlink_to(self.leaf)
        with self.assertRaises(ValueError):
            VERIFY(self.ca[0], path, digest(self.ca[0]), digest(self.leaf))


if __name__ == "__main__":
    unittest.main(verbosity=2)
