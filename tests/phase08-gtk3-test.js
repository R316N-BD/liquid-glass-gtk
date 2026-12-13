#!/usr/bin/env gjs
'use strict';

imports.gi.versions.Gtk = '3.0';
imports.gi.versions.Gdk = '3.0';

const Gtk = imports.gi.Gtk;
const Gdk = imports.gi.Gdk;

Gtk.init(null);

const win = new Gtk.Window({
    title: 'Phase 08 Visual Test - GTK 3',
    default_width: 560,
    default_height: 620,
});
win.connect('destroy', () => Gtk.main_quit());

const header = new Gtk.HeaderBar({
    title: 'Phase 08 Visual Test (GTK 3)',
    subtitle: 'Focus, Disabled, Indeterminate, DnD, Dim Label & MenuBar',
    show_close_button: true,
});
win.set_titlebar(header);

const root = new Gtk.Box({
    orientation: Gtk.Orientation.VERTICAL,
    spacing: 10,
});

/* 1. GtkMenuBar */
const menubar = new Gtk.MenuBar();

const fileItem = new Gtk.MenuItem({ label: 'File' });
const fileMenu = new Gtk.Menu();
fileMenu.append(new Gtk.MenuItem({ label: 'New Window' }));
fileMenu.append(new Gtk.SeparatorMenuItem());
const quitItem = new Gtk.MenuItem({ label: 'Quit' });
quitItem.connect('activate', () => Gtk.main_quit());
fileMenu.append(quitItem);
fileItem.set_submenu(fileMenu);

const viewItem = new Gtk.MenuItem({ label: 'View' });
const viewMenu = new Gtk.Menu();
const checkMenu = new Gtk.CheckMenuItem({ label: 'Show Overlay', active: true });
viewMenu.append(checkMenu);
const radioMenuA = new Gtk.RadioMenuItem({ label: 'Mode A', active: true });
const radioMenuB = Gtk.RadioMenuItem.new_with_label_from_widget(radioMenuA, 'Mode B');
viewMenu.append(radioMenuA);
viewMenu.append(radioMenuB);
viewItem.set_submenu(viewMenu);

const helpItem = new Gtk.MenuItem({ label: 'Help' });
menubar.append(fileItem);
menubar.append(viewItem);
menubar.append(helpItem);
root.pack_start(menubar, false, false, 0);

const content = new Gtk.Box({
    orientation: Gtk.Orientation.VERTICAL,
    spacing: 12,
    margin_top: 12,
    margin_bottom: 12,
    margin_start: 16,
    margin_end: 16,
});
root.pack_start(content, true, true, 0);

/* 2. Primary & Secondary (.dim-label) Text */
const textBox = new Gtk.Box({ orientation: Gtk.Orientation.VERTICAL, spacing: 4 });
const primaryLabel = new Gtk.Label({
    label: '<b>Primary Label (GTK 3)</b>',
    use_markup: true,
    xalign: 0,
});
const dimLabel = new Gtk.Label({
    label: 'Secondary .dim-label text for WCAG contrast measurement',
    xalign: 0,
    wrap: true,
});
dimLabel.get_style_context().add_class('dim-label');
textBox.pack_start(primaryLabel, false, false, 0);
textBox.pack_start(dimLabel, false, false, 0);
content.pack_start(textBox, false, false, 0);

/* 3. Interactive Controls (Tab / Shift+Tab focus) */
const focusFrame = new Gtk.Frame({ label: 'Interactive & Keyboard Focus (Tab / Shift+Tab)' });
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
const normalEntry = new Gtk.Entry({ placeholder_text: 'Focus entry...' });
const combo = new Gtk.ComboBoxText();
combo.append_text('Option 1');
combo.append_text('Option 2');
combo.set_active(0);

