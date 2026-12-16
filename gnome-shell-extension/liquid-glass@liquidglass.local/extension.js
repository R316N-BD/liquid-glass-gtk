import GIRepository from 'gi://GIRepository';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';

import {AccessibilityMonitor} from './modules/accessibilityMonitor.js';
import {CompositorBlurSync} from './modules/compositorBlurSync.js';
import {GdmSync} from './modules/gdmSync.js';
import {cancelPendingGtkThemeSync, isUnlockDialogMode, syncGtkTheme} from './modules/gtkThemeSync.js';
import {PointerTracker} from './modules/pointerTracker.js';
import {ShellSurfaces} from './modules/shellSurfaces.js';
import {SurfaceRegistry} from './modules/surfaceRegistry.js';
import {WindowTracker} from './modules/windowTracker.js';

export default class LiquidGlassExtension extends Extension {
    async enable() {
        this._isEnabled = true;
        this._enableGeneration = (this._enableGeneration ?? 0) + 1;
        const enableGen = this._enableGeneration;
        this._settings = this.getSettings();
        this._a11yMonitor = new AccessibilityMonitor({
            onHighContrastChanged: () => {
                if (!isUnlockDialogMode())
                    syncGtkTheme(this.path, this._shouldManageGtkTheme());
                this._registry?.applySettingsToAll(this._settings);
                this._syncPointerTracking();
            },
            onAnimationsChanged: () => this._syncPointerTracking(),
        });
        this._a11yMonitor.enable();

        this._LiquidGlass = await this._loadNativeEffect();
        if (!this._isEnabled || enableGen !== this._enableGeneration)
            return;

        this._pointerTracker = null;
        this._registry = new SurfaceRegistry({
            nativeMod: this._LiquidGlass,
            settings: this._settings,
            onActorRemoved: actor => this._pointerTracker?.clearActor(actor),
        });
        this._pointerTracker = new PointerTracker(this._registry);
        this._shellSurfaces = new ShellSurfaces(this._registry);
        this._windowTracker = new WindowTracker(this._registry);
        this._compositorBlurSync = new CompositorBlurSync();
        this._gdmSync = new GdmSync(this._settings);

        if (!isUnlockDialogMode())
            syncGtkTheme(this.path, this._shouldManageGtkTheme());

        this._shellSurfaces.enable();
        this._windowTracker.enable();
        this._gdmSync.enable();
        this._syncPointerTracking();
        this._compositorBlurSync.sync(this._settings);

        this._settingsChangedId = this._settings.connect('changed', (_s, key) => {
            if (key === 'manage-gtk-theme') {
                if (!isUnlockDialogMode())
                    syncGtkTheme(this.path, this._shouldManageGtkTheme());
                return;
            }
            this._registry.applySettingsToAll(this._settings);
            this._syncPointerTracking();
            if (key === 'blur-radius' || key === 'saturation')
                this._compositorBlurSync?.sync(this._settings);
            if (key === 'blur-radius' || key === 'saturation' || key === 'reduced-transparency')
                this._gdmSync?.schedule();
        });
    }

    /**
     * This extension uses the `unlock-dialog` session mode solely to keep shell
     * surface glass styling active on the lock screen; user session GTK theme
     * settings are never modified or restored while in unlock-dialog mode.
     */
    disable() {
        this._isEnabled = false;
        this._enableGeneration = (this._enableGeneration ?? 0) + 1;

        if (this._settingsChangedId && this._settings) {
            this._settings.disconnect(this._settingsChangedId);
            this._settingsChangedId = null;
        }

        const {wasHighContrast} = this._a11yMonitor?.disable() ?? {wasHighContrast: false};
        this._gdmSync?.disable();
        this._windowTracker?.disable();
        this._shellSurfaces?.disable();
        this._pointerTracker?.destroy();
        this._registry?.clear();
        this._compositorBlurSync?.restore();

        // Do not modify or restore user GTK theme settings while in unlock-dialog
        // mode: the extension only styles lock-screen shell surfaces here and must
        // leave the user's session GTK configuration untouched.
        if (!wasHighContrast && !isUnlockDialogMode())
            syncGtkTheme(this.path, false);
        else
            cancelPendingGtkThemeSync();

        this._a11yMonitor = null;
        this._gdmSync = null;
        this._compositorBlurSync = null;
        this._windowTracker = null;
        this._shellSurfaces = null;
        this._pointerTracker = null;
        this._registry = null;
        this._LiquidGlass = null;
        this._settings = null;
    }

    _shouldManageGtkTheme() {
        return Boolean(
            this._settings?.get_boolean('manage-gtk-theme') &&
            !this._a11yMonitor?.highContrastActive
        );
    }

    async _loadNativeEffect() {
        try {
            const libDir = `${this.path}/lib`;
            const repo = GIRepository.Repository.dup_default();
            repo.prepend_search_path(libDir);
            repo.prepend_library_path(libDir);
            const mod = await import('gi://LiquidGlass?version=1.0');
            return mod.default;
        } catch (e) {
            console.warn(`[LiquidGlass] Native module unavailable, using Shell.BlurEffect fallback: ${e.message}`);
            return null;
        }
    }

    _syncPointerTracking() {
        const touchGlowEnabled = Boolean(
            this._settings && this._settings.get_double('touch-glow') > 0.001
        );
        const want = Boolean(
            this._isEnabled &&
            this._LiquidGlass &&
            touchGlowEnabled &&
            (this._a11yMonitor?.animationsEnabled ?? true) &&
            !this._settings?.get_boolean('reduced-transparency') &&
            this._settings?.get_boolean('use-experimental-refraction')
        );
        this._pointerTracker?.sync(want);
    }
}
