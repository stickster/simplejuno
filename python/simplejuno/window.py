"""
Main window for SimpleJuno with JUNO-60 style control panel.
"""

import gi

gi.require_version('Gtk', '4.0')
gi.require_version('Adw', '1')

from gi.repository import Gtk, Adw, Gdk

from simplejuno.engine import Param


class SimpleJunoWindow(Adw.ApplicationWindow):
    """Main window with JUNO-60 style control panel."""

    def __init__(self, application, engine, audio_backend):
        """
        Create the main window.

        Args:
            application: Application instance
            engine: Synthesis engine
            audio_backend: Audio backend
        """
        super().__init__(application=application)

        self.engine = engine
        self.audio_backend = audio_backend

        # Window properties
        self.set_title("SimpleJuno - Virtual JUNO-60")
        self.set_default_size(1000, 600)

        # Create main layout
        self._create_ui()

        # Initialize parameters to defaults
        self._init_default_parameters()

        # Set up keyboard for playing notes
        self._setup_keyboard()

        # Set up voice state callback (instead of polling)
        self.engine.set_voice_callback(self._on_voice_count_changed)

    def _create_ui(self):
        """Create the user interface."""
        # Main container
        main_box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL)

        # Header bar
        header = Adw.HeaderBar()
        main_box.append(header)

        # Add menu button
        menu_button = Gtk.MenuButton()
        menu_button.set_icon_name("open-menu-symbolic")
        header.pack_end(menu_button)

        # Create menu
        menu = Gtk.PopoverMenu()
        menu_model = self._create_menu()
        menu.set_menu_model(menu_model)
        menu_button.set_popover(menu)

        # Scrolled window for control panel
        scrolled = Gtk.ScrolledWindow()
        scrolled.set_vexpand(True)
        scrolled.set_hexpand(True)
        main_box.append(scrolled)

        # Control panel container
        panel_box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=20)
        panel_box.set_margin_start(20)
        panel_box.set_margin_end(20)
        panel_box.set_margin_top(20)
        panel_box.set_margin_bottom(20)
        scrolled.set_child(panel_box)

        # Add sections
        panel_box.append(self._create_lfo_section())
        panel_box.append(self._create_dco_section())
        panel_box.append(self._create_vcf_section())
        panel_box.append(self._create_vca_section())
        panel_box.append(self._create_chorus_section())

        # Status bar
        status_box = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=10)
        status_box.set_margin_start(10)
        status_box.set_margin_end(10)
        status_box.set_margin_top(5)
        status_box.set_margin_bottom(5)
        status_box.add_css_class('toolbar')

        # Voice indicator label
        voices_text = Gtk.Label(label="Voices:")
        status_box.append(voices_text)

        # Create 6 voice indicators using Unicode circles
        self.voice_indicators = []
        indicator_box = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=5)
        for i in range(6):
            indicator = Gtk.Label(label="○")  # Empty circle (U+25CB)
            indicator.add_css_class("voice-indicator")
            self.voice_indicators.append(indicator)
            indicator_box.append(indicator)

        status_box.append(indicator_box)

        main_box.append(status_box)

        self.set_content(main_box)

    def _create_menu(self):
        """Create the application menu."""
        from gi.repository import Gio

        menu = Gio.Menu()

        # Add menu items
        menu.append("About SimpleJuno", "app.about")
        menu.append("Quit", "app.quit")

        return menu

    def _create_lfo_section(self):
        """Create the LFO control section."""
        group = Adw.PreferencesGroup()
        group.set_title("LFO")
        group.set_description("Low Frequency Oscillator")

        # LFO Rate
        rate_row = Adw.ActionRow()
        rate_row.set_title("Rate")
        rate_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        rate_scale.set_value(0.5)
        rate_scale.set_hexpand(True)
        rate_scale.set_draw_value(False)
        rate_scale.connect('value-changed', self._on_param_changed, Param.LFO_RATE)
        rate_row.add_suffix(rate_scale)
        group.add(rate_row)

        # LFO Delay (temporarily using this slot - will be implemented properly later)
        delay_row = Adw.ActionRow()
        delay_row.set_title("Delay")
        delay_row.set_subtitle("LFO delay time (not yet implemented)")
        delay_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        delay_scale.set_value(0.0)
        delay_scale.set_hexpand(True)
        delay_scale.set_draw_value(False)
        delay_scale.connect('value-changed', self._on_param_changed, Param.LFO_DELAY)
        delay_row.add_suffix(delay_scale)
        group.add(delay_row)

        return group

    def _create_dco_section(self):
        """Create the DCO (oscillator) control section."""
        group = Adw.PreferencesGroup()
        group.set_title("DCO")
        group.set_description("Digitally Controlled Oscillator")

        # LFO to DCO
        lfo_row = Adw.ActionRow()
        lfo_row.set_title("LFO Amount")
        lfo_row.set_subtitle("Pitch vibrato")
        lfo_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        lfo_scale.set_value(0.0)
        lfo_scale.set_hexpand(True)
        lfo_scale.set_draw_value(False)
        lfo_scale.connect('value-changed', self._on_param_changed, Param.DCO_LFO)
        lfo_row.add_suffix(lfo_scale)
        group.add(lfo_row)

        # PWM
        pwm_row = Adw.ActionRow()
        pwm_row.set_title("PWM Amount")
        pwm_row.set_subtitle("Pulse Width Modulation")
        pwm_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        pwm_scale.set_value(0.0)
        pwm_scale.set_hexpand(True)
        pwm_scale.set_draw_value(False)
        pwm_scale.connect('value-changed', self._on_param_changed, Param.DCO_PWM)
        pwm_row.add_suffix(pwm_scale)
        group.add(pwm_row)

        # PWM Mode
        pwm_mode_row = Adw.ActionRow()
        pwm_mode_row.set_title("PWM Mode")
        pwm_mode_switch = Gtk.Switch()
        pwm_mode_switch.set_active(False)
        pwm_mode_switch.connect('state-set', self._on_switch_changed, Param.DCO_PWM_MODE)
        pwm_mode_row.add_suffix(pwm_mode_switch)
        pwm_mode_row.set_subtitle("Off: Manual, On: LFO")
        group.add(pwm_mode_row)

        # Sub Oscillator
        sub_row = Adw.ActionRow()
        sub_row.set_title("Sub Oscillator")
        sub_row.set_subtitle("One octave below")
        sub_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        sub_scale.set_value(0.0)
        sub_scale.set_hexpand(True)
        sub_scale.set_draw_value(False)
        sub_scale.connect('value-changed', self._on_param_changed, Param.DCO_SUB)
        sub_row.add_suffix(sub_scale)
        group.add(sub_row)

        # Noise
        noise_row = Adw.ActionRow()
        noise_row.set_title("Noise")
        noise_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        noise_scale.set_value(0.0)
        noise_scale.set_hexpand(True)
        noise_scale.set_draw_value(False)
        noise_scale.connect('value-changed', self._on_param_changed, Param.DCO_NOISE)
        noise_row.add_suffix(noise_scale)
        group.add(noise_row)

        return group

    def _create_vcf_section(self):
        """Create the VCF (filter) control section."""
        group = Adw.PreferencesGroup()
        group.set_title("VCF")
        group.set_description("Voltage Controlled Filter")

        # HPF Frequency
        hpf_row = Adw.ActionRow()
        hpf_row.set_title("HPF Cutoff")
        hpf_row.set_subtitle("High-pass filter")
        hpf_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        hpf_scale.set_value(0.0)
        hpf_scale.set_hexpand(True)
        hpf_scale.set_draw_value(False)
        hpf_scale.connect('value-changed', self._on_param_changed, Param.HPF_CUTOFF)
        hpf_row.add_suffix(hpf_scale)
        group.add(hpf_row)

        # VCF Frequency
        freq_row = Adw.ActionRow()
        freq_row.set_title("Cutoff")
        freq_row.set_subtitle("Low-pass filter frequency")
        freq_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        freq_scale.set_value(0.8)
        freq_scale.set_hexpand(True)
        freq_scale.set_draw_value(False)
        freq_scale.connect('value-changed', self._on_param_changed, Param.VCF_FREQ)
        freq_row.add_suffix(freq_scale)
        group.add(freq_row)

        # VCF Resonance
        res_row = Adw.ActionRow()
        res_row.set_title("Resonance")
        res_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        res_scale.set_value(0.0)
        res_scale.set_hexpand(True)
        res_scale.set_draw_value(False)
        res_scale.connect('value-changed', self._on_param_changed, Param.VCF_RES)
        res_row.add_suffix(res_scale)
        group.add(res_row)

        # VCF Envelope
        env_row = Adw.ActionRow()
        env_row.set_title("Envelope Amount")
        env_row.set_subtitle("Envelope modulation of filter")
        env_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        env_scale.set_value(0.0)
        env_scale.set_hexpand(True)
        env_scale.set_draw_value(False)
        env_scale.connect('value-changed', self._on_param_changed, Param.VCF_ENV)
        env_row.add_suffix(env_scale)
        group.add(env_row)

        # VCF LFO
        lfo_row = Adw.ActionRow()
        lfo_row.set_title("LFO Amount")
        lfo_row.set_subtitle("LFO modulation of filter")
        lfo_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        lfo_scale.set_value(0.0)
        lfo_scale.set_hexpand(True)
        lfo_scale.set_draw_value(False)
        lfo_scale.connect('value-changed', self._on_param_changed, Param.VCF_LFO)
        lfo_row.add_suffix(lfo_scale)
        group.add(lfo_row)

        # VCF Keyboard Tracking
        kybd_row = Adw.ActionRow()
        kybd_row.set_title("Keyboard Tracking")
        kybd_row.set_subtitle("Filter follows key pitch")
        kybd_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        kybd_scale.set_value(0.5)
        kybd_scale.set_hexpand(True)
        kybd_scale.set_draw_value(False)
        kybd_scale.connect('value-changed', self._on_param_changed, Param.VCF_KYBD)
        kybd_row.add_suffix(kybd_scale)
        group.add(kybd_row)

        return group

    def _create_vca_section(self):
        """Create the VCA/Envelope control section."""
        group = Adw.PreferencesGroup()
        group.set_title("VCA / Envelope")
        group.set_description("Amplifier and Envelope Generator")

        # VCA Level
        level_row = Adw.ActionRow()
        level_row.set_title("Level")
        level_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        level_scale.set_value(0.7)
        level_scale.set_hexpand(True)
        level_scale.set_draw_value(False)
        level_scale.connect('value-changed', self._on_param_changed, Param.VCA_LEVEL)
        level_row.add_suffix(level_scale)
        group.add(level_row)

        # Attack
        attack_row = Adw.ActionRow()
        attack_row.set_title("Attack")
        attack_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        attack_scale.set_value(0.01)
        attack_scale.set_hexpand(True)
        attack_scale.set_draw_value(False)
        attack_scale.connect('value-changed', self._on_param_changed, Param.ENV_A)
        attack_row.add_suffix(attack_scale)
        group.add(attack_row)

        # Decay
        decay_row = Adw.ActionRow()
        decay_row.set_title("Decay")
        decay_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        decay_scale.set_value(0.3)
        decay_scale.set_hexpand(True)
        decay_scale.set_draw_value(False)
        decay_scale.connect('value-changed', self._on_param_changed, Param.ENV_D)
        decay_row.add_suffix(decay_scale)
        group.add(decay_row)

        # Sustain
        sustain_row = Adw.ActionRow()
        sustain_row.set_title("Sustain")
        sustain_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        sustain_scale.set_value(0.7)
        sustain_scale.set_hexpand(True)
        sustain_scale.set_draw_value(False)
        sustain_scale.connect('value-changed', self._on_param_changed, Param.ENV_S)
        sustain_row.add_suffix(sustain_scale)
        group.add(sustain_row)

        # Release
        release_row = Adw.ActionRow()
        release_row.set_title("Release")
        release_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0.0, 1.0, 0.01)
        release_scale.set_value(0.3)
        release_scale.set_hexpand(True)
        release_scale.set_draw_value(False)
        release_scale.connect('value-changed', self._on_param_changed, Param.ENV_R)
        release_row.add_suffix(release_scale)
        group.add(release_row)

        return group

    def _create_chorus_section(self):
        """Create the chorus effect control section."""
        group = Adw.PreferencesGroup()
        group.set_title("Chorus")
        group.set_description("Bucket-Brigade Chorus Effect")

        # Chorus I
        chorus1_row = Adw.ActionRow()
        chorus1_row.set_title("Chorus I")
        chorus1_row.set_subtitle("0.4 Hz modulation")
        chorus1_switch = Gtk.Switch()
        chorus1_switch.set_active(False)
        chorus1_switch.connect('state-set', self._on_switch_changed, Param.CHORUS_I)
        chorus1_row.add_suffix(chorus1_switch)
        group.add(chorus1_row)

        # Chorus II
        chorus2_row = Adw.ActionRow()
        chorus2_row.set_title("Chorus II")
        chorus2_row.set_subtitle("0.6 Hz modulation (can stack with I)")
        chorus2_switch = Gtk.Switch()
        chorus2_switch.set_active(False)
        chorus2_switch.connect('state-set', self._on_switch_changed, Param.CHORUS_II)
        chorus2_row.add_suffix(chorus2_switch)
        group.add(chorus2_row)

        return group

    def _init_default_parameters(self):
        """Initialize engine parameters to default values."""
        # Set default parameters to match the UI
        self.engine.set_param(Param.VCA_LEVEL, 0.7)
        self.engine.set_param(Param.ENV_A, 0.01)
        self.engine.set_param(Param.ENV_D, 0.3)
        self.engine.set_param(Param.ENV_S, 0.7)
        self.engine.set_param(Param.ENV_R, 0.3)
        self.engine.set_param(Param.VCF_FREQ, 0.8)
        self.engine.set_param(Param.VCF_KYBD, 0.5)
        self.engine.set_param(Param.LFO_RATE, 0.5)

    def _on_param_changed(self, scale, param_id):
        """Handle parameter changes from sliders."""
        value = scale.get_value()
        self.engine.set_param(param_id, value)

    def _on_switch_changed(self, switch, state, param_id):
        """Handle parameter changes from switches."""
        value = 1.0 if state else 0.0
        self.engine.set_param(param_id, value)
        return False

    def _setup_keyboard(self):
        """Set up keyboard input for playing notes."""
        # Create event controller for keyboard
        key_controller = Gtk.EventControllerKey()
        key_controller.connect('key-pressed', self._on_key_pressed)
        key_controller.connect('key-released', self._on_key_released)
        self.add_controller(key_controller)

        # Map of keys to MIDI notes (C4 = 60)
        self.key_map = {
            Gdk.KEY_z: 60,  # C
            Gdk.KEY_s: 61,  # C#
            Gdk.KEY_x: 62,  # D
            Gdk.KEY_d: 63,  # D#
            Gdk.KEY_c: 64,  # E
            Gdk.KEY_v: 65,  # F
            Gdk.KEY_g: 66,  # F#
            Gdk.KEY_b: 67,  # G
            Gdk.KEY_h: 68,  # G#
            Gdk.KEY_n: 69,  # A
            Gdk.KEY_j: 70,  # A#
            Gdk.KEY_m: 71,  # B
            Gdk.KEY_comma: 72,  # C5
        }

        self.active_keys = set()

    def _on_key_pressed(self, controller, keyval, keycode, state):
        """Handle key press for playing notes."""
        # Check if this is a key repeat (already in active_keys)
        if keyval in self.key_map:
            if keyval not in self.active_keys:
                note = self.key_map[keyval]
                print(f"[Python] Key PRESS: note={note}")
                self.engine.note_on(note, 100)
                self.active_keys.add(keyval)
            return True  # Always return True for mapped keys to prevent further processing
        return False

    def _on_key_released(self, controller, keyval, keycode, state):
        """Handle key release for stopping notes."""
        if keyval in self.key_map:
            if keyval in self.active_keys:
                note = self.key_map[keyval]
                print(f"[Python] Key RELEASE: note={note}")
                self.engine.note_off(note)
                self.active_keys.discard(keyval)
            return True  # Always return True for mapped keys
        return False

    def _on_voice_count_changed(self, count, voice_states):
        """
        Callback when voice count changes (called from audio thread).
        Use GLib.idle_add to safely update UI from the audio thread.

        Args:
            count: Number of active voices
            voice_states: List of 6 booleans indicating which voices are active
        """
        from gi.repository import GLib
        GLib.idle_add(self._update_voice_indicators_from_callback, voice_states)

    def _update_voice_indicators_from_callback(self, voice_states):
        """Update voice indicators from callback (runs in main thread)."""
        for i in range(6):
            if voice_states[i]:
                self.voice_indicators[i].set_label("●")  # Filled circle (U+25CF)
            else:
                self.voice_indicators[i].set_label("○")  # Empty circle (U+25CB)
        return False  # Don't repeat
