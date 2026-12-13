/**
 * Synchronizes and restores Mutter's native background blur parameters when supported.
 */
export class CompositorBlurSync {
    constructor() {
        this._savedParams = null;
    }

    sync(settings) {
        try {
            const compositor = global.compositor;
            if (!compositor ||
                typeof compositor.get_background_blur_params !== 'function' ||
                typeof compositor.set_background_blur_params !== 'function')
                return;

            if (!this._savedParams) {
                const orig = compositor.get_background_blur_params();
                if (Array.isArray(orig) && orig.length >= 3) {
                    this._savedParams = [
                        Number(orig[0]) || 24.0,
                        Number(orig[1]) || 1.25,
                        Number(orig[2]) || 0.015,
                    ];
                } else {
                    this._savedParams = [24.0, 1.25, 0.015];
                }
            }

            const radius = Math.max(0.0, settings?.get_double('blur-radius') ?? 24.0);
            const saturation = Math.max(0.0, settings?.get_double('saturation') ?? 1.25);
            const noise = this._savedParams[2] ?? 0.015;
            compositor.set_background_blur_params(radius, saturation, noise);
        } catch (e) {
            console.warn(`[LiquidGlass] Failed to sync compositor blur params: ${e.message}`);
        }
    }

    restore() {
        try {
            const saved = this._savedParams;
            this._savedParams = null;
            if (!saved)
                return;
            const compositor = global.compositor;
            if (compositor && typeof compositor.set_background_blur_params === 'function')
                compositor.set_background_blur_params(saved[0], saved[1], saved[2]);
        } catch (e) {
            console.warn(`[LiquidGlass] Failed to restore compositor blur params: ${e.message}`);
        }
    }
}
