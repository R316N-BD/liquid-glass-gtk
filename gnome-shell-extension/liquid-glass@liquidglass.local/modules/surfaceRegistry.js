import {
    SurfaceProfile,
    applySettingsToEffect,
    createEffect,
    resolveThemeCornerRadius,
} from './effectFactory.js';

export class SurfaceRegistry {
    constructor({nativeMod, settings, onActorRemoved = null}) {
        this._nativeMod = nativeMod;
        this._settings = settings;
        this._onActorRemoved = onActorRemoved;
        this._entries = new Map();
    }

    setSettings(settings) {
        this._settings = settings;
    }

    setNativeModule(nativeMod) {
        this._nativeMod = nativeMod;
    }

    register(actor, {
        profile = SurfaceProfile.WINDOW,
        fallbackRadius = 15.0,
        autoThemeRadius = false,
        flatGlass = false,
        effectName = 'liquid-glass-refraction',
    } = {}) {
        if (!actor || this._entries.has(actor))
            return null;

        try {
            if (actor.get_effect(effectName))
                actor.remove_effect_by_name(effectName);

            const cornerRadius = autoThemeRadius
                ? resolveThemeCornerRadius(actor, fallbackRadius)
                : fallbackRadius;

            const {effect, isNative} = createEffect(
                this._nativeMod,
                this._settings,
                profile,
                cornerRadius,
                flatGlass
            );

            const entry = {
                effect,
                effectName,
                isNative,
                profile,
                fallbackRadius,
                autoThemeRadius,
                flatGlass,
                hasPointer: false,
                signalIds: [],
            };

            const destroyId = actor.connect('destroy', () => {
                this._entries.delete(actor);
                if (this._onActorRemoved)
                    this._onActorRemoved(actor);
            });
            entry.signalIds.push(destroyId);

            const syncVisibility = () => {
                if (!actor.visible || !actor.mapped) {
                    if (entry.isNative && entry.hasPointer) {
                        entry.hasPointer = false;
                        entry.effect.set_pointer(0.0, 0.0, 0.0);
                    }
                    if (entry.isNative && typeof entry.effect.release_resources === 'function')
                        entry.effect.release_resources();
                    if (this._onActorRemoved)
                        this._onActorRemoved(actor);
                } else {
                    if (entry.isNative && entry.autoThemeRadius &&
                        typeof entry.effect.set_corner_radius === 'function') {
                        entry.effect.set_corner_radius(
                            resolveThemeCornerRadius(actor, entry.fallbackRadius)
                        );
                    }
                    if (entry.isNative && typeof entry.effect.invalidate === 'function')
                        entry.effect.invalidate();
                    actor.queue_redraw();
                }
            };

            entry.signalIds.push(actor.connect('notify::visible', syncVisibility));
            entry.signalIds.push(actor.connect('notify::mapped', syncVisibility));

            if (profile !== SurfaceProfile.WINDOW && autoThemeRadius) {
                const styleId = actor.connect('style-changed', () => {
                    if (entry.isNative && typeof entry.effect.set_corner_radius === 'function') {
                        entry.effect.set_corner_radius(
                            resolveThemeCornerRadius(actor, entry.fallbackRadius)
                        );
                    }
                });
                entry.signalIds.push(styleId);
            }

            actor.add_effect_with_name(effectName, effect);
            this._entries.set(actor, entry);
            actor.queue_redraw();
            return entry;
        } catch (e) {
            console.warn(`[LiquidGlass] Failed to register surface: ${e.message}`);
            return null;
        }
    }

    unregister(actor) {
        const entry = this._entries.get(actor);
        if (!entry)
            return;
        this._entries.delete(actor);
        this._teardownEntry(actor, entry);
    }

    clear() {
        for (const [actor, entry] of this._entries.entries())
            this._teardownEntry(actor, entry);
        this._entries.clear();
    }

    applySettingsToAll(settings) {
        this._settings = settings;
        for (const entry of this._entries.values()) {
            if (entry.effect)
                applySettingsToEffect(entry.effect, entry.isNative, settings, entry);
        }
    }

    get(actor) {
        return this._entries.get(actor) ?? null;
    }

    has(actor) {
        return this._entries.has(actor);
    }

    entries() {
        return this._entries.entries();
    }

    _teardownEntry(actor, entry) {
        if (this._onActorRemoved)
            this._onActorRemoved(actor);

        for (const id of entry.signalIds) {
            try {
                if (id && actor)
                    actor.disconnect(id);
            } catch (_e) {
                // actor may already be destroyed
            }
        }
        entry.signalIds = [];

        try {
            if (entry.isNative && entry.effect && entry.hasPointer) {
                entry.hasPointer = false;
                entry.effect.set_pointer(0.0, 0.0, 0.0);
            }
            if (entry.isNative && entry.effect &&
                typeof entry.effect.release_resources === 'function') {
                entry.effect.release_resources();
            }
            if (actor && actor.get_effect(entry.effectName)) {
                actor.remove_effect_by_name(entry.effectName);
                actor.queue_redraw();
            }
        } catch (_e) {
            // actor may already be disposed
        }
    }
}
