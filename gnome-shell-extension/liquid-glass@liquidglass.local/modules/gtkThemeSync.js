import Gio from 'gi://Gio';
import GLib from 'gi://GLib';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';

Gio._promisify(Gio.File.prototype, 'query_info_async', 'query_info_finish');
Gio._promisify(Gio.File.prototype, 'make_directory_async', 'make_directory_finish');
Gio._promisify(Gio.File.prototype, 'load_contents_async', 'load_contents_finish');
Gio._promisify(Gio.File.prototype, 'copy_async', 'copy_finish');
Gio._promisify(Gio.File.prototype, 'move_async', 'move_finish');
Gio._promisify(Gio.File.prototype, 'delete_async', 'delete_finish');

let _generation = 0;
let _activeCancellable = null;
let _activePromise = Promise.resolve();

export function isUnlockDialogMode() {
    return Boolean(
        Main.sessionMode?.currentMode === 'unlock-dialog' ||
        Main.sessionMode?.isLocked
    );
}

/**
 * Cancels any in-flight asynchronous GTK theme synchronization so a pending
 * operation cannot complete or overwrite state after extension disable.
 */
export function cancelPendingGtkThemeSync() {
    _generation += 1;
    if (_activeCancellable) {
        _activeCancellable.cancel();
        _activeCancellable = null;
    }
}

async function _queryInfoOrNull(file, attributes, cancellable) {
    try {
        return await file.query_info_async(
            attributes,
            Gio.FileQueryInfoFlags.NOFOLLOW_SYMLINKS,
            GLib.PRIORITY_DEFAULT,
            cancellable
        );
    } catch (e) {
        if (e.matches(Gio.IOErrorEnum, Gio.IOErrorEnum.NOT_FOUND))
            return null;
        throw e;
    }
}

export async function ensureDirAsync(dirFile, cancellable) {
    if (!dirFile)
        return;
    try {
        await dirFile.make_directory_async(GLib.PRIORITY_DEFAULT, cancellable);
    } catch (e) {
        if (e.matches(Gio.IOErrorEnum, Gio.IOErrorEnum.EXISTS))
            return;
        if (e.matches(Gio.IOErrorEnum, Gio.IOErrorEnum.NOT_FOUND)) {
            await ensureDirAsync(dirFile.get_parent(), cancellable);
            try {
                await dirFile.make_directory_async(GLib.PRIORITY_DEFAULT, cancellable);
            } catch (err) {
                if (!err.matches(Gio.IOErrorEnum, Gio.IOErrorEnum.EXISTS))
                    throw err;
            }
            return;
        }
        throw e;
    }
}

async function _isManagedCss(file, info, cancellable) {
    if (!info)
        return false;
    if (info.get_is_symlink())
        return true;
    const [ok, bytes] = await file.load_contents_async(cancellable);
    const txt = ok ? new TextDecoder().decode(bytes) : '';
    return txt.includes('Liquid Glass GTK');
}

async function _runSync(extensionPath, enabled, myGen, cancellable) {
    const themeRoot = GLib.build_filenamev([extensionPath, 'gtk-theme']);
    const rootInfo = await _queryInfoOrNull(
        Gio.File.new_for_path(themeRoot),
        'standard::type',
        cancellable
    );
    if (!rootInfo || cancellable.is_cancelled() || myGen !== _generation)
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
        if (cancellable.is_cancelled() || myGen !== _generation)
            return;

        const srcFile = Gio.File.new_for_path(srcPath);
        const dstFile = Gio.File.new_for_path(dstPath);
        const bakFile = Gio.File.new_for_path(`${dstPath}.bak`);

        if (enabled) {
            const srcInfo = await _queryInfoOrNull(srcFile, 'standard::type', cancellable);
            if (!srcInfo)
                continue;

            await ensureDirAsync(dstFile.get_parent(), cancellable);

            const dstInfo = await _queryInfoOrNull(dstFile, 'standard::is-symlink', cancellable);
            const bakInfo = await _queryInfoOrNull(bakFile, 'standard::type', cancellable);

            if (dstInfo && !bakInfo && !(await _isManagedCss(dstFile, dstInfo, cancellable)))
                await dstFile.move_async(bakFile, Gio.FileCopyFlags.NONE, GLib.PRIORITY_DEFAULT, cancellable, null);

            await srcFile.copy_async(dstFile, Gio.FileCopyFlags.OVERWRITE, GLib.PRIORITY_DEFAULT, cancellable, null);
        } else {
            let dstInfo = await _queryInfoOrNull(dstFile, 'standard::is-symlink', cancellable);
            if (dstInfo && await _isManagedCss(dstFile, dstInfo, cancellable)) {
                await dstFile.delete_async(GLib.PRIORITY_DEFAULT, cancellable);
                dstInfo = null;
            }

            const bakInfo = await _queryInfoOrNull(bakFile, 'standard::type', cancellable);
            if (bakInfo && !dstInfo)
                await bakFile.move_async(dstFile, Gio.FileCopyFlags.NONE, GLib.PRIORITY_DEFAULT, cancellable, null);
        }
    }

    if (cancellable.is_cancelled() || myGen !== _generation || isUnlockDialogMode())
        return;

    const iface = new Gio.Settings({schema_id: 'org.gnome.desktop.interface'});
    iface.set_string('gtk-theme', enabled ? 'LiquidGlass' : 'Adwaita');
}

/**
 * Asynchronously applies or restores Liquid Glass GTK CSS overrides and the
 * `gtk-theme` interface setting. Supersedes and cancels any in-flight sync.
 */
export async function syncGtkTheme(extensionPath, enabled) {
    _generation += 1;
    const myGen = _generation;

    if (_activeCancellable)
        _activeCancellable.cancel();

    const prevPromise = _activePromise;
    const cancellable = new Gio.Cancellable();
    _activeCancellable = cancellable;

    const currentPromise = (async () => {
        await prevPromise.catch(() => {});
        if (cancellable.is_cancelled() || myGen !== _generation)
            return;

        try {
            await _runSync(extensionPath, enabled, myGen, cancellable);
        } catch (e) {
            if (!e.matches?.(Gio.IOErrorEnum, Gio.IOErrorEnum.CANCELLED))
                console.warn(`[LiquidGlass] Failed to sync GTK theme: ${e.message}`);
        } finally {
            if (_activeCancellable === cancellable)
                _activeCancellable = null;
        }
    })();

    _activePromise = currentPromise;
    return currentPromise;
}
