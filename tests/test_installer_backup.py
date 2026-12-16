import pathlib
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
SCRIPT = (ROOT / "install.sh").read_text()
HELPERS = SCRIPT[SCRIPT.index("link_with_backup() {"):SCRIPT.index("clean_build_caches() {")]


class GtkBackupTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = pathlib.Path(self.tmp.name)
        self.source = self.root / "source.css"
        self.source.write_text("/* Liquid Glass GTK */\n")
        self.target = self.root / "gtk.css"
        self.backup = self.root / "gtk.css.bak"

    def run_helper(self, name, *args, check=True):
        return subprocess.run(
            ["bash", "-eu", "-c", HELPERS + '\n"$@"', "test", name,
             *map(str, args)], check=check, capture_output=True, text=True)

    def install(self, check=True):
        return self.run_helper("link_with_backup", self.source, self.target,
                               self.backup, check=check)

    def restore(self):
        self.run_helper("restore_backup", self.target, self.backup)

    def test_dangling_symlink_round_trip(self):
        self.target.symlink_to("missing.css")
        self.install()
        self.assertFalse(self.target.is_symlink())
        self.restore()
        self.assertTrue(self.target.is_symlink())
        self.assertEqual(self.target.readlink(), pathlib.Path("missing.css"))

    def test_regular_file_round_trip_and_reinstall(self):
        self.target.write_text("original")
        self.install()
        self.install()
        self.restore()
        self.assertEqual(self.target.read_text(), "original")

    def test_backup_collision_preserves_both_files(self):
        self.target.write_text("current")
        self.backup.write_text("older")
        self.assertNotEqual(self.install(check=False).returncode, 0)
        self.assertEqual(self.target.read_text(), "current")
        self.assertEqual(self.backup.read_text(), "older")

    def test_user_edit_survives_uninstall(self):
        self.target.write_text("original")
        self.install()
        self.target.write_text("new user configuration")
        self.restore()
        self.assertEqual(self.target.read_text(), "new user configuration")
        self.assertEqual(self.backup.read_text(), "original")


if __name__ == "__main__":
    unittest.main()
