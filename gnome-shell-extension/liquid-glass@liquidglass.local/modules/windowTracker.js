import Meta from 'gi://Meta';
import {SurfaceProfile} from './effectFactory.js';

const WINDOW_EFFECT_NAME = 'liquid-glass-refraction';

export class WindowTracker {
    constructor(registry) {
        this._registry = registry;
        this._windowCreatedId = 0;
        this._windowMappedId = 0;
        this._windowGroupAddedId = 0;
        this._topGroupAddedId = 0;
        this._actorChildWatches = new Map();
    }

    enable() {
        for (const actor of global.get_window_actors())
            this._attach(actor);

        this._windowCreatedId = global.display.connect(
            'window-created',
            (_display, metaWindow) => {
                const actor = metaWindow?.get_compositor_private();
                if (actor)
                    this._attach(actor);
            }
        );

        this._windowMappedId = global.window_manager.connect(
            'map',
            (_wm, actor) => {
                if (actor)
                    this._attach(actor);
            }
        );

        if (global.window_group) {
            this._windowGroupAddedId = global.window_group.connect(
                'child-added',
                (_group, child) => {
                    if (child instanceof Meta.WindowActor)
                        this._attach(child);
                }
            );
        }

        if (global.top_window_group) {
            this._topGroupAddedId = global.top_window_group.connect(
                'child-added',
                (_group, child) => {
                    if (child instanceof Meta.WindowActor)
                        this._attach(child);
                }
            );
        }
    }

    disable() {
        if (this._windowCreatedId) {
            global.display.disconnect(this._windowCreatedId);
            this._windowCreatedId = 0;
        }
        if (this._windowMappedId) {
            global.window_manager.disconnect(this._windowMappedId);
            this._windowMappedId = 0;
        }
        if (this._windowGroupAddedId && global.window_group) {
            global.window_group.disconnect(this._windowGroupAddedId);
            this._windowGroupAddedId = 0;
        }
        if (this._topGroupAddedId && global.top_window_group) {
            global.top_window_group.disconnect(this._topGroupAddedId);
            this._topGroupAddedId = 0;
        }
        for (const [actor, ids] of this._actorChildWatches.entries()) {
            try {
                if (ids.childId)
                    actor.disconnect(ids.childId);
                if (ids.destroyId)
                    actor.disconnect(ids.destroyId);
            } catch (_e) {
                // actor already destroyed
            }
        }
        this._actorChildWatches.clear();
    }

    _isEligibleWindow(metaWindow) {
        if (!metaWindow)
            return false;
        const type = metaWindow.get_window_type();
        return (
            type === Meta.WindowType.NORMAL ||
            type === Meta.WindowType.DIALOG ||
            type === Meta.WindowType.MODAL_DIALOG ||
            type === Meta.WindowType.UTILITY ||
            type === Meta.WindowType.SPLASHSCREEN ||
            type === Meta.WindowType.MENU ||
            type === Meta.WindowType.POPUP_MENU ||
            type === Meta.WindowType.DROPDOWN_MENU ||
            type === Meta.WindowType.COMBO ||
            type === Meta.WindowType.TOOLTIP ||
            type === Meta.WindowType.NOTIFICATION
        );
    }

    _attach(actor) {
        if (!actor || this._registry.has(actor))
            return;

        const metaWindow = actor.get_meta_window?.();
        if (!this._isEligibleWindow(metaWindow))
            return;

        const type = metaWindow.get_window_type();
        const isPopup = (
            type === Meta.WindowType.MENU ||
            type === Meta.WindowType.POPUP_MENU ||
            type === Meta.WindowType.DROPDOWN_MENU ||
            type === Meta.WindowType.COMBO ||
            type === Meta.WindowType.TOOLTIP ||
            type === Meta.WindowType.NOTIFICATION
        );
        const fallbackRadius = isPopup ? 12.0 :
            (type === Meta.WindowType.UTILITY || type === Meta.WindowType.SPLASHSCREEN) ? 14.0 : 15.0;

        this._registry.register(actor, {
            profile: isPopup ? SurfaceProfile.POPOVER : SurfaceProfile.WINDOW,
            fallbackRadius,
            autoThemeRadius: false,
            effectName: WINDOW_EFFECT_NAME,
        });

        if (!isPopup)
            this._watchWindowCloseDialog(actor);
    }

    _watchWindowCloseDialog(actor) {
        if (!actor || this._actorChildWatches.has(actor))
            return;

        const inspectChild = child => {
            if (!child)
                return;
            if (typeof child.has_style_class_name === 'function' &&
                child.has_style_class_name('close-dialog')) {
                const dialogBox = child._dialog ?? child;
                this._registry.register(dialogBox, {
                    profile: SurfaceProfile.MODAL,
                    fallbackRadius: 18.0,
                    autoThemeRadius: true,
                    effectName: 'liquid-glass-shell-blur',
                });
            }
        };

        if (typeof actor.get_children === 'function') {
            for (const child of actor.get_children())
                inspectChild(child);
        }

        const childId = actor.connect('child-added', (_parent, child) => inspectChild(child));
        const destroyId = actor.connect('destroy', () => {
            this._actorChildWatches.delete(actor);
        });
        this._actorChildWatches.set(actor, {childId, destroyId});
    }
}
