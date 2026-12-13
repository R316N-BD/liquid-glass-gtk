import GLib from 'gi://GLib';
import {SurfaceProfile} from './effectFactory.js';

const POINTER_MIN_INTERVAL_US = 33000;
const POINTER_MIN_DELTA_PX = 4;

export class PointerTracker {
    constructor(registry) {
        this._registry = registry;
        this._cursorTracker = null;
        this._cursorMovedId = 0;
        this._activeActor = null;
        this._lastUpdateUs = 0;
        this._lastX = -9999;
        this._lastY = -9999;
    }

    sync(want) {
        if (want && !this._cursorMovedId) {
            try {
                this._cursorTracker = global.backend.get_cursor_tracker();
                this._cursorMovedId = this._cursorTracker.connect(
                    'position-invalidated',
                    () => this._onPositionChanged()
                );
            } catch (e) {
                console.warn(`[LiquidGlass] Failed to connect CursorTracker: ${e.message}`);
                this._cursorTracker = null;
                this._cursorMovedId = 0;
            }
        } else if (!want && this._cursorMovedId) {
            this.destroy();
        }
    }

    clearActor(actor) {
        if (this._activeActor === actor) {
            this._activeActor = null;
            this._lastUpdateUs = 0;
            this._lastX = -9999;
            this._lastY = -9999;
        }
    }

    destroy() {
        if (this._cursorMovedId && this._cursorTracker) {
            try {
                this._cursorTracker.disconnect(this._cursorMovedId);
            } catch (_e) {
                // tracker may already be disposed
            }
            this._cursorMovedId = 0;
        }
        this._cursorTracker = null;

        if (this._activeActor) {
            const prev = this._registry.get(this._activeActor);
            if (prev?.isNative && prev.effect && prev.hasPointer) {
                prev.hasPointer = false;
                prev.effect.set_pointer(0.0, 0.0, 0.0);
            }
            this._activeActor = null;
            this._lastUpdateUs = 0;
            this._lastX = -9999;
            this._lastY = -9999;
        }
    }

    _onPositionChanged() {
        if (!this._cursorTracker)
            return;

        const [coords] = this._cursorTracker.get_pointer();
        const stageX = coords.x;
        const stageY = coords.y;

        let targetActor = null;
        let targetEntry = null;
        let targetX = 0.0;
        let targetY = 0.0;

        for (const [actor, entry] of this._registry.entries()) {
            if (!entry || entry.profile === SurfaceProfile.WINDOW ||
                !entry.isNative || !entry.effect || !actor.mapped || !actor.visible) {
                continue;
            }

            const [w, h] = actor.get_size();
            const [ok, lx, ly] = actor.transform_stage_point(stageX, stageY);
            if (ok && lx >= 0 && ly >= 0 && lx <= w && ly <= h) {
                targetActor = actor;
                targetEntry = entry;
                targetX = lx;
                targetY = ly;
                break;
            }
        }

        if (!targetActor) {
            const actors = global.get_window_actors();
            for (let i = actors.length - 1; i >= 0; i--) {
                const actor = actors[i];
                const entry = this._registry.get(actor);
                if (!entry || !entry.isNative || !entry.effect || !actor.visible)
                    continue;

                const [w, h] = actor.get_size();
                const [ok, lx, ly] = actor.transform_stage_point(stageX, stageY);
                if (ok && lx >= 0 && ly >= 0 && lx <= w && ly <= h) {
                    targetActor = actor;
                    targetEntry = entry;
                    targetX = lx;
                    targetY = ly;
                    break;
                }
            }
        }

        if (this._activeActor && this._activeActor !== targetActor) {
            const prev = this._registry.get(this._activeActor);
            if (prev?.isNative && prev.effect && prev.hasPointer) {
                prev.hasPointer = false;
                prev.effect.set_pointer(0.0, 0.0, 0.0);
            }
            this._activeActor = null;
            this._lastUpdateUs = 0;
            this._lastX = -9999;
            this._lastY = -9999;
        }

        if (targetActor && targetEntry) {
            const nowUs = GLib.get_monotonic_time();
            if (this._activeActor === targetActor) {
                if (Math.abs(targetX - this._lastX) < POINTER_MIN_DELTA_PX &&
                    Math.abs(targetY - this._lastY) < POINTER_MIN_DELTA_PX)
                    return;
                if ((nowUs - this._lastUpdateUs) < POINTER_MIN_INTERVAL_US)
                    return;
            }
            targetEntry.hasPointer = true;
            targetEntry.effect.set_pointer(targetX, targetY, 1.0);
            this._activeActor = targetActor;
            this._lastUpdateUs = nowUs;
            this._lastX = targetX;
            this._lastY = targetY;
        }
    }
}
