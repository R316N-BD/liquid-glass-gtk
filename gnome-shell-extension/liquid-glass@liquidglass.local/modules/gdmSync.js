import GLib from 'gi://GLib';
import Gio from 'gi://Gio';

import {isUnlockDialogMode} from './gtkThemeSync.js';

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

    _writeState() {
        try {
            if (!this._settings)
                return;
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
            GLib.mkdir_with_parents(dir, 0o755);
            const filePath = GLib.build_filenamev([dir, 'gdm-sync.json']);
            GLib.file_set_contents(filePath, `${payload}\n`);
        } catch (e) {
            console.warn(`[LiquidGlass] Failed to write GDM sync state: ${e.message}`);
        }
    }

    disable() {
        this._enabled = false;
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
