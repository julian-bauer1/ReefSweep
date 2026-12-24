"""Host-only safety tests for Android scaffold validation and recovery."""
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch
import importlib.util
import unittest

FILE = Path(__file__).resolve().parents[1] / 'scripts' / 'repair_android.py'
spec = importlib.util.spec_from_file_location('repair_android', FILE)
repair_android = importlib.util.module_from_spec(spec)
spec.loader.exec_module(repair_android)


def sample_android(root: Path, kts=True):
    android = root / 'android'
    android.joinpath('app/src/main').mkdir(parents=True)
    android.joinpath('gradle/wrapper').mkdir(parents=True)
    suffix = '.kts' if kts else ''
    for name in ('settings.gradle', 'build.gradle', 'app/build.gradle'):
        (android / (name + suffix)).write_text('plugins {}\n', encoding="utf-8")
    (android / 'app/src/main/AndroidManifest.xml').write_text('<manifest><application /></manifest>', encoding="utf-8")
    (android / 'gradle/wrapper/gradle-wrapper.properties').write_text('distributionUrl=dummy', encoding="utf-8")
    (root / '.metadata').write_text('version: test', encoding="utf-8")


class AndroidRepairTests(unittest.TestCase):
    def test_missing_android_is_reported(self):
        with TemporaryDirectory() as tmp:
            self.assertTrue(any('fehlt' in i for i in repair_android.inspect_android(Path(tmp))))

    def test_kotlin_dsl_is_valid(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            sample_android(root)
            self.assertEqual(repair_android.inspect_android(root), [])

    def test_both_gradle_dialects_is_invalid(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            sample_android(root)
            (root / 'android/app/build.gradle').write_text('android {}', encoding="utf-8")
            self.assertTrue(any('gleichzeitig' in i for i in repair_android.inspect_android(root)))

    def test_regenerate_backs_up_android_without_touching_dart(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            sample_android(root)
            (root / 'android/keep.txt').write_text('original android', encoding="utf-8")
            (root / 'lib').mkdir()
            (root / 'lib/main.dart').write_text('real app code', encoding="utf-8")
            (root / 'scripts').mkdir()
            (root / 'scripts/configure_platforms.py').write_text('pass', encoding="utf-8")

            def generate_mock(target):
                target.mkdir(parents=True)
                sample_android(target)
                (target / 'android/new.txt').write_text('fresh android', encoding="utf-8")

            with patch.object(repair_android, 'run_flutter_create', side_effect=generate_mock), \
                 patch.object(repair_android.subprocess, 'run'):
                backup = repair_android.repair(root)
            self.assertIsNotNone(backup)
            self.assertEqual((backup / 'keep.txt').read_text(encoding="utf-8"), 'original android')
            self.assertEqual((root / 'android/new.txt').read_text(encoding="utf-8"), 'fresh android')
            self.assertEqual((root / 'lib/main.dart').read_text(encoding="utf-8"), 'real app code')
            self.assertEqual(repair_android.inspect_android(root), [])

    def test_restores_android_when_manifest_configuration_fails(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            sample_android(root)
            (root / 'android/keep.txt').write_text('original', encoding="utf-8")

            def generate_mock(target):
                target.mkdir(parents=True)
                sample_android(target)

            with patch.object(repair_android, 'run_flutter_create', side_effect=generate_mock), \
                 patch.object(repair_android.subprocess, 'run', side_effect=RuntimeError('config failed')):
                with self.assertRaisesRegex(RuntimeError, 'config failed'):
                    repair_android.repair(root)
            self.assertEqual((root / 'android/keep.txt').read_text(encoding="utf-8"), 'original')
            self.assertEqual(repair_android.inspect_android(root), [])

    def test_existing_android_is_preserved_on_failure(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            sample_android(root)
            (root / 'android/keep.txt').write_text('preserve', encoding="utf-8")
            # Flutter generation crashes before touching the working Android tree.
            with patch.object(repair_android, 'run_flutter_create', side_effect=RuntimeError('no SDK')):
                with self.assertRaisesRegex(RuntimeError, 'no SDK'):
                    repair_android.repair(root)
            self.assertEqual((root / 'android/keep.txt').read_text(encoding="utf-8"), 'preserve')


if __name__ == '__main__':
    unittest.main()
