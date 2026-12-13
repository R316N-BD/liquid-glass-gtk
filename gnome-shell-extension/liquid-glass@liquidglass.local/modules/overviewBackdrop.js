import Meta from 'gi://Meta';
import Shell from 'gi://Shell';
import * as Background from 'resource:///org/gnome/shell/ui/background.js';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';

/**
 * Manages the per-monitor wallpaper backdrop behind Overview, Dash, and App Folders.
 */
export class OverviewBackdrop {
    constructor() {
        this._bgGroup = null;
        this._bgManagers = [];
    }

    get actor() {
        return this._bgGroup;
    }

    setup() {
        const overviewGroup = Main.layoutManager?.overviewGroup;
        if (!overviewGroup)
            return;

        this.teardown();

        try {
            const bgGroup = new Meta.BackgroundGroup({name: 'liquid-glass-overview-bg'});
            bgGroup.add_effect(new Shell.BlurEffect({
                radius: 4,
                brightness: 0.88,
                mode: Shell.BlurMode.ACTOR,
            }));

            const monitors = Main.layoutManager.monitors || [];
            for (let i = 0; i < monitors.length; i++) {
                const manager = new Background.BackgroundManager({
                    container: bgGroup,
                    monitorIndex: i,
                    controlPosition: true,
                });
                this._bgManagers.push(manager);
            }

            overviewGroup.insert_child_at_index(bgGroup, 0);
            this._bgGroup = bgGroup;
        } catch (e) {
            console.warn(`[LiquidGlass] Failed to create Overview backdrop: ${e.message}`);
            this.teardown();
        }
    }

    teardown() {
        for (const manager of this._bgManagers) {
            try {
                manager?.destroy();
            } catch (_e) {
                // manager may already be destroyed
            }
        }
        this._bgManagers = [];

        if (this._bgGroup) {
            try {
                this._bgGroup.destroy();
            } catch (_e) {
                // actor may already be destroyed
            }
            this._bgGroup = null;
        }
    }
}
