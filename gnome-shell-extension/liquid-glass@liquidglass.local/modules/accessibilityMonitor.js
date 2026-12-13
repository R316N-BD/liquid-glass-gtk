import Gio from 'gi://Gio';

/**
 * Monitors GNOME accessibility settings (high-contrast and reduced motion / enable-animations).
 */
export class AccessibilityMonitor {
    constructor({onHighContrastChanged, onAnimationsChanged} = {}) {
        this._onHighContrastChanged = onHighContrastChanged;
        this._onAnimationsChanged = onAnimationsChanged;
        this._a11ySettings = null;
        this._a11yChangedId = null;
        this._highContrastActive = false;
        this._interfaceSettings = null;
        this._animationsChangedId = null;
        this._animationsEnabled = true;
        this._enabled = false;
    }

    get highContrastActive() {
        return this._highContrastActive;
    }

    get animationsEnabled() {
        return this._animationsEnabled;
    }

    enable() {
        this._enabled = true;

        try {
            this._a11ySettings = new Gio.Settings({schema_id: 'org.gnome.desktop.a11y.interface'});
            this._highContrastActive = this._a11ySettings.get_boolean('high-contrast');
            this._a11yChangedId = this._a11ySettings.connect('changed::high-contrast', () => {
                if (!this._enabled || !this._a11ySettings)
                    return;
                this._highContrastActive = this._a11ySettings.get_boolean('high-contrast');
                this._onHighContrastChanged?.(this._highContrastActive);
            });
        } catch (e) {
            console.warn(`[LiquidGlass] Accessibility schema unavailable: ${e.message}`);
            this._a11ySettings = null;
            this._a11yChangedId = null;
            this._highContrastActive = false;
        }

        try {
            this._interfaceSettings = new Gio.Settings({schema_id: 'org.gnome.desktop.interface'});
            this._animationsEnabled = this._interfaceSettings.get_boolean('enable-animations');
            this._animationsChangedId = this._interfaceSettings.connect('changed::enable-animations', () => {
                if (!this._enabled || !this._interfaceSettings)
                    return;
                this._animationsEnabled = this._interfaceSettings.get_boolean('enable-animations');
                this._onAnimationsChanged?.(this._animationsEnabled);
            });
        } catch (e) {
            console.warn(`[LiquidGlass] Interface animations schema unavailable: ${e.message}`);
            this._interfaceSettings = null;
            this._animationsChangedId = null;
            this._animationsEnabled = true;
        }
    }

    disable() {
        this._enabled = false;
        const wasHighContrast = this._highContrastActive;

        if (this._a11yChangedId && this._a11ySettings) {
            this._a11ySettings.disconnect(this._a11yChangedId);
            this._a11yChangedId = null;
        }
        this._a11ySettings = null;
        this._highContrastActive = false;

        if (this._animationsChangedId && this._interfaceSettings) {
            this._interfaceSettings.disconnect(this._animationsChangedId);
            this._animationsChangedId = null;
        }
        this._interfaceSettings = null;
        this._animationsEnabled = true;

        return {wasHighContrast};
    }
}
