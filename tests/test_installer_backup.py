import pathlib
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
SCRIPT = (ROOT / "install.sh").read_text()
HELPERS = SCRIPT[SCRIPT.index("# True when installing over target_file"):
                 SCRIPT.index("clean_build_caches() {")]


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

    def test_backup_collides_matches_install_precondition(self):
        self.assertTrue(self.run_helper("backup_collides", self.target,
                                        self.backup, check=False).returncode != 0)
        self.target.write_text("current")
        self.assertNotEqual(
            self.run_helper("backup_collides", self.target, self.backup,
                            check=False).returncode, 0)
        self.backup.write_text("older")
        self.assertEqual(
            self.run_helper("backup_collides", self.target, self.backup,
                            check=False).returncode, 0)

    def test_user_edit_survives_uninstall(self):
        self.target.write_text("original")
        self.install()
        self.target.write_text("new user configuration")
        self.restore()
        self.assertEqual(self.target.read_text(), "new user configuration")
        self.assertEqual(self.backup.read_text(), "original")


class ThemeRestoreTargetTests(unittest.TestCase):
    NAME = "LiquidGlass"

    def decide(self, before, saved, after):
        helpers = HELPERS + '\ntheme_restore_target "$@"'
        return subprocess.run(
            ["bash", "-eu", "-c", helpers, "test", before, saved, after,
             self.NAME], check=True, capture_output=True, text=True).stdout

    def test_restores_saved_theme_when_session_still_ours(self):
        self.assertEqual(self.decide("'LiquidGlass'", "'Yaru-dark'\n", "'LiquidGlass'"),
                         "'Yaru-dark'\n")

    def test_restores_when_extension_disable_reset_to_adwaita(self):
        # The extension's disable handler switches to Adwaita after our read.
        self.assertEqual(self.decide("'LiquidGlass'", "'Yaru-dark'\n", "'Adwaita'"),
                         "'Yaru-dark'\n")

    def test_restores_when_live_read_failed(self):
        self.assertEqual(self.decide("'LiquidGlass'", "'Yaru-dark'\n", ""),
                         "'Yaru-dark'\n")

    def test_keeps_user_choice_when_theme_changed(self):
        self.assertEqual(self.decide("'Yaru-dark'", "'Adwaita'\n", "'Yaru-dark'"), "")

    def test_legacy_install_without_record_clears_our_theme(self):
        self.assertEqual(self.decide("'LiquidGlass'", "", "'Adwaita'"), "Adwaita\n")

    def test_empty_saved_record_is_ignored(self):
        self.assertEqual(self.decide("'Yaru-dark'", "\n", "'Yaru-dark'"), "")



if __name__ == "__main__":
    unittest.main()