focusBox.pack_start(normalBtn, false, false, 0);
focusBox.pack_start(toggleBtn, false, false, 0);
focusBox.pack_start(normalSwitch, false, false, 0);
focusBox.pack_start(normalEntry, true, true, 0);
focusBox.pack_start(combo, false, false, 0);
focusFrame.add(focusBox);
content.pack_start(focusFrame, false, false, 0);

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
const disScale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0, 100, 1);
disScale.set_value(50);
disScale.set_sensitive(false);
disScale.set_hexpand(true);

disBox.pack_start(disBtn, false, false, 0);
disBox.pack_start(disEntry, false, false, 0);
disBox.pack_start(disSwitch, false, false, 0);
disBox.pack_start(disScale, true, true, 0);
disFrame.add(disBox);
content.pack_start(disFrame, false, false, 0);

/* 5. CheckButton & RadioButton (:indeterminate & :disabled) */
const checkFrame = new Gtk.Frame({ label: 'CheckButton & RadioButton (:indeterminate / :disabled)' });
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

const rb1 = new Gtk.RadioButton({ label: 'Radio Active', active: true });
const rb2 = Gtk.RadioButton.new_with_label_from_widget(rb1, 'Radio Indeterminate');
rb2.set_inconsistent(true);
const rb3 = Gtk.RadioButton.new_with_label_from_widget(rb1, 'Radio Disabled');
rb3.set_sensitive(false);

checkGrid.attach(cbActive, 0, 0, 1, 1);
checkGrid.attach(cbIndet, 1, 0, 1, 1);
checkGrid.attach(cbDisabled, 2, 0, 1, 1);
checkGrid.attach(rb1, 0, 1, 1, 1);
checkGrid.attach(rb2, 1, 1, 1, 1);
checkGrid.attach(rb3, 2, 1, 1, 1);
checkFrame.add(checkGrid);
content.pack_start(checkFrame, false, false, 0);

/* 6. Notebook Tabs (tab:focus) */
const notebook = new Gtk.Notebook();
const tab1Label = new Gtk.Label({ label: 'Tab 1 content (use Tab key to focus tab headers)', margin_top: 8, margin_bottom: 8 });
const tab2Label = new Gtk.Label({ label: 'Tab 2 content', margin_top: 8, margin_bottom: 8 });
notebook.append_page(tab1Label, new Gtk.Label({ label: 'Tab One' }));
notebook.append_page(tab2Label, new Gtk.Label({ label: 'Tab Two' }));
content.pack_start(notebook, false, false, 0);

/* 7. Drag and Drop (*:drop(active)) */
const dndFrame = new Gtk.Frame({ label: 'Drag & Drop Target (*:drop(active))' });
const dndBox = new Gtk.Box({
    orientation: Gtk.Orientation.HORIZONTAL,
    spacing: 12,
    margin_top: 8,
    margin_bottom: 8,
    margin_start: 8,
    margin_end: 8,
});

const dragSourceBtn = new Gtk.Button({ label: 'Drag Me ->' });
const targets = [Gtk.TargetEntry.new('text/plain', Gtk.TargetFlags.SAME_APP, 0)];
dragSourceBtn.drag_source_set(Gdk.ModifierType.BUTTON1_MASK, targets, Gdk.DragAction.COPY);
dragSourceBtn.connect('drag-data-get', (_w, _ctx, selData) => {
    selData.set_text('LiquidGlassDnD', -1);
});

const dropTargetBtn = new Gtk.Button({ label: 'Drop Here (:drop(active))', hexpand: true });
dropTargetBtn.drag_dest_set(Gtk.DestDefaults.ALL, targets, Gdk.DragAction.COPY);
dropTargetBtn.connect('drag-data-received', (_w, _ctx, _x, _y, selData) => {
    const txt = selData.get_text();
    dropTargetBtn.set_label(`Dropped: ${txt || 'item'}`);
});

dndBox.pack_start(dragSourceBtn, false, false, 0);
dndBox.pack_start(dropTargetBtn, true, true, 0);
dndFrame.add(dndBox);
content.pack_start(dndFrame, false, false, 0);

win.add(root);
win.show_all();
Gtk.main();
