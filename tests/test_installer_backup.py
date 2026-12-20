import os
import pathlib
import shutil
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

    def run_helper(self, name, *args, check=True, env=None):
        return subprocess.run(
            ["bash", "-eu", "-c", HELPERS + '\n"$@"', "test", name,
             *map(str, args)], check=check, capture_output=True, text=True,
            env=env)

    def install(self, check=True, env=None):
        return self.run_helper("link_with_backup", self.source, self.target,
                               self.backup, check=check, env=env)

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

    def test_failed_install_leaves_no_backup_that_blocks_retry(self):
        self.target.write_text("original")
        self.source.rename(self.root / "missing.css")
        self.assertNotEqual(self.install(check=False).returncode, 0)
        self.assertEqual(self.target.read_text(), "original")
        self.assertFalse(self.backup.exists())

    def test_open_writer_keeps_writing_to_the_backup(self):
        # The original inode is moved into the backup, so a process that still
        # has the file open does not lose an edit made after installation.
        self.target.write_text("original")
        fd = os.open(self.target, os.O_WRONLY | os.O_APPEND)
        self.install()
        os.write(fd, b"edited-while-open\n")
        os.close(fd)
        self.assertIn("edited-while-open", self.backup.read_text())
        self.assertNotIn("edited-while-open", self.target.read_text())

    def test_reinstall_does_not_leave_staging_files(self):
        self.target.write_text("original")
        self.install()
        self.install()
        leftovers = [p.name for p in self.root.iterdir()
                     if p.name.startswith("gtk.css.") and p.name != "gtk.css.bak"]
        self.assertEqual(leftovers, [])

    def test_failed_rollback_keeps_the_only_original_copy(self):
        # When publishing the staged CSS fails and putting the backup back fails
        # too, the backup holds the user's only copy. It must survive and be
        # reported, not be deleted to make a retry look clean.
        self.target.write_text("original")
        shim_dir = self.root / "shim"
        shim_dir.mkdir()
        shim = shim_dir / "mv"
        shim.write_text(
            "#!/bin/sh\n"
            "# Fail any rename whose destination is the GTK CSS target.\n"
            "for last; do :; done\n"
            'case "${last}" in */gtk.css) exit 1 ;; esac\n'
            f'exec {shutil.which("mv")} "$@"\n')
        shim.chmod(0o755)
        env = dict(os.environ, PATH=f"{shim_dir}{os.pathsep}{os.environ['PATH']}")
        result = self.install(check=False, env=env)
        self.assertNotEqual(result.returncode, 0)
        self.assertTrue(self.backup.exists())
        self.assertEqual(self.backup.read_text(), "original")
        self.assertIn("your original CSS is at", result.stderr)


class BackupPreflightTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        # A directory name containing the old pair separator must not confuse the
        # preflight: paths are passed positionally now.
        self.root = pathlib.Path(self.tmp.name) / "home|with|pipes"
        self.root.mkdir()
        self.target = self.root / "gtk.css"
        self.backup = self.root / "gtk.css.bak"

    def preflight(self, *args):
        return subprocess.run(
            ["bash", "-eu", "-c", HELPERS + '\npreflight_backups "$@"', "test",
             *map(str, args)], check=False, capture_output=True, text=True)

    def test_no_collision_when_paths_contain_pipe(self):
        self.target.write_text("current")
        self.assertEqual(self.preflight(self.target, self.backup).returncode, 0)

    def test_detects_collision_in_second_pair(self):
        other_target = self.root / "gtk4.css"
        other_backup = self.root / "gtk4.css.bak"
        self.target.write_text("current")
        other_target.write_text("current4")
        other_backup.write_text("older4")
        result = self.preflight(self.target, self.backup,
                                other_target, other_backup)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn(str(other_backup), result.stderr)


class ThemeRestoreTargetTests(unittest.TestCase):
    NAME = "LiquidGlass"

    def decide(self, before, saved, after, pending=None):
        helpers = HELPERS + '\ntheme_restore_target "$@"'
        args = [before, saved, after, self.NAME]
        if pending is not None:
            args.append(pending)
        return subprocess.run(
            ["bash", "-eu", "-c", helpers, "test", *args],
            check=True, capture_output=True, text=True).stdout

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

    def test_saved_theme_name_keeps_spaces(self):
        self.assertEqual(self.decide("'LiquidGlass'", "'My Theme'\n", "'LiquidGlass'"),
                         "'My Theme'\n")

    def test_pending_restore_retries_while_session_is_adwaita(self):
        # A previous uninstall failed after the disable handler reset the theme.
        self.assertEqual(self.decide("'Adwaita'", "'Yaru-dark'\n", "'Adwaita'", "1"),
                         "'Yaru-dark'\n")

    def test_pending_restore_does_not_override_user_choice(self):
        self.assertEqual(self.decide("'Yaru-dark'", "'Adwaita'\n", "'Yaru-dark'", "1"), "")

    def test_no_retry_without_pending_marker(self):
        self.assertEqual(self.decide("'Adwaita'", "'Yaru-dark'\n", "'Adwaita'"), "")


class RecordScopeTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = pathlib.Path(self.tmp.name)
        self.record = self.root / "gtk-theme"
        self.install_record = self.root / "gtk-theme.install"
        self.record.write_text("'Yaru-dark'\n")

    def check(self, install_dir):
        return subprocess.run(
            ["bash", "-eu", "-c", HELPERS + '\nrecord_matches_install "$@"', "test",
             str(self.record), str(self.install_record), install_dir],
            check=False, capture_output=True, text=True).returncode

    def test_record_from_another_checkout_is_rejected(self):
        self.install_record.write_text("/home/someone/checkout-a\n")
        self.assertNotEqual(self.check("/home/someone/checkout-b"), 0)

    def test_record_without_install_marker_is_rejected(self):
        self.assertNotEqual(self.check("/home/someone/checkout-a"), 0)

    def test_record_from_same_checkout_is_accepted(self):
        self.install_record.write_text("/home/someone/checkout-a\n")
        self.assertEqual(self.check("/home/someone/checkout-a"), 0)



class RecordIsOursTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = pathlib.Path(self.tmp.name)
        self.record = self.root / "gtk-theme"
        self.install_record = self.root / "gtk-theme.install"

    def ours(self, install_dir):
        return subprocess.run(
            ["bash", "-eu", "-c", HELPERS + '\nrecord_is_ours "$@"', "test",
             str(self.record), str(self.install_record), install_dir],
            check=False, capture_output=True, text=True).returncode

    def test_record_tagged_for_another_checkout_is_not_ours(self):
        self.record.write_text("'Yaru-dark'\n")
        self.install_record.write_text("/home/someone/checkout-a\n")
        self.assertNotEqual(self.ours("/home/someone/checkout-b"), 0)

    def test_record_tagged_for_this_checkout_is_ours(self):
        self.record.write_text("'Yaru-dark'\n")
        self.install_record.write_text("/home/someone/checkout-b\n")
        self.assertEqual(self.ours("/home/someone/checkout-b"), 0)

    def test_untagged_legacy_record_is_ours(self):
        self.record.write_text("'Yaru-dark'\n")
        self.assertEqual(self.ours("/home/someone/checkout-b"), 0)

    def test_empty_tagged_record_is_ours_again(self):
        # An empty record holds no preference, so it must stay reclaimable.
        self.record.write_text("")
        self.install_record.write_text("/home/someone/checkout-a\n")
        self.assertEqual(self.ours("/home/someone/checkout-b"), 0)


class MarkerOwnershipTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = pathlib.Path(self.tmp.name)
        self.marker = self.root / "gtk-theme.pending"

    def ours(self, install_dir, content=None):
        if content is not None:
            self.marker.write_text(content)
        return subprocess.run(
            ["bash", "-eu", "-c", HELPERS + '\nmarker_is_ours "$@"', "test",
             str(self.marker), install_dir],
            check=False, capture_output=True, text=True).returncode

    def test_missing_marker_is_not_ours(self):
        self.assertNotEqual(self.ours("/home/someone/checkout-b"), 0)

    def test_marker_from_this_checkout_is_ours(self):
        self.assertEqual(
            self.ours("/home/someone/checkout-b", "/home/someone/checkout-b\n"), 0)

    def test_marker_from_another_checkout_is_not_ours(self):
        self.assertNotEqual(
            self.ours("/home/someone/checkout-b", "/home/someone/checkout-a\n"), 0)

    def test_empty_marker_from_an_earlier_version_is_ours(self):
        self.assertEqual(self.ours("/home/someone/checkout-b", ""), 0)


class StatePublishTests(unittest.TestCase):
    def publish(self, path, value):
        return subprocess.run(
            ["bash", "-eu", "-c", HELPERS + '\nwrite_state_file "$@"', "test",
             str(path), value], check=False, capture_output=True, text=True)

    def test_writes_value_atomically(self):
        with tempfile.TemporaryDirectory() as tmp:
            record = pathlib.Path(tmp) / "gtk-theme"
            result = self.publish(record, "'Yaru-dark'")
            self.assertEqual(result.returncode, 0)
            self.assertEqual(record.read_text(), "'Yaru-dark'\n")
            self.assertFalse(record.with_suffix(".tmp").exists())

    def test_failed_write_is_reported(self):
        with tempfile.TemporaryDirectory() as tmp:
            record = pathlib.Path(tmp) / "missing-dir" / "gtk-theme"
            result = self.publish(record, "'Yaru-dark'")
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("Could not write", result.stderr)

    def test_failed_publish_is_reported(self):
        with tempfile.TemporaryDirectory() as tmp:
            # A directory at the target path makes the rename fail after the
            # write succeeded, so the caller still learns about it.
            record = pathlib.Path(tmp) / "gtk-theme"
            record.mkdir()
            result = self.publish(record, "'Yaru-dark'")
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("Could not publish", result.stderr)



if __name__ == "__main__":
    unittest.main()
