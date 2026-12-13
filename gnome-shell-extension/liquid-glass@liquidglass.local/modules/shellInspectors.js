import * as Main from 'resource:///org/gnome/shell/ui/main.js';
import {SurfaceProfile} from './effectFactory.js';

export function findDescendantByStyleClass(root, styleClass, maxDepth = 4) {
    if (!root || maxDepth < 0)
        return null;
    if (typeof root.has_style_class_name === 'function' && root.has_style_class_name(styleClass))
        return root;
    if (typeof root.get_children !== 'function')
        return null;

    for (const child of root.get_children()) {
        const match = findDescendantByStyleClass(child, styleClass, maxDepth - 1);
        if (match)
            return match;
    }
    return null;
}

export function findAllDescendantsByStyleClass(root, styleClass, maxDepth = 4, results = []) {
    if (!root || maxDepth < 0)
        return results;
    if (typeof root.has_style_class_name === 'function' && root.has_style_class_name(styleClass))
        results.push(root);
    if (typeof root.get_children !== 'function')
        return results;

    for (const child of root.get_children())
        findAllDescendantsByStyleClass(child, styleClass, maxDepth - 1, results);
    return results;
}

export function inspectModalDialog(child, {register, connectTemporary}) {
    if (!child)
        return;
    const dialogActor = child.dialogLayout?._dialog ??
        findDescendantByStyleClass(child, 'modal-dialog', 4);
    if (dialogActor) {
        register(dialogActor, SurfaceProfile.MODAL, 18.0, true);
        return;
    }

    connectTemporary(child, 'child-added', (_parent, _sub, cleanup) => {
        const lateDialog = child.dialogLayout?._dialog ??
            findDescendantByStyleClass(child, 'modal-dialog', 4);
        if (lateDialog) {
            register(lateDialog, SurfaceProfile.MODAL, 18.0, true);
            cleanup();
        }
    });
}

export function inspectUiGroupChild(child, {register, connectTemporary}) {
    if (!child)
        return;

    if (child._hbox && typeof child._hbox.has_style_class_name === 'function' &&
        child._hbox.has_style_class_name('osd-window')) {
        register(child._hbox, SurfaceProfile.OSD, 999.0, true);
        return;
    }

    if (typeof child.has_style_class_name === 'function' &&
        child.has_style_class_name('osd-window')) {
        register(child, SurfaceProfile.OSD, 999.0, true);
        return;
    }

    if (typeof child.has_style_class_name === 'function' &&
        child.has_style_class_name('switcher-popup')) {
        const list = child._switcherList ??
            findDescendantByStyleClass(child, 'switcher-list', 3);
        if (list) {
            register(list, SurfaceProfile.POPOVER, 28.0, true);
        } else {
            connectTemporary(child, 'child-added', (_p, sub, cleanup) => {
                const found = sub && typeof sub.has_style_class_name === 'function' &&
                    sub.has_style_class_name('switcher-list')
                    ? sub
                    : findDescendantByStyleClass(child, 'switcher-list', 3);
                if (found) {
                    register(found, SurfaceProfile.POPOVER, 28.0, true);
                    cleanup();
                }
            });
        }
        return;
    }

    const wsLists = [];
    if (child._list && typeof child._list.has_style_class_name === 'function' &&
        child._list.has_style_class_name('workspace-switcher'))
        wsLists.push(child._list);
    for (const wsList of findAllDescendantsByStyleClass(child, 'workspace-switcher', 3)) {
        if (!wsLists.includes(wsList))
            wsLists.push(wsList);
    }
    if (wsLists.length > 0) {
        for (const wsList of wsLists)
            register(wsList, SurfaceProfile.OSD, 999.0, true);
        return;
    }

    if (child.name === 'LookingGlassDialog') {
        register(child, SurfaceProfile.MODAL, 16.0, true);
        return;
    }

    if (typeof child.has_style_class_name === 'function' &&
        child.has_style_class_name('osd-monitor-label')) {
        register(child, SurfaceProfile.OSD, 16.0, true);
        return;
    }

    if (typeof child.has_style_class_name === 'function' &&
        child.has_style_class_name('pad-osd-window')) {
        register(child, SurfaceProfile.OSD, 20.0, true);
        return;
    }

    if (typeof child.has_style_class_name === 'function' &&
        child.has_style_class_name('dash-label')) {
        register(child, SurfaceProfile.OSD, 999.0, true);
        return;
    }

    if (typeof child.has_style_class_name === 'function' &&
        child.has_style_class_name('popup-menu-boxpointer') &&
        child.bin?.child) {
        register(child.bin.child, SurfaceProfile.POPOVER, 20.0, true);
        return;
    }

    if (typeof child.has_style_class_name === 'function' &&
        child.has_style_class_name('app-folder-dialog')) {
        register(child, SurfaceProfile.MODAL, 28.0, true);
        return;
    }

    if (typeof child.has_style_class_name === 'function' &&
        child.has_style_class_name('resize-popup')) {
        register(child, SurfaceProfile.OSD, 16.0, true);
        return;
    }

    if (typeof child.has_style_class_name === 'function' &&
        child.has_style_class_name('screenshot-ui-tooltip')) {
        register(child, SurfaceProfile.OSD, 999.0, true);
        return;
    }

    if (typeof child.has_style_class_name === 'function' &&
        child.has_style_class_name('rename-folder-popup')) {
        register(child, SurfaceProfile.POPOVER, 16.0, true);
        return;
    }

    if (typeof child.has_style_class_name === 'function' &&
        child.has_style_class_name('tile-preview')) {
        register(child, SurfaceProfile.PANEL, 16.0, true);
    }
}

export function inspectOverviewGroupChild(child, {overviewBgGroup, register}) {
    if (!child || child === overviewBgGroup || child === Main.overview?._overview)
        return;

    const folderDialog = child._viewBox &&
        typeof child._viewBox.has_style_class_name === 'function' &&
        child._viewBox.has_style_class_name('app-folder-dialog')
        ? child._viewBox
        : findDescendantByStyleClass(child, 'app-folder-dialog', 3);

    if (folderDialog)
        register(folderDialog, SurfaceProfile.MODAL, 28.0, true);

    const windowCaption = typeof child.has_style_class_name === 'function' &&
        child.has_style_class_name('window-caption')
        ? child
        : findDescendantByStyleClass(child, 'window-caption', 3);
    if (windowCaption)
        register(windowCaption, SurfaceProfile.OSD, 999.0, true);
}
