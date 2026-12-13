import * as Main from 'resource:///org/gnome/shell/ui/main.js';
import {SurfaceProfile} from './effectFactory.js';
import {OverviewBackdrop} from './overviewBackdrop.js';
import {
    inspectModalDialog,
    inspectOverviewGroupChild,
    inspectUiGroupChild,
} from './shellInspectors.js';

const SHELL_EFFECT_NAME = 'liquid-glass-shell-blur';

export class ShellSurfaces {
    constructor(registry) {
        this._registry = registry;
        this._connections = [];
        this._overviewBackdrop = new OverviewBackdrop();
        this._hoveredGridTile = null;
    }

    enable() {
        this._overviewBackdrop.setup();
        this._attachStaticSurfaces();

        const register = (actor, profile, radius, autoTheme = true, flat = false) =>
            this._registerShellActor(actor, profile, radius, autoTheme, flat);
        const connectTemporary = (obj, signal, handler) =>
            this._connectTemporary(obj, signal, handler);

        this._watchContainer(
            Main.messageTray?._bannerBin,
            child => register(child, SurfaceProfile.POPOVER, 16.0, true)
        );
        this._watchContainer(
            Main.layoutManager?.modalDialogGroup,
            child => inspectModalDialog(child, {register, connectTemporary})
        );
        this._watchContainer(
            Main.layoutManager?.uiGroup ?? Main.uiGroup,
            child => inspectUiGroupChild(child, {register, connectTemporary})
        );
        this._watchContainer(
            Main.layoutManager?.overviewGroup,
            child => inspectOverviewGroupChild(child, {
                overviewBgGroup: this._overviewBackdrop.actor,
                register,
            })
        );
        const appGrid = Main.overview?._overview?.controls?._appDisplay?._grid;
        if (appGrid) {
            this._watchContainer(
                appGrid,
                tile => this._watchAppGridTile(tile)
            );
        }
        this._watchBackgroundChanges();
    }

    _invalidateActor(actor) {
        if (!actor)
            return;
        const entry = this._registry.get(actor);
        if (entry?.isNative && typeof entry.effect?.invalidate === 'function')
            entry.effect.invalidate();
        actor.queue_redraw();
    }

    _watchBackgroundChanges() {
        const refreshPanel = () => this._invalidateActor(Main.panel);
        const refreshOverview = () => {
            this._invalidateActor(Main.panel);
            this._invalidateActor(Main.overview?.dash?._background);
        };

        if (Main.overview) {
            for (const sig of ['showing', 'shown'])
                this._connectTracked(Main.overview, sig, refreshOverview);
            for (const sig of ['hiding', 'hidden']) {
                this._connectTracked(Main.overview, sig, () => {
                    this._clearHoveredGridTile();
                    refreshPanel();
                });
            }
        }

        if (global.workspace_manager) {
            this._connectTracked(
                global.workspace_manager,
                'active-workspace-changed',
                refreshPanel
            );
        }

        if (global.display)
            this._connectTracked(global.display, 'notify::focus-window', refreshPanel);

        if (global.window_manager) {
            for (const sig of ['map', 'destroy', 'minimize', 'unminimize', 'size-change'])
                this._connectTracked(global.window_manager, sig, refreshPanel);
        }

        if (Main.layoutManager) {
            this._connectTracked(Main.layoutManager, 'monitors-changed', () => {
                this._overviewBackdrop.setup();
            });
        }
    }

    disable() {
        this._clearHoveredGridTile();
        this._overviewBackdrop.teardown();
        for (const {obj, id} of this._connections) {
            try {
                if (obj && id)
                    obj.disconnect(id);
            } catch (_e) {
                // object may already be destroyed
            }
        }
        this._connections = [];
    }

    _connectTracked(obj, signal, handler) {
        if (!obj || typeof obj.connect !== 'function')
            return 0;
        const id = obj.connect(signal, handler);
        this._connections.push({obj, id});
        return id;
    }

    _watchContainer(container, onChild) {
        if (!container)
            return;

        if (typeof container.get_children === 'function') {
            for (const child of container.get_children())
                onChild(child);
        }

        this._connectTracked(container, 'child-added', (_parent, child) => {
            if (child)
                onChild(child);
        });
    }

    _registerShellActor(actor, profile, fallbackRadius, autoThemeRadius = true, flatGlass = false) {
        if (!actor || this._registry.has(actor))
            return;
        this._registry.register(actor, {
            profile,
            fallbackRadius,
            autoThemeRadius,
            flatGlass,
            effectName: SHELL_EFFECT_NAME,
        });
    }

    _attachStaticSurfaces() {
        this._registerShellActor(Main.panel, SurfaceProfile.PANEL, 0.0, false, true);

        const statusArea = Main.panel?.statusArea;
        if (statusArea) {
            for (const indicator of Object.values(statusArea)) {
                const menuBox = indicator?.menu?.box;
                if (menuBox)
                    this._registerShellActor(menuBox, SurfaceProfile.POPOVER, 20.0, true);
            }
        }

        this._registerShellActor(
            Main.overview?.dash?._background,
            SurfaceProfile.PANEL,
            24.0,
            true
        );
        this._registerShellActor(
            Main.overview?.searchEntry,
            SurfaceProfile.POPOVER,
            18.0,
            true
        );
        this._registerShellActor(
            Main.screenshotUI?._panel,
            SurfaceProfile.OSD,
            32.0,
            true
        );

        const appDisplay = Main.overview?._overview?.controls?._appDisplay;
        if (appDisplay) {
            this._registerShellActor(appDisplay._nextPageArrow, SurfaceProfile.OSD, 999.0, true);
            this._registerShellActor(appDisplay._prevPageArrow, SurfaceProfile.OSD, 999.0, true);
        }
    }

    _connectTemporary(obj, signal, handler) {
        if (!obj || typeof obj.connect !== 'function')
            return () => {};

        let cleaned = false;
        let sigId = 0;
        let destroyId = 0;

        const cleanup = () => {
            if (cleaned)
                return;
            cleaned = true;
            this._disconnectOne(obj, sigId);
            this._disconnectOne(obj, destroyId);
        };

        sigId = this._connectTracked(obj, signal, (...args) => handler(...args, cleanup));
        destroyId = this._connectTracked(obj, 'destroy', cleanup);
        return cleanup;
    }

    _watchAppGridTile(tile) {
        if (!tile || typeof tile.has_style_class_name !== 'function')
            return;
        if (!tile.has_style_class_name('overview-tile') &&
            !tile.has_style_class_name('app-well-app'))
            return;

        this._connectTemporary(tile, 'notify::hover', () => {
            if (tile.hover) {
                if (this._hoveredGridTile && this._hoveredGridTile !== tile)
                    this._registry.unregister(this._hoveredGridTile);
                this._hoveredGridTile = tile;
                this._registerShellActor(tile, SurfaceProfile.POPOVER, 24.0, true);
            } else if (this._hoveredGridTile === tile) {
                this._clearHoveredGridTile();
            }
        });
    }

    _clearHoveredGridTile() {
        if (!this._hoveredGridTile)
            return;
        this._registry.unregister(this._hoveredGridTile);
        this._hoveredGridTile = null;
    }

    _disconnectOne(obj, id) {
        if (!obj || !id)
            return;
        try {
            obj.disconnect(id);
        } catch (_e) {
            // already destroyed
        }
        this._connections = this._connections.filter(c => !(c.obj === obj && c.id === id));
    }
}
