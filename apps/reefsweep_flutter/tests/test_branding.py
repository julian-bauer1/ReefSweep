"""Checks branded source icons and Flutter asset without Android SDK."""
from pathlib import Path
from tempfile import TemporaryDirectory
import importlib.util
import shutil
import subprocess
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]

class BrandingTests(unittest.TestCase):
    def test_asset_declared_and_present(self):
        self.assertTrue((ROOT / 'assets/branding/reefsweep_white.png').is_file())
        self.assertIn('assets/branding/reefsweep_white.png',
                      (ROOT / 'pubspec.yaml').read_text(encoding='utf-8'))

    def test_transparent_icon_source_matches_android(self):
        for density in ('mdpi','hdpi','xhdpi','xxhdpi','xxxhdpi'):
            rel = f'mipmap-{density}/ic_launcher.png'
            source = ROOT / 'branding/android' / rel
            android = ROOT / 'android/app/src/main/res' / rel
            self.assertTrue(source.is_file(), rel)
            self.assertTrue(android.is_file(), rel)
            self.assertEqual(source.read_bytes(), android.read_bytes(), rel)

    def test_platform_configuration_restores_icons(self):
        script = ROOT / 'scripts/configure_platforms.py'
        with TemporaryDirectory() as temp:
            temp_root = Path(temp)
            shutil.copytree(ROOT / 'branding', temp_root / 'branding')
            (temp_root / 'scripts').mkdir()
            shutil.copy2(script, temp_root / 'scripts/configure_platforms.py')
            manifest = temp_root / 'android/app/src/main/AndroidManifest.xml'
            manifest.parent.mkdir(parents=True)
            manifest.write_text('<manifest><application android:label="reefsweep" /></manifest>', encoding="utf-8")
            subprocess.run([sys.executable, str(temp_root / 'scripts/configure_platforms.py')],
                           check=True, capture_output=True)
            self.assertIn('android:label="ReefSweep"', manifest.read_text(encoding="utf-8"))
            for density in ('mdpi','hdpi','xhdpi','xxhdpi','xxxhdpi'):
                rel = f'mipmap-{density}/ic_launcher.png'
                self.assertEqual((temp_root / 'branding/android' / rel).read_bytes(),
                                 (temp_root / 'android/app/src/main/res' / rel).read_bytes())

if __name__ == '__main__':
    unittest.main()
