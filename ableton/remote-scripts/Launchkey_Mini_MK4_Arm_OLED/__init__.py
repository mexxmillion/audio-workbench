"""Record arm and workflow shortcuts for the Launchkey Mini MK4."""

from functools import partial
from types import SimpleNamespace

from ableton.v3.control_surface.components import MixerComponent
from ableton.v3.control_surface.components.channel_strip import ChannelStripComponent
from ableton.v3.control_surface.controls import ButtonControl
from ableton.v3.control_surface.display import DisplaySpecification, view
from ableton.v3.live import action, liveobj_valid
from Launchkey_Mini_MK4 import (
    Elements,
    Launchkey_Mini_MK4,
    create_launchkey_specification,
    create_mappings,
    midi,
)
from Launchkey_MK4 import display
from Launchkey_MK4.colors import make_simple_color


class ShortcutElements(Elements):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, **kwargs)
        self.add_shifted_control(self.scene_launch_button)
        self.add_shifted_control(self.pad_function_button)


class ArmChannelStrip(ChannelStripComponent):
    arm_button = ButtonControl(
        color="Mixer.ArmOff",
        on_color="Mixer.ArmOn",
        disabled_color="DefaultButton.Disabled",
    )

    @arm_button.pressed
    def arm_button(self, _button):
        track = self.track
        if not liveobj_valid(track) or not track.can_be_armed:
            return

        should_arm = not track.arm
        if should_arm and self.song.exclusive_arm:
            for other_track in self.song.tracks:
                if other_track != track and other_track.can_be_armed and other_track.arm:
                    other_track.arm = False
        track.arm = should_arm
        if should_arm:
            action.select(track)

    def _update_arm_button(self):
        track = self.track
        can_arm = liveobj_valid(track) and track.can_be_armed
        self.arm_button.enabled = can_arm
        self.arm_button.is_on = can_arm and track.arm


class SessionArmMixer(MixerComponent):
    def set_arm_pad_row(self, pads):
        # Match the same (row, column) lookup used by Session clip launch.
        for column, strip in enumerate(self._channel_strips):
            pad = pads.get_button(0, column) if pads is not None else None
            strip.arm_button.set_control_element(pad)


def create_arm_mappings(control_surface):
    mappings = create_mappings(control_surface)
    mappings["Transport"]["metronome_button"] = "scene_launch_button_with_shift"
    shifted_play = mappings["Transport"].pop("play_pause_button")
    mappings["Clip_Actions"] = {"quantize_button": shifted_play}
    mappings["Undo_Redo"] = {"undo_button": "pad_function_button_with_shift"}
    mappings["Lower_Pad_Modes"]["record_arm"] = {
        "component": "Session_Arm_Mixer",
        "arm_pad_row": "lower_pads",
    }
    return mappings


def render_notification(state, text):
    if text == "mode:record_arm":
        return display.DisplayContent(
            temp=display.TargetContent(lines=("Function", "Record Arm"))
        )
    return display.render_notification(state, text)


def create_arm_root_view():
    root = display.display_specification.create_root_view()
    for child in root._views:
        if isinstance(child, view.NotificationView):
            child._render = render_notification
            break
    return root


class NotificationOverrides(SimpleNamespace):
    """Keep factory notifications other than the supplied overrides."""

    def __init__(self, factory, **overrides):
        super().__init__(**overrides)
        self._factory = factory

    def __getattr__(self, name):
        return getattr(self._factory, name)


def create_arm_display():
    stock = display.display_specification
    factory = stock.notifications
    notifications = NotificationOverrides(
        factory,
        UndoRedo=NotificationOverrides(
            factory.UndoRedo,
            undo=lambda description: f"Undo\n{description or 'Last edit'}",
            error_undo_no_action="Undo\nNothing to undo",
        ),
        Clip=NotificationOverrides(
            factory.Clip,
            quantize=lambda _clip_name, division: f"Quantize\n{division}",
        ),
        Transport=NotificationOverrides(
            factory.Transport,
            metronome=lambda enabled: f"Metronome\n{'On' if enabled else 'Off'}",
        ),
    )
    return DisplaySpecification(
        create_root_view=create_arm_root_view,
        protocol=stock.protocol,
        notifications=notifications,
    )


def create_instance(c_instance):
    specification = create_launchkey_specification(
        ShortcutElements, create_arm_mappings, midi.MINI_MK4_SYSEX_HEADER
    )
    specification.component_map["Session_Arm_Mixer"] = partial(
        SessionArmMixer,
        name="Session_Arm_Mixer",
        channel_strip_component_type=ArmChannelStrip,
    )
    specification.control_surface_skin.colors["LowerPadModes.RecordArm.On"] = (
        make_simple_color(53)
    )
    specification.display_specification = create_arm_display()
    return Launchkey_Mini_MK4(specification=specification, c_instance=c_instance)
