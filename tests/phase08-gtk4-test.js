#!/usr/bin/env gjs
'use strict';

import Gtk from 'gi://Gtk?version=4.0';
import Gdk from 'gi://Gdk?version=4.0';
import Gio from 'gi://Gio';
import GObject from 'gi://GObject';

const app = new Gtk.Application({
    application_id: 'org.liquidglass.Phase08Gtk4Test',
});

app.connect('activate', () => {
    const win = new Gtk.ApplicationWindow({
        application: app,
        title: 'Phase 08 Visual Test (GTK 4)',
        default_width: 600,
        default_height: 660,
    });

    const header = new Gtk.HeaderBar();
    win.set_titlebar(header);

    const root = new Gtk.Box({
        orientation: Gtk.Orientation.VERTICAL,
        spacing: 10,
    });

    /* 1. GtkPopoverMenuBar */
    const menuModel = new Gio.Menu();
    const fileMenu = new Gio.Menu();
    fileMenu.append('New Window', 'app.noop');
    fileMenu.append('Quit', 'app.quit');
    menuModel.append_submenu('File', fileMenu);

    const viewMenu = new Gio.Menu();
    viewMenu.append('Toggle Preview', 'app.noop');
    menuModel.append_submenu('View', viewMenu);

    const helpMenu = new Gio.Menu();
    helpMenu.append('About', 'app.noop');
    menuModel.append_submenu('Help', helpMenu);

    const quitAction = new Gio.SimpleAction({ name: 'quit' });
    quitAction.connect('activate', () => app.quit());
    app.add_action(quitAction);

    const noopAction = new Gio.SimpleAction({ name: 'noop' });
    app.add_action(noopAction);

    const menubar = Gtk.PopoverMenuBar.new_from_model(menuModel);
    root.append(menubar);

    const content = new Gtk.Box({
        orientation: Gtk.Orientation.VERTICAL,
        spacing: 12,
        margin_top: 12,
        margin_bottom: 12,
        margin_start: 16,
        margin_end: 16,
    });
    root.append(content);

    /* 2. Primary & Secondary (.dim-label) Text */
    const textBox = new Gtk.Box({ orientation: Gtk.Orientation.VERTICAL, spacing: 4 });
    const primaryLabel = new Gtk.Label({
        label: '<b>Primary Label (GTK 4)</b>',
        use_markup: true,
        xalign: 0,
    });
    const dimLabel = new Gtk.Label({
        label: 'Secondary .dim-label text for WCAG contrast measurement',
        xalign: 0,
        wrap: true,
    });
    dimLabel.add_css_class('dim-label');
    textBox.append(primaryLabel);
    textBox.append(dimLabel);
    content.append(textBox);

    /* 3. Interactive Controls (:focus-visible via Tab / Shift+Tab + DropDown) */
    const focusFrame = new Gtk.Frame({ label: 'Interactive, DropDown & :focus-visible (Tab / Shift+Tab)' });
    const focusBox = new Gtk.Box({
        orientation: Gtk.Orientation.HORIZONTAL,
        spacing: 8,
        margin_top: 8,
        margin_bottom: 8,
        margin_start: 8,
        margin_end: 8,
    });
    const normalBtn = new Gtk.Button({ label: 'Button' });
    const toggleBtn = new Gtk.ToggleButton({ label: 'Toggle', active: true });
    const normalSwitch = new Gtk.Switch({ active: true, valign: Gtk.Align.CENTER });
    const normalEntry = new Gtk.Entry({ placeholder_text: 'Focus entry...', hexpand: true });
    const dropdown = Gtk.DropDown.new_from_strings(['DropDown 1', 'DropDown 2', 'DropDown 3']);

    focusBox.append(normalBtn);
    focusBox.append(toggleBtn);
    focusBox.append(normalSwitch);
    focusBox.append(normalEntry);
    focusBox.append(dropdown);
    focusFrame.set_child(focusBox);
    content.append(focusFrame);

    /* 4. Disabled Controls (:disabled) */
    const disFrame = new Gtk.Frame({ label: 'Disabled State (:disabled)' });
    const disBox = new Gtk.Box({
        orientation: Gtk.Orientation.HORIZONTAL,
        spacing: 8,
        margin_top: 8,
        margin_bottom: 8,
        margin_start: 8,
        margin_end: 8,
    });
    const disBtn = new Gtk.Button({ label: 'Disabled', sensitive: false });
    const disEntry = new Gtk.Entry({ text: 'Disabled entry', sensitive: false });
    const disSwitch = new Gtk.Switch({ active: true, sensitive: false, valign: Gtk.Align.CENTER });
    const disDrop = Gtk.DropDown.new_from_strings(['Disabled']);
    disDrop.set_sensitive(false);
    const disScale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0, 100, 1);
    disScale.set_value(50);
    disScale.set_sensitive(false);
    disScale.set_hexpand(true);

    disBox.append(disBtn);
    disBox.append(disEntry);
    disBox.append(disSwitch);
    disBox.append(disDrop);
    disBox.append(disScale);
    disFrame.set_child(disBox);
    content.append(disFrame);

    /* 5. CheckButton & Radio-grouped CheckButton (:indeterminate & :disabled) */
    const checkFrame = new Gtk.Frame({ label: 'CheckButton & Grouped Radio (:indeterminate / :disabled)' });
    const checkGrid = new Gtk.Grid({
        column_spacing: 16,
        row_spacing: 6,
        margin_top: 8,
        margin_bottom: 8,
        margin_start: 8,
        margin_end: 8,
    });

    const cbActive = new Gtk.CheckButton({ label: 'Checked', active: true });
    const cbIndet = new Gtk.CheckButton({ label: 'Indeterminate', inconsistent: true });
    const cbDisabled = new Gtk.CheckButton({ label: 'Disabled', active: true, sensitive: false });

    const rb1 = new Gtk.CheckButton({ label: 'Radio Active', active: true });
    const rb2 = new Gtk.CheckButton({ label: 'Radio Indeterminate', inconsistent: true });
    rb2.set_group(rb1);
    const rb3 = new Gtk.CheckButton({ label: 'Radio Disabled', sensitive: false });
    rb3.set_group(rb1);

    checkGrid.attach(cbActive, 0, 0, 1, 1);
    checkGrid.attach(cbIndet, 1, 0, 1, 1);
    checkGrid.attach(cbDisabled, 2, 0, 1, 1);
    checkGrid.attach(rb1, 0, 1, 1, 1);
    checkGrid.attach(rb2, 1, 1, 1, 1);
    checkGrid.attach(rb3, 2, 1, 1, 1);
    checkFrame.set_child(checkGrid);
    content.append(checkFrame);

    /* 6. Notebook Tabs (tab:focus-visible) */
    const notebook = new Gtk.Notebook();
    const tab1Label = new Gtk.Label({ label: 'Tab 1 content (use Tab key to focus tab headers)', margin_top: 8, margin_bottom: 8 });
    const tab2Label = new Gtk.Label({ label: 'Tab 2 content', margin_top: 8, margin_bottom: 8 });
    notebook.append_page(tab1Label, new Gtk.Label({ label: 'Tab One' }));
    notebook.append_page(tab2Label, new Gtk.Label({ label: 'Tab Two' }));
    content.append(notebook);

    /* 7. Drag and Drop (GtkDropTarget -> *:drop(active)) */
    const dndFrame = new Gtk.Frame({ label: 'Drag & Drop Target (GtkDropTarget -> *:drop(active))' });
    const dndBox = new Gtk.Box({
        orientation: Gtk.Orientation.HORIZONTAL,
        spacing: 12,
        margin_top: 8,
        margin_bottom: 8,
        margin_start: 8,
        margin_end: 8,
    });

    const dragBtn = new Gtk.Button({ label: 'Drag Me ->' });
    const dragSource = new Gtk.DragSource({ actions: Gdk.DragAction.COPY });
    dragSource.connect('prepare', () => {
        const val = new GObject.Value();
        val.init(GObject.TYPE_STRING);
        val.set_string('LiquidGlassDnD');
        return Gdk.ContentProvider.new_for_value(val);
    });
    dragBtn.add_controller(dragSource);

    const dropBtn = new Gtk.Button({ label: 'Drop Here (:drop(active))', hexpand: true });
    const dropTarget = Gtk.DropTarget.new(GObject.TYPE_STRING, Gdk.DragAction.COPY);
    dropTarget.connect('drop', (_target, value) => {
        dropBtn.set_label(`Dropped: ${value}`);
        return true;
    });
    dropBtn.add_controller(dropTarget);

    dndBox.append(dragBtn);
    dndBox.append(dropBtn);
    dndFrame.set_child(dndBox);
    content.append(dndFrame);

    win.set_child(root);
    win.present();
});

app.run([]);
