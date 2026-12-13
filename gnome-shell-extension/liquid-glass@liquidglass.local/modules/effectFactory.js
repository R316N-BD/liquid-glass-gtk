import Shell from 'gi://Shell';
import St from 'gi://St';

export const SurfaceProfile = Object.freeze({
    WINDOW: 'WINDOW',
    POPOVER: 'POPOVER',
    PANEL: 'PANEL',
    MODAL: 'MODAL',
    OSD: 'OSD',
});

/**
 * Resolve the actor corner radius in logical pixels from its StThemeNode.
 * Falls back to `fallbackRadius` if the actor has no theme node or 0 radius.
 */
export function resolveThemeCornerRadius(actor, fallbackRadius = 0.0) {
    if (!actor || typeof actor.get_theme_node !== 'function')
        return fallbackRadius;

    try {
        const themeNode = actor.get_theme_node();
        if (!themeNode)
            return fallbackRadius;

        const rTL = themeNode.get_border_radius(St.Corner.TOPLEFT);
        const rTR = themeNode.get_border_radius(St.Corner.TOPRIGHT);
        const rBL = themeNode.get_border_radius(St.Corner.BOTTOMLEFT);
        const rBR = themeNode.get_border_radius(St.Corner.BOTTOMRIGHT);
        const rawRadius = Math.max(rTL, rTR, rBL, rBR);
        if (!(rawRadius > 0))
            return fallbackRadius;

        const themeCtx = St.ThemeContext.get_for_stage(global.stage);
        const scale = themeCtx?.scale_factor || 1.0;
        const logicalRadius = rawRadius / scale;
        return logicalRadius > 0 ? logicalRadius : fallbackRadius;
    } catch (_e) {
        return fallbackRadius;
    }
}

export function getShellBlurRadius(settings) {
    if (!settings)
        return 28;
    return Math.max(4, Math.round(settings.get_double('blur-radius') * 3.5));
}

export function applySettingsToEffect(effect, isNative, settings, entry = null) {
    if (!effect || !settings)
        return;

    if (isNative) {
        const experimental = Boolean(settings.get_boolean('use-experimental-refraction'));
        const reducedTransparency = Boolean(settings.get_boolean('reduced-transparency'));
        const flatGlass = Boolean(entry?.flatGlass);
        const allowOptics = experimental && !reducedTransparency;
        const touchGlow = allowOptics ? settings.get_double('touch-glow') : 0.0;
        effect.set_refraction(allowOptics ? settings.get_double('refraction') * (flatGlass ? 0.45 : 1.0) : 0.0);
        effect.set_blur_radius(settings.get_double('blur-radius'));
        effect.set_chromatic_aberration(allowOptics ? settings.get_double('chromatic-aberration') * (flatGlass ? 0.55 : 1.0) : 0.0);
        effect.set_specular_intensity(allowOptics ? settings.get_double('specular-intensity') * (flatGlass ? 0.22 : 1.0) : 0.0);
        effect.set_saturation(settings.get_double('saturation'));
        effect.set_touch_glow(touchGlow);
        if (typeof effect.set_adaptive_contrast === 'function') {
            const adaptive = reducedTransparency ? 1.0 : settings.get_double('adaptive-contrast');
            effect.set_adaptive_contrast(adaptive);
            effect.set_fg_luminance(1.0);
            effect.set_min_contrast(4.5);
        }
        if (touchGlow <= 0.001 && entry?.hasPointer) {
            effect.set_pointer(0.0, 0.0, 0.0);
            entry.hasPointer = false;
        }
    } else {
        effect.radius = Math.max(0, Math.round(settings.get_double('blur-radius') * 3.5));
    }
}

export function createEffect(nativeMod, settings, profile, cornerRadius, flatGlass = false) {
    if (nativeMod) {
        const effect = new nativeMod.Effect();
        if (typeof effect.set_profile === 'function' && nativeMod.Profile?.[profile] !== undefined)
            effect.set_profile(nativeMod.Profile[profile]);
        if (typeof effect.set_corner_radius === 'function')
            effect.set_corner_radius(cornerRadius);
        applySettingsToEffect(effect, true, settings, {flatGlass});
        return {effect, isNative: true};
    }

    const brightness = profile === SurfaceProfile.WINDOW ? 0.78 : 0.85;
    const effect = new Shell.BlurEffect({
        radius: getShellBlurRadius(settings),
        brightness,
        mode: Shell.BlurMode.BACKGROUND,
    });
    return {effect, isNative: false};
}
