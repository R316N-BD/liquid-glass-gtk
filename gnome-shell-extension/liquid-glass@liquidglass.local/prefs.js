import Adw from 'gi://Adw';
import Gio from 'gi://Gio';
import Gtk from 'gi://Gtk';
import {ExtensionPreferences} from 'resource:///org/gnome/Shell/Extensions/js/extensions/prefs.js';

export default class LiquidGlassPreferences extends ExtensionPreferences {
    fillPreferencesWindow(window) {
        const _ = this.gettext.bind(this);
        const settings = this.getSettings();

        const page = new Adw.PreferencesPage({
            title: _('Liquid Glass'),
            icon_name: 'applications-graphics-symbolic',
        });

        const opticalGroup = new Adw.PreferencesGroup({
            title: _('Optical Effect (Soft Light Glass)'),
            description: _('Adjust distortion, blur, and reflections on windows in real time.'),
        });
        const settingSignalIds = [];

        settingSignalIds.push(this._addSliderRow(opticalGroup, settings, {
            key: 'refraction',
            title: _('Edge Refraction'),
            subtitle: _('Curved lens distortion around window edges'),
            min: 0.0,
            max: 45.0,
            step: 1.0,
            digits: 1,
        }));

        settingSignalIds.push(this._addSliderRow(opticalGroup, settings, {
            key: 'blur-radius',
            title: _('Soft Blur'),
            subtitle: _('Blur intensity behind the glass'),
            min: 0.0,
            max: 24.0,
            step: 0.5,
            digits: 1,
        }));

        settingSignalIds.push(this._addSliderRow(opticalGroup, settings, {
            key: 'chromatic-aberration',
            title: _('Chromatic Aberration'),
            subtitle: _('Prismatic RGB separation on refracted edges'),
            min: 0.0,
            max: 0.60,
            step: 0.02,
            digits: 2,
        }));

        settingSignalIds.push(this._addSliderRow(opticalGroup, settings, {
            key: 'specular-intensity',
            title: _('Specular Edge Highlight'),
            subtitle: _('Crisp luminous glass contour along borders'),
            min: 0.0,
            max: 0.60,
            step: 0.02,
            digits: 2,
        }));

        settingSignalIds.push(this._addSliderRow(opticalGroup, settings, {
            key: 'saturation',
            title: _('Background Saturation'),
            subtitle: _('Enhance or soften colors behind the window'),
            min: 0.80,
            max: 1.60,
            step: 0.02,
            digits: 2,
        }));

        settingSignalIds.push(this._addSliderRow(opticalGroup, settings, {
            key: 'touch-glow',
            title: _('Touch Glow (Cursor)'),
            subtitle: _('Dynamic glow following the mouse pointer'),
            min: 0.0,
            max: 0.30,
            step: 0.01,
            digits: 2,
        }));

        settingSignalIds.push(this._addSliderRow(opticalGroup, settings, {
            key: 'adaptive-contrast',
            title: _('Adaptive contrast protection'),
            subtitle: _('Protects text legibility on bright backgrounds (0.0 = off)'),
            min: 0.0,
            max: 1.0,
            step: 0.05,
            digits: 2,
        }));

        page.add(opticalGroup);

        const themeGroup = new Adw.PreferencesGroup({
            title: _('GTK & System Integration'),
            description: _('Manages GTK3/GTK4 transparency together with the extension.'),
        });

        const gtkSwitch = new Adw.SwitchRow({
            title: _('Apply transparent GTK theme automatically'),
            subtitle: _('Requires closing and reopening GTK apps after toggling'),
        });
        settings.bind(
            'manage-gtk-theme',
            gtkSwitch,
            'active',
            Gio.SettingsBindFlags.DEFAULT
        );
        themeGroup.add(gtkSwitch);

        const refractionSwitch = new Adw.SwitchRow({
            title: _('Optical refraction & GLSL shader'),
            subtitle: _('Disable to use native blur without motion trails'),
        });
        settings.bind(
            'use-experimental-refraction',
            refractionSwitch,
            'active',
            Gio.SettingsBindFlags.DEFAULT
        );
        themeGroup.add(refractionSwitch);

        const reducedTransparencySwitch = new Adw.SwitchRow({
            title: _('Reduce transparency'),
            subtitle: _('Strengthens surface contrast and disables edge refraction'),
        });
        settings.bind(
            'reduced-transparency',
            reducedTransparencySwitch,
            'active',
            Gio.SettingsBindFlags.DEFAULT
        );
        themeGroup.add(reducedTransparencySwitch);

        const resetRow = new Adw.ActionRow({
            title: _('Reset effect defaults'),
            subtitle: _('Restore all optical sliders to Soft Light Glass defaults'),
        });
        const resetButton = new Gtk.Button({
            label: _('Reset'),
            valign: Gtk.Align.CENTER,
            css_classes: ['destructive-action'],
            tooltip_text: _('Restore all optical sliders to Soft Light Glass defaults'),
        });
        resetRow.set_activatable_widget(resetButton);
        resetButton.connect('clicked', () => {
            for (const key of [
                'refraction',
                'blur-radius',
                'chromatic-aberration',
                'specular-intensity',
                'saturation',
                'touch-glow',
                'adaptive-contrast',
            ]) {
                settings.reset(key);
            }
        });
        resetRow.add_suffix(resetButton);
        themeGroup.add(resetRow);

        page.add(themeGroup);
        window.add(page);

        window.connect('close-request', () => {
            for (const id of settingSignalIds) {
                if (id)
                    settings.disconnect(id);
            }
            settingSignalIds.length = 0;
            return false;
        });
    }

    _addSliderRow(group, settings, {key, title, subtitle, min, max, step, digits}) {
        const row = new Adw.ActionRow({title, subtitle});

        const adjustment = new Gtk.Adjustment({
            lower: min,
            upper: max,
            step_increment: step,
            page_increment: step * 4,
            value: settings.get_double(key),
        });

        const scale = new Gtk.Scale({
            orientation: Gtk.Orientation.HORIZONTAL,
            adjustment,
            digits,
            draw_value: true,
            value_pos: Gtk.PositionType.RIGHT,
            hexpand: true,
            width_request: 200,
            valign: Gtk.Align.CENTER,
            tooltip_text: subtitle,
        });

        try {
            scale.update_property(
                [Gtk.AccessibleProperty.LABEL, Gtk.AccessibleProperty.DESCRIPTION],
                [title, subtitle]
            );
        } catch (_e) {
            // Gtk.AccessibleProperty may vary on older minor versions
        }

        row.set_activatable_widget(scale);

        let updating = false;
        scale.connect('value-changed', () => {
            if (updating)
                return;
            updating = true;
            settings.set_double(key, scale.get_value());
            updating = false;
        });

        const changedId = settings.connect(`changed::${key}`, () => {
            if (updating)
                return;
            updating = true;
            adjustment.set_value(settings.get_double(key));
            updating = false;
        });

        row.add_suffix(scale);
        group.add(row);
        return changedId;
    }
}
