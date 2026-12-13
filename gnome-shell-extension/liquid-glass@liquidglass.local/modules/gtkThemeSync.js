import Gio from 'gi://Gio';
import GLib from 'gi://GLib';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';

export function isUnlockDialogMode() {
    return Boolean(
        Main.sessionMode?.currentMode === 'unlock-dialog' ||
        Main.sessionMode?.isLocked
    );
}

export function syncGtkTheme(extensionPath, enabled) {
    try {
        const themeRoot = GLib.build_filenamev([extensionPath, 'gtk-theme']);
        if (!GLib.file_test(themeRoot, GLib.FileTest.EXISTS))
            return;

        const home = GLib.get_home_dir();
        const pairs = [
            [
                GLib.build_filenamev([themeRoot, 'gtk-3.0', 'gtk.css']),
                GLib.build_filenamev([home, '.config', 'gtk-3.0', 'gtk.css']),
            ],
            [
                GLib.build_filenamev([themeRoot, 'gtk-4.0', 'gtk.css']),
                GLib.build_filenamev([home, '.config', 'gtk-4.0', 'gtk.css']),
            ],
        ];

        for (const [srcPath, dstPath] of pairs) {
            const srcFile = Gio.File.new_for_path(srcPath);
            const dstFile = Gio.File.new_for_path(dstPath);
            const bakFile = Gio.File.new_for_path(`${dstPath}.bak`);

            if (enabled) {
                const parent = dstFile.get_parent();
                if (parent && !parent.query_exists(null))
                    parent.make_directory_with_parents(null);

                const info = dstFile.query_exists(null)
                    ? dstFile.query_info('standard::is-symlink', Gio.FileQueryInfoFlags.NOFOLLOW_SYMLINKS, null)
                    : null;

                if (info && !info.get_is_symlink() && !bakFile.query_exists(null)) {
                    const [ok, bytes] = dstFile.load_contents(null);
                    const txt = ok ? new TextDecoder().decode(bytes) : '';
                    if (!txt.includes('Liquid Glass GTK'))
                        dstFile.move(bakFile, Gio.FileCopyFlags.NONE, null, null);
                }
                srcFile.copy(dstFile, Gio.FileCopyFlags.OVERWRITE, null, null);
            } else if (dstFile.query_exists(null)) {
                dstFile.delete(null);
                if (bakFile.query_exists(null))
                    bakFile.move(dstFile, Gio.FileCopyFlags.NONE, null, null);
            }
        }

        const iface = new Gio.Settings({schema_id: 'org.gnome.desktop.interface'});
        iface.set_string('gtk-theme', enabled ? 'LiquidGlass' : 'Adwaita');
    } catch (e) {
        console.warn(`[LiquidGlass] Failed to sync GTK theme: ${e.message}`);
    }
}
