import GLib from 'gi://GLib';
import Gio from 'gi://Gio';

import {ensureDirAsync, isUnlockDialogMode} from './gtkThemeSync.js';

Gio._promisify(Gio.File.prototype, 'replace_contents_async', 'replace_contents_finish');

/**
 * Watches wallpaper & Liquid Glass settings and writes debounced state to
 * ~/.cache/liquid-glass/gdm-sync.json for the independent GDM systemd sync unit.
 */
export class GdmSync {
    constructor(settings) {
        this._settings = settings;
        this._bgSettings = null;
        this._bgChangedIds = [];
        this._timeoutId = 0;
        this._cancellable = null;
        this._enabled = false;
    }

    enable() {
        this._enabled = true;

        try {
            this._bgSettings = new Gio.Settings({schema_id: 'org.gnome.desktop.background'});
            for (const bgKey of ['picture-uri-dark', 'picture-uri']) {
                this._bgChangedIds.push(this._bgSettings.connect(`changed::${bgKey}`, () => {
                    if (this._enabled)
                        this.schedule();
                }));
            }
        } catch (e) {
            console.warn(`[LiquidGlass] Background schema unavailable: ${e.message}`);
            this._bgSettings = null;
            this._bgChangedIds = [];
        }

        this.schedule();
    }

    schedule() {
        if (!this._enabled || isUnlockDialogMode())
            return;
        if (this._timeoutId) {
            GLib.source_remove(this._timeoutId);
            this._timeoutId = 0;
        }
        this._timeoutId = GLib.timeout_add_seconds(GLib.PRIORITY_DEFAULT_IDLE, 3, () => {
            this._timeoutId = 0;
            this._writeState();
            return GLib.SOURCE_REMOVE;
        });
    }

    async _writeState() {
        if (!this._enabled || !this._settings || isUnlockDialogMode())
            return;

        if (this._cancellable)
            this._cancellable.cancel();
        const cancellable = new Gio.Cancellable();
        this._cancellable = cancellable;

        try {
            let rawUri = this._bgSettings?.get_string('picture-uri-dark') ||
                this._bgSettings?.get_string('picture-uri') || '';
            if (rawUri.startsWith('file://'))
                rawUri = GLib.filename_from_uri(rawUri)[0] || '';

            const payload = JSON.stringify({
                blur_radius: Number(this._settings.get_double('blur-radius').toFixed(2)),
                saturation: Number(this._settings.get_double('saturation').toFixed(2)),
                reduced_transparency: Boolean(this._settings.get_boolean('reduced-transparency')),
                wallpaper: rawUri || '',
            });

            const dir = GLib.build_filenamev([GLib.get_user_cache_dir(), 'liquid-glass']);
            const dirFile = Gio.File.new_for_path(dir);
            await ensureDirAsync(dirFile, cancellable);
            if (!this._enabled || cancellable.is_cancelled())
                return;

            const file = dirFile.get_child('gdm-sync.json');
            const bytes = new TextEncoder().encode(`${payload}\n`);
            await file.replace_contents_async(
                bytes,
                null,
                false,
                Gio.FileCreateFlags.REPLACE_DESTINATION,
                cancellable
            );
        } catch (e) {
            if (!e.matches?.(Gio.IOErrorEnum, Gio.IOErrorEnum.CANCELLED))
                console.warn(`[LiquidGlass] Failed to write GDM sync state: ${e.message}`);
        } finally {
            if (this._cancellable === cancellable)
                this._cancellable = null;
        }
    }

    disable() {
        this._enabled = false;
        if (this._cancellable) {
            this._cancellable.cancel();
            this._cancellable = null;
        }
        for (const id of this._bgChangedIds) {
            try {
                if (id && this._bgSettings)
                    this._bgSettings.disconnect(id);
            } catch (_e) {
                // ignore
            }
        }
        this._bgChangedIds = [];
        this._bgSettings = null;

        if (this._timeoutId) {
            GLib.source_remove(this._timeoutId);
            this._timeoutId = 0;
        }
        this._settings = null;
    }
}
