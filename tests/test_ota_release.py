"""RSA-2048 signature and manifest verification (no private key in repo)."""
import hashlib
import json
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

from scripts.ota_release import prepare, sign, validate_version


class ReleaseTests(unittest.TestCase):
    def test_version_strict(self):
        self.assertEqual(validate_version('1.2.3'), '1.2.3')
        for value in ['1.2.3-dev', '1.2', '1.2.3/evil', 'v1.2.3']:
            with self.assertRaises(ValueError): validate_version(value)

    def test_generated_header_and_signature(self):
        with tempfile.TemporaryDirectory() as d:
            d = Path(d)
            private, public = d / 'private.key', d / 'public.pem'
            subprocess.run(['openssl', 'genrsa', '-out', str(private), '2048'],
                           check=True, stdout=subprocess.DEVNULL)
            subprocess.run(['openssl', 'pkey', '-in', str(private), '-pubout',
                            '-out', str(public)], check=True, stdout=subprocess.DEVNULL)
            prepare(public, d / 'ota.h')
            header = (d / 'ota.h').read_text(encoding="utf-8")
            self.assertIn('REEF_OTA_PUBLIC_KEY_PEM', header)
            self.assertNotIn('PRIVATE KEY', header)
            fw = d / 'firmware.bin'
            fw.write_bytes(b'\xe9' + b'\x11'*4096)
            sign(private, public, fw, '1.2.3', d / 'dist')
            release = json.loads((d/'dist/release-manifest.json').read_text(encoding="utf-8"))
            payload = (d/'dist'/release['asset']).read_bytes()
            length = struct.unpack('<I', payload[-4:])[0]
            self.assertEqual(length, 256)
            self.assertEqual(payload[:-260], fw.read_bytes())
            self.assertEqual(hashlib.sha256(payload).hexdigest(), release['sha256'])
            self.assertEqual(release['board'], 'esp8266-d1-mini')
            self.assertNotEqual(hashlib.sha256(payload[:-261] + b'0' + payload[-260:]).hexdigest(),
                                release['sha256'])
            with self.assertRaises(ValueError):
                sign(private, public, fw, '1.2.4-dev', d/'dist')

if __name__ == '__main__': unittest.main()
