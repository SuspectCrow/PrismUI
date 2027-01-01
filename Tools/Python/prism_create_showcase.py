"""Creates the Prism showcase: /PrismUI/Showcase, every Prism element in one widget, and the map L_PrismShowcase that opens it.

Run: powershell -NoProfile -ExecutionPolicy Bypass -File Tools/Scripts/Run.ps1 -Python Plugins/PrismUI/Tools/Python/prism_create_showcase.py

It makes what is missing and leaves an asset that exists as it is, so changes made by hand stay; to have one made anew,
delete it in the editor first. Only the lists on WBP_PrismShowcase (its pages and themes) are written on every run.

The texts are plain ones, which Unreal never collects for translation: a game that uses the plugin must not find the
showcase's words in its own list.

The icons come from two packs of Kenney (CC0), Game Icons and Board Game Icons. To import them anew, put the pictures
named in ICONS, and the two licences, into Saved/ShowcaseIcons/ (Kenney uploaded both packs to
https://opengameart.org/content/game-icons and https://opengameart.org/content/board-game-icons): the white 2x pictures
of the first, the 128 px ones of the second.

It needs the engine plugins EditorToolset and UMGToolSet, which Prism UI itself does not.
"""

import json
import os
import shutil

import unreal

from editor_toolset.toolsets.object import ObjectTools

FOLDER = "/PrismUI/Showcase"
ICON_FOLDER = f"{FOLDER}/Icons"
THEME_FOLDER = f"{FOLDER}/Themes"
INPUT_FOLDER = f"{FOLDER}/Input"
MAP = f"{FOLDER}/L_PrismShowcase"
SOURCE = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "ShowcaseIcons")
LICENSES = ("GameIcons-License.txt", "BoardGameIcons-License.txt")

# The icon's name in the showcase's themes -> the pack's file name.
ICONS = {
    "Play": "right",
    "Next": "arrowRight",
    "Save": "save",
    "Settings": "gear",
    "Search": "zoom",
    "Delete": "trashcan",
    "Info": "information",
    "Warning": "warning",
    "Check": "checkmark",
    "Close": "cross",
    "Star": "star",
    "Heart": "suit_hearts",
    "Sword": "sword",
    "Shield": "shield",
    "Potion": "flask_full",
    "Bag": "pouch",
    "Lock": "lock_closed",
    "Flag": "flag_triangle",
}

# The plugin's themes, each with a child of its own here that adds the icons.
THEMES = ("UI_PrismThemeDark", "UI_PrismThemeLight", "UI_PrismThemeDarkColorBlind", "UI_PrismThemeLightColorBlind")

COLORS = (
    "Background", "Surface", "Surface.Elevated", "Surface.Hover", "Border", "Border.Strong", "Text.Primary", "Text.Secondary",
    "Text.Disabled", "Primary", "Primary.Hover", "Primary.Pressed", "On.Primary", "Secondary", "Secondary.Hover",
    "Secondary.Pressed", "On.Secondary", "Accent", "Success", "Warning", "Error", "Info", "Focus", "Overlay", "Shadow",
)
LARGE_TEXT_STYLES = ("Display.Large", "Heading.Large", "Heading.Medium", "Heading.Small")
TEXT_STYLES = ("Body.Large", "Body.Medium", "Body.Small", "Label.Large", "Label.Medium", "Label.Small", "Caption", "Code")
SPACINGS = ("1", "2", "3", "4", "5", "6", "8", "10", "12")
RADII = ("None", "Sm", "Md", "Lg", "Xl", "Full")
SHADOWS = ("Shadow.Sm", "Shadow.Md", "Shadow.Lg")
VARIANTS = ("Primary", "Secondary", "Outline", "Ghost", "Danger", "Tab")

# The bits of EPrismWidgetState.
STATES = {"Normal": 0, "Hovered": 1, "Pressed": 2, "Focused": 4, "Selected": 8, "Disabled": 16}
TEXTURES = "/PrismUI/Textures"
GAP = 16.0
CAPTION_GAP = 4.0
# A Prism Shape is rounded unless told otherwise.
SQUARE = {"Token": "None", "Radii": {"X": 0, "Y": 0, "Z": 0, "W": 0}}

LEFT = unreal.HorizontalAlignment.H_ALIGN_LEFT
MIDDLE = unreal.VerticalAlignment.V_ALIGN_CENTER
BOTTOM = unreal.VerticalAlignment.V_ALIGN_BOTTOM

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
umg = unreal.get_default_object(unreal.UMGToolSet)


def check(ok, message):
    if not ok:
        raise RuntimeError(f"[PrismShowcase] {message}")


def save(asset):
    check(unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False), f"Could not save {asset.get_path_name()}")


def find(path):
    return unreal.EditorAssetLibrary.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None


def get_or_make(folder, name, asset_class, factory, set_up):
    """The asset, made and set up when there is none."""
    asset = find(f"{folder}/{name}")
    if asset is None:
        asset = asset_tools.create_asset(name, folder, asset_class, factory)
        check(asset, f"Could not create {folder}/{name}")
        set_up(asset)
        save(asset)
        unreal.log(f"[PrismShowcase] Created {folder}/{name}")
    return asset


# Icons, themes and input

def import_icon(name, picture):
    path = f"{ICON_FOLDER}/T_PrismShowcase{name}"
    texture = find(path)
    if texture:
        return texture
    file_name = os.path.join(SOURCE, f"{picture}.png")
    check(os.path.isfile(file_name), f"No {file_name}: see the top of this script")
    task = unreal.AssetImportTask()
    for key, value in {"filename": file_name, "destination_path": ICON_FOLDER, "destination_name": f"T_PrismShowcase{name}",
                       "automated": True, "save": False}.items():
        task.set_editor_property(key, value)
    asset_tools.import_asset_tasks([task])
    texture = find(path)
    check(isinstance(texture, unreal.Texture2D), f"Import failed: {path}")
    # For the UI, with mips: an icon is drawn at a fifth of its size.
    texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    # Only the file's name: the plugin is public, and the folder on this computer is nobody's business.
    texture.get_editor_property("asset_import_data").scripted_add_filename(f"{picture}.png", 0, "")
    save(texture)
    return texture


def get_icons():
    icons = {name: import_icon(name, picture) for name, picture in ICONS.items()}
    plugins = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_plugins_dir())
    target = os.path.join(plugins, "PrismUI", "Content", "Showcase", "Icons")
    for name in LICENSES:
        source = os.path.join(SOURCE, name)
        if not os.path.isfile(os.path.join(target, name)):
            check(os.path.isfile(source), f"No {source}: see the top of this script")
            shutil.copyfile(source, os.path.join(target, name))
    return icons


def get_theme(base_name, icons):
    base = find(f"/PrismUI/Themes/{base_name}")
    check(base, f"No /PrismUI/Themes/{base_name}")

    def set_up(theme):
        theme.set_editor_property("display_name", unreal.Text(str(base.get_editor_property("display_name"))))
        theme.set_editor_property("parent", base)
        theme.set_editor_property("icons", icons)

    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.PrismTheme)
    return get_or_make(THEME_FOLDER, base_name.replace("UI_PrismTheme", "UI_PrismShowcase"), unreal.PrismTheme, factory, set_up)


def make_key(name):
    key = unreal.Key()
    key.set_editor_property("key_name", name)
    return key


def get_input():
    """The actions that turn the pages and the sample screen's four, and their keys."""
    def get_action(name, description):
        def set_up(action):
            action.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
            action.set_editor_property("action_description", unreal.Text(description))
        return get_or_make(INPUT_FOLDER, name, unreal.InputAction, unreal.InputAction_Factory(), set_up)

    previous_page = get_action("IA_PrismShowcasePreviousPage", "Previous page")
    next_page = get_action("IA_PrismShowcaseNextPage", "Next page")
    equip = get_action("IA_PrismShowcaseEquip", "Equip")
    drop = get_action("IA_PrismShowcaseDrop", "Drop")
    # For their key hints only: the Prism Menu component and the Prism Tile View listen for these keys themselves.
    menu = get_action("IA_PrismShowcaseMenu", "Menu")
    move = get_action("IA_PrismShowcaseMove", "Move")

    keys = ((previous_page, ("Q", "Gamepad_LeftShoulder")), (next_page, ("E", "Gamepad_RightShoulder")), (equip, ("F", "Gamepad_RightTrigger")),
            (drop, ("X", "Gamepad_LeftTrigger")), (menu, ("RightMouseButton", "Gamepad_FaceButton_Top")), (move, ("M", "Gamepad_FaceButton_Left")))
    wanted = [(action.get_name(), name) for action, names in keys for name in names]
    context = get_or_make(INPUT_FOLDER, "IMC_PrismShowcase", unreal.InputMappingContext, unreal.InputMappingContext_Factory(), lambda context: None)
    mappings = context.get_editor_property("default_key_mappings").get_editor_property("mappings")
    if [(each.get_editor_property("action").get_name(), str(each.get_editor_property("key").get_editor_property("key_name"))) for each in mappings] != wanted:
        context.unmap_all()
        for action, names in keys:
            for name in names:
                context.map_key(action, make_key(name))
        save(context)
        unreal.log(f"[PrismShowcase] Keys={len(wanted)}")
    return previous_page, next_page, context


# Widgets

def without_entries(values):
    """The same settings with every list empty."""
    if isinstance(values, dict):
        return {key: without_entries(value) for key, value in values.items()}
    return [] if isinstance(values, list) else values


def set_json(target, values):
    # A list that has entries already takes others only after it was emptied.
    ObjectTools.set_properties(target, json.dumps(without_entries(values)))
    check(ObjectTools.set_properties(target, json.dumps(values)), f"Could not set {list(values)} on {target.get_name()}")


def color(token, opacity=1.0):
    return {"Token": token, "Opacity": opacity}


def fill(token, opacity=1.0):
    return {"Type": "Solid", "Color": color(token, opacity)}


def line(token):
    return {"Alignment": "Inside", "Width": {"Token": "Border.Thin"}, "Paint": fill(token)}


def every_side(value):
    return {side: value for side in ("Left", "Top", "Right", "Bottom")}


def below(space):
    return {"padding": unreal.Margin(0, 0, 0, space)}


def share(value):
    return unreal.SlateChildSize(value, unreal.SlateSizeRule.FILL)


def stop(position, token):
    return {"Position": position, "Color": color(token)}


def reference(asset):
    check(asset, "An asset to refer to is missing")
    return {"refPath": asset.get_path_name()}


def brush(path, size):
    return {"ResourceObject": reference(find(path)), "ImageSize": {"X": size, "Y": size}}


def image(path, size, fit, token, opacity=1.0):
    """A fill with a picture or a UI material in it."""
    return {"Type": "Image", "Image": brush(path, size), "ImageFit": fit, "Color": color(token), "Opacity": opacity}


def make_struct(struct_class, **values):
    struct = struct_class()
    for key, value in values.items():
        struct.set_editor_property(key, value)
    return struct


def make_chord(name, ctrl=False):
    return make_struct(unreal.InputChord, key=make_key(name), ctrl=ctrl)


def make_item(name, icon, count=1, description="", new=False, damage=0, speed=0, weapon=False, stays_in_bag=False):
    return make_struct(unreal.PrismShowcaseItemData, name=unreal.Text(name), icon=icon, count=count, description=unreal.Text(description), new=new,
                       damage=damage, speed=speed, weapon=weapon, stays_in_bag=stays_in_bag)


def write(widget, **texts):
    """Sets texts of a widget, by their Python names. Returns the widget."""
    for key, value in texts.items():
        widget.set_editor_property(key, [unreal.Text(each) for each in value] if isinstance(value, list) else unreal.Text(value))
    return widget


def get_bar_look(*layers):
    """A Prism Layered Bar's look. layers: (name, kind, color token, other settings)."""
    return {"Thickness": {"Token": "None", "Value": 14}, "Layers": [
        {"Name": name, "Kind": kind, **more, "Look": {"CornerRadius": {"Token": "Radius.Full"}, "Fills": [
            fill(token)] + ([image(f"{TEXTURES}/T_PrismStripes", 16, "Tile", "Border.Strong")] if kind == "Cap" else [])}}
        for name, kind, token, more in layers]}


def get_health_look(token):
    return get_bar_look(("Health", "Fill", token, {}), ("Poison", "Attached", "Accent", {"Target": "Health", "Side": "Inward"}),
                        ("Healing", "Attached", "Text.Secondary", {"Target": "Health", "Side": "Outward"}), ("Hunger", "Cap", "Secondary.Pressed", {}))


def set_defaults(blueprint, **defaults):
    target = unreal.get_default_object(blueprint.generated_class())
    for key, value in defaults.items():
        target.set_editor_property(key, value)
    check(umg.call_method("CompileWidgetBlueprint", (blueprint,)), f"{blueprint.get_name()} does not compile")
    save(blueprint)


class Screen:
    """A Widget Blueprint while it is made."""

    def __init__(self, name, parent_class):
        self.blueprint = umg.call_method("CreateWidgetBlueprint", (FOLDER, name, parent_class))
        check(self.blueprint, f"Could not create {name}")
        self.count = 0

    def add(self, widget_class, parent=None, name=None, slot=None, **values):
        """Adds a widget. slot: properties of its slot. values: properties of the widget, by their C++ names."""
        if name is None:
            self.count += 1
            name = f"{widget_class.__name__.removeprefix('Prism')}_{self.count}"
        info = umg.call_method("AddWidget", (self.blueprint, widget_class, name, parent, -1))
        widget = info.get_editor_property("widget")
        check(widget, f"Could not add {name} to {self.blueprint.get_name()}")
        if values:
            set_json(widget, values)
        for key, value in (slot or {}).items():
            info.get_editor_property("slot").set_editor_property(key, value)
        return widget

    def text(self, parent, text, style="Body.Medium", token=None, slot=None, name=None):
        values = {"Typography": style}
        if token:
            values.update({"ColorMode": "Custom", "TextColor": color(token)})
        widget = self.add(unreal.PrismText, parent, name, slot, **values)
        widget.set_editor_property("text", unreal.Text(text))
        return widget

    def caption(self, parent, text, slot=None):
        return self.text(parent, text, "Caption", "Text.Secondary", slot)

    def note(self, parent, text, above=12.0, under=0.0):
        """A caption as wide as its card: a long one goes on below."""
        widget = self.caption(parent, text, {"padding": unreal.Margin(0, above, 0, under)})
        widget.set_editor_property("auto_wrap_text", True)
        return widget

    def button(self, parent, label, name, slot=None, enabled=True, **values):
        widget = self.add(unreal.PrismButton, parent, name, slot, **values)
        widget.set_editor_property("label_text", unreal.Text(label))
        widget.set_editor_property("is_enabled", enabled)
        return widget

    def card(self, parent, title, slot):
        """A panel with a title. Returns the column its content goes in."""
        panel = self.add(unreal.PrismShape, parent, slot=slot, ContentPaddingTokens=every_side("Spacing.4"), Appearance={
            "Fills": [fill("Surface")], "CornerRadius": {"Token": "Radius.Lg"}, "Strokes": [line("Border")]})
        column = self.add(unreal.VerticalBox, panel)
        # It goes on below: at 150% text a long title is wider than a narrow card.
        self.text(column, title, "Label.Large", slot=below(GAP)).set_editor_property("auto_wrap_text", True)
        return column

    def cards(self, parent, *titles):
        """A row of cards that share its width. titles: (title, share). Returns their columns."""
        row = self.add(unreal.HorizontalBox, parent, slot=below(GAP))
        return [self.card(row, title, {"size": share(part), "padding": unreal.Margin(GAP if index else 0, 0, 0, 0)})
                for index, (title, part) in enumerate(titles)]

    def examples(self, parent, gap=GAP):
        """A line of examples that goes on below when it gets too long, as it does with large text."""
        return self.add(unreal.WrapBox, parent, InnerSlotPadding={"X": gap, "Y": 12.0})

    def example(self, parent, caption):
        """A place for one example, with the setting that makes it written below."""
        column = self.add(unreal.VerticalBox, parent, slot={"vertical_alignment": BOTTOM})
        place = self.add(unreal.VerticalBox, column)
        self.caption(column, caption, {"padding": unreal.Margin(0, CAPTION_GAP, 0, 0)})
        return place

    def find_part(self, name):
        """A widget of the ready layout that a new Blueprint of a Prism widget starts with."""
        part = unreal.find_object(None, f"{self.blueprint.get_path_name()}:WidgetTree.{name}")
        check(part, f"{self.blueprint.get_name()} has no {name}")
        return part

    def put(self, host, place, widget_class, name, **values):
        """Fills a named slot of a widget."""
        info = umg.call_method("SetNamedSlotContent", (self.blueprint, host, place, widget_class, name))
        widget = info.get_editor_property("widget")
        check(widget, f"Could not put {name} in {host.get_name()}")
        if values:
            set_json(widget, values)
        return widget

    def icon(self, parent, icon, size, token="Text.Primary", slot=None):
        slot = slot or {"horizontal_alignment": LEFT} if not isinstance(parent, unreal.PrismShape) else slot
        if isinstance(parent, unreal.WrapBox):
            slot = None
        return self.add(unreal.PrismIcon, parent, slot=slot, Icon=icon, Size={"Token": size}, bUseContentColor=False, Color=color(token))

    def grid(self, parent, columns):
        return self.add(unreal.GridPanel, parent, ColumnFill=[1.0] * columns)

    def cell(self, grid, index, columns, caption):
        """A place for one example in a grid, with its caption. All columns are as wide."""
        column = self.add(unreal.VerticalBox, grid, slot={"row": index // columns, "column": index % columns,
                                                         "padding": unreal.Margin(GAP * (index % columns) / columns, 20 if index >= columns else 0,
                                                                                  GAP * (columns - 1 - index % columns) / columns, 0)})
        place = self.add(unreal.VerticalBox, column)
        self.caption(column, caption, {"padding": unreal.Margin(0, 8, 0, 0)})
        return place

    def box(self, parent, height, slot=None):
        return self.add(unreal.SizeBox, parent, slot=slot, HeightOverride=height, bOverride_HeightOverride=True)

    def tabs(self, parent, name, labels, slot=None):
        bar = self.add(unreal.PrismTabBar, parent, name, slot)
        for label in labels:
            self.button(bar, label, f"{name}{label}", Variant="Tab")
        return bar

    def list(self, parent, widget_class, name, entry, **values):
        # Fading: a strip would need the color of the card behind it.
        widget = self.add(widget_class, parent, name, Look={"EdgeEffect": "Fade"}, **values)
        widget.set_editor_property("entry_widget_class", entry)
        return widget

    def finish(self, **defaults):
        """Compiles and saves. defaults: the class's own settings."""
        check(umg.call_method("CompileWidgetBlueprint", (self.blueprint,)), f"{self.blueprint.get_name()} does not compile")
        set_defaults(self.blueprint, **defaults)
        unreal.log(f"[PrismShowcase] Created {self.blueprint.get_path_name()}")
        return self.blueprint


def make_foundations(name):
    screen = Screen(name, unreal.PrismShowcasePage)
    page = screen.add(unreal.VerticalBox, name="Cards")
    left = {"horizontal_alignment": LEFT}

    colors, = screen.cards(page, ("Colors", 1))
    swatches = screen.examples(colors, 12.0)
    for token in COLORS:
        screen.add(unreal.PrismShape, screen.example(swatches, token),
                   Size={"bOverrideMinWidth": True, "MinWidth": 114, "bOverrideHeight": True, "Height": 40},
                   Appearance={"Fills": [fill(token)], "CornerRadius": {"Token": "Radius.Md"}, "Strokes": [line("Border")]})

    row = screen.add(unreal.HorizontalBox, page, slot=below(GAP))
    styles = screen.examples(screen.card(row, "Text styles", {"size": share(1.25)}), 48.0)
    for names, gap in ((LARGE_TEXT_STYLES, 12.0), (TEXT_STYLES, 8.0)):
        column = screen.add(unreal.VerticalBox, styles)
        for style in names:
            screen.text(column, style, style, slot=below(gap))

    column = screen.add(unreal.VerticalBox, row, slot={"size": share(1.0), "padding": unreal.Margin(GAP, 0, 0, 0)})
    spacings = screen.examples(screen.card(column, "Spacing", below(GAP)))
    for step in SPACINGS:
        # As wide as the theme's number: the bar is nothing but its own padding.
        bar = screen.add(unreal.PrismShape, screen.example(spacings, step), slot=left, ContentPaddingTokens={"Left": f"Spacing.{step}"},
                         Appearance={"Fills": [fill("Primary")], "CornerRadius": {"Token": "None", "Radii": {"X": 2, "Y": 2, "Z": 2, "W": 2}}})
        screen.add(unreal.Spacer, bar, Size={"X": 0, "Y": 24})
    radii = screen.examples(screen.card(column, "Corner radius", below(GAP)))
    for step in RADII:
        screen.add(unreal.PrismShape, screen.example(radii, step), slot=left,
                   Size={"bOverrideWidth": True, "Width": 56, "bOverrideHeight": True, "Height": 40},
                   Appearance={"Fills": [fill("Secondary")], "CornerRadius": {"Token": f"Radius.{step}"}, "Strokes": [line("Border.Strong")]})
    shadows = screen.examples(screen.card(column, "Shadows", {"size": share(1.0)}), 24.0)
    for token in SHADOWS:
        screen.add(unreal.PrismShape, screen.example(shadows, token), slot=left,
                   Size={"bOverrideWidth": True, "Width": 104, "bOverrideHeight": True, "Height": 44},
                   Appearance={"Fills": [fill("Surface.Elevated")], "CornerRadius": {"Token": "Radius.Md"}, "ShadowPreset": token})
    return screen.finish()


def make_shapes(name):
    screen = Screen(name, unreal.PrismShowcasePage)
    page = screen.add(unreal.VerticalBox, name="Cards")

    shapes, = screen.cards(page, ("Prism Shape", 1))
    grid = screen.grid(shapes, 4)
    size = {"bOverrideHeight": True, "Height": 96}
    large = {"Token": "Radius.Lg"}
    two_colors = [stop(0, "Primary"), stop(1, "Accent")]
    stripes = image(f"{TEXTURES}/T_PrismStripes", 32, "Tile", "Secondary.Hover")
    grain = image("/PrismUI/Materials/MI_PrismNoise_Grain", 128, "Tile", "On.Primary", 0.18)
    for index, (caption, look) in enumerate((
        ("Solid fill", {"Fills": [fill("Primary")]}),
        ("Linear gradient", {"Fills": [{"Type": "LinearGradient", "Angle": 120, "Stops": two_colors}]}),
        ("Radial gradient", {"Fills": [{"Type": "RadialGradient", "Stops": [stop(0, "Primary.Hover"), stop(0.45, "Primary.Pressed"), stop(1, "Secondary")]}]}),
        ("An image in tiles", {"Fills": [fill("Secondary"), stripes]}),
        ("Two strokes", {"Fills": [fill("Surface.Elevated")], "Strokes": [
            {"Alignment": "Inside", "Width": {"Token": "Border.Thick"}, "Paint": fill("Primary")},
            {"Alignment": "Outside", "Width": {"Token": "Border.Thick"}, "Paint": fill("Accent")}]}),
        ("A radius for each corner", {"Fills": [fill("Primary")], "CornerRadius": {"Token": "None", "Radii": {"X": 32, "Y": 4, "Z": 32, "W": 4}}}),
        ("Corner Shape: Cut", {"Fills": [fill("Primary")], "CornerShape": "Cut", "CornerRadius": {"Token": "None", "Radii": {"X": 18, "Y": 0, "Z": 18, "W": 0}}}),
        ("Corner Shape: Smooth", {"Fills": [fill("Primary")], "CornerShape": "Smooth", "CornerRadius": {"Token": "None", "Radii": {"X": 30, "Y": 30, "Z": 30, "W": 30}}}),
        ("Shadow Preset: Shadow.Lg", {"Fills": [fill("Surface.Elevated")], "ShadowPreset": "Shadow.Lg"}),
        ("Inner shadow", {"Fills": [fill("Secondary")], "Shadows": [{"Type": "Inner", "Offset": {"X": 0, "Y": 6}, "Blur": 16, "Color": color("Shadow")}]}),
        ("Noise over a color", {"Fills": [fill("Primary.Pressed"), grain]}),
    )):
        screen.add(unreal.PrismShape, screen.cell(grid, index, 4, caption), Size=size, Appearance={"CornerRadius": large, **look})
    # The glass needs something behind it to blur.
    ground = screen.add(unreal.PrismShape, screen.cell(grid, 11, 4, "Background Blur"), Size=size, ContentPaddingTokens=every_side("Spacing.5"), Appearance={
        "CornerRadius": large, "Fills": [{"Type": "LinearGradient", "Angle": 90, "Stops": two_colors}, image(f"{TEXTURES}/T_PrismStripes", 32, "Tile", "On.Primary")]})
    screen.add(unreal.PrismShape, ground, Appearance={"Fills": [fill("Surface", 0.35)], "CornerRadius": {"Token": "Radius.Md"}, "BackgroundBlur": 8})

    states, = screen.cards(page, ("Prism State Shape: one look, changed by its state", 1))
    grid = screen.grid(states, len(STATES))
    for index, state in enumerate(STATES):
        screen.add(unreal.PrismStateShape, screen.cell(grid, index, len(STATES), state), f"State{state}",
                   Size={"bOverrideHeight": True, "Height": 56}, Look={
            "Normal": {"Shape": {"Fills": [fill("Surface.Elevated")], "CornerRadius": {"Token": "Radius.Md"}, "Strokes": [line("Border")]}},
            "Hovered": {"bOverrideFills": True, "Fills": [fill("Surface.Hover")]},
            "Pressed": {"bOverrideFills": True, "Fills": [fill("Secondary.Pressed")], "bOverrideScale": True, "Scale": 0.96},
            "Focused": {"AddedStrokes": [{"Alignment": "Outside", "Width": {"Token": "Border.Thick"}, "Paint": fill("Focus")}]},
            "Selected": {"bOverrideFills": True, "Fills": [fill("Primary", 0.3)], "bOverrideStrokes": True, "Strokes": [line("Primary")]},
            "Disabled": {"bOverrideOpacity": True, "Opacity": 0.4}})
    return screen.finish(shape_states={f"State{state}": bit for state, bit in STATES.items() if bit})


def get_text_material():
    """Letters drawn with a picture: the plugin's stripes."""
    def set_up(material):
        library = unreal.MaterialEditingLibrary
        library.set_material_instance_parent(material, find("/PrismUI/Materials/M_PrismTextImage"))
        library.set_material_instance_texture_parameter_value(material, "Image", find(f"{TEXTURES}/T_PrismStripes"))
        for name, value in (("Mode", 1), ("Tile Width", 10), ("Tile Height", 10)):
            library.set_material_instance_scalar_parameter_value(material, name, value)
        library.update_material_instance(material)
    return get_or_make(FOLDER, "MI_PrismShowcaseText", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew(), set_up)


def make_text(name):
    screen = Screen(name, unreal.PrismShowcasePage)
    page = screen.add(unreal.VerticalBox, name="Cards")

    def shadow(x, y, blur, token):
        return {"Type": "Drop", "Offset": {"X": x, "Y": y}, "Blur": blur, "Color": color(token)}

    texts, = screen.cards(page, ("Prism Text", 1))
    grid = screen.grid(texts, 3)
    for index, (caption, values) in enumerate((
        ("Typography: Heading.Large", {}),
        ("A soft shadow", {"Effects": {"Shadows": [shadow(0, 4, 12, "Primary")]}}),
        ("A hard shadow", {"Effects": {"Shadows": [shadow(3, 3, 0, "Accent")]}}),
        ("Color Mode: Gradient", {"ColorMode": "Gradient", "TextGradient": {"Angle": 90, "Stops": [stop(0, "Primary.Hover"), stop(1, "Accent")]}}),
        ("Two shadows", {"Effects": {"Shadows": [shadow(2, 2, 0, "Primary.Pressed"), shadow(0, 0, 16, "Primary.Hover")]}}),
        ("Material: a picture on the letters", {"ColorMode": "Custom", "TextColor": color("Warning"), "Effects": {
            # The stripes leave gaps, which a shadow right under the letters fills.
            "Material": reference(get_text_material()), "Shadows": [shadow(0, 0, 0, "Error")]}}),
    )):
        # Left: a gradient goes over the text's whole box.
        text = screen.text(screen.cell(grid, index, 3, caption), "Lanterns", "Heading.Large", slot={"horizontal_alignment": LEFT})
        set_json(text, values) if values else None

    rich, icons = screen.cards(page, ("Prism Rich Text", 1.1), ("Prism Icon", 1))
    text = screen.add(unreal.PrismRichText, rich, Typography="Body.Large", AutoWrapText=True)
    text.set_editor_property("text", unreal.Text(
        "<Heading.Small>A heading from the theme</>\n"
        "Hold <b>Shift</b> to run. Oil costs <c color=\"Warning\">250 coins</>, and the shop <i>closes at night</i>. "
        "<icon id=\"Heart\" color=\"Error\"/> restores health. Read <a id=\"lanterns\">how lanterns work</a>."
        .replace("</b>", "</>").replace("</i>", "</>").replace("</a>", "</>")))
    screen.note(rich, "Its tags: a text style's name, b, i, c, icon, a", GAP)

    sizes = screen.examples(icons, 28.0)
    for token in ("Icon.Sm", "Icon.Md", "Icon.Lg", "Icon.Xl"):
        screen.icon(screen.example(sizes, token), "Sword", token)
    colors = screen.add(unreal.WrapBox, icons, slot={"padding": unreal.Margin(0, GAP, 0, GAP)}, InnerSlotPadding={"X": 28, "Y": 12})
    for token in ("Text.Primary", "Success", "Warning", "Error"):
        screen.icon(screen.example(colors, token), "Shield", "Icon.Lg", token)
    everything = screen.examples(icons, 20.0)
    for icon in ICONS:
        screen.icon(everything, icon, "Icon.Lg", "Text.Secondary")
    screen.note(icons, "The icons of the showcase's themes")
    return screen.finish()


def get_map_button_style():
    """The theme's secondary button with corners of its own."""
    path = f"{FOLDER}/UI_PrismShowcaseMapButton"
    style = find(path)
    if style is None:
        style = unreal.EditorAssetLibrary.duplicate_asset("/PrismUI/Styles/UI_PrismButtonSecondary", path)
        check(style, f"Could not create {path}")
        # No padding: the Blueprint pads its row itself, so that the fill reaches the button's edges.
        set_json(style, {"bSetSize": True, "Padding": every_side(0), "PaddingTokens": every_side("None"),
                         "MinHeight": {"Token": "None", "Value": 56}, "MinWidth": 240, "IconSize": {"Token": "Icon.Lg"}})
        set_json(style, {"Look": {"Normal": {"Shape": {"CornerRadius": {"Token": "None", "Radii": {"X": 4, "Y": 20, "Z": 4, "W": 20}}}}}})
        save(style)
    return style


def make_map_button(name):
    """A button with a layout and corners of its own, for its loading fill to follow."""
    # A new Blueprint of a Prism Button starts with the button's own layout.
    screen = Screen(name, unreal.PrismButton)

    def get_slot(part):
        widget = unreal.find_object(None, f"{screen.blueprint.get_path_name()}:WidgetTree.{part}")
        check(widget, f"{name} has no {part}")
        return widget.get_editor_property("slot")

    row = get_slot("Row")
    row.set_editor_property("horizontal_alignment", LEFT)
    row.set_editor_property("padding", unreal.Margin(16, 0, 16, 0))
    get_slot("LeadingIcon").set_editor_property("padding", unreal.Margin(0, 0, 12, 0))
    return screen.finish(
prism_style=get_map_button_style(), busy_mode=unreal.PrismButtonBusyMode.FILL,
                         label_text=unreal.Text("Loading the map"), leading_icon_name="Flag", loading_progress=0.6)


def make_buttons(name):
    map_button = find(f"{FOLDER}/WBP_PrismShowcaseMapButton") or make_map_button("WBP_PrismShowcaseMapButton")
    screen = Screen(name, unreal.PrismShowcasePage)
    page = screen.add(unreal.VerticalBox, name="Cards")
    left = {"horizontal_alignment": LEFT}

    variants, = screen.cards(page, ("Prism Button: six variants", 1))
    states = ("Normal", "Selected", "Disabled")
    grid = screen.add(unreal.GridPanel, variants, ColumnFill=[0.0] + [1.0] * len(VARIANTS))

    def cell(row, column):
        return {"row": row, "column": column, "horizontal_alignment": LEFT, "vertical_alignment": MIDDLE,
                "padding": unreal.Margin(0, GAP / 2, 24, GAP / 2)}

    for column, variant in enumerate(VARIANTS, 1):
        screen.caption(grid, variant, cell(0, column))
    for row, state in enumerate(states, 1):
        screen.caption(grid, state, cell(row, 0))
        for column, variant in enumerate(VARIANTS, 1):
            screen.button(grid, "Play", f"{state}{variant}", cell(row, column), enabled=state != "Disabled", Variant=variant)

    sizes, icons, loading = screen.cards(page, ("Three sizes", 1), ("Icons", 1), ("Loading", 1))
    row = screen.examples(sizes)
    for size in ("Small", "Medium", "Large"):
        screen.button(screen.example(row, size), "Play", f"Size{size}", left, ControlSize=size)
    row = screen.examples(icons)
    screen.button(screen.example(row, "Leading Icon"), "Play", "IconLeading", left, LeadingIconName="Play")
    screen.button(screen.example(row, "Trailing Icon"), "Next", "IconTrailing", left, Variant="Secondary", TrailingIconName="Next")
    screen.button(screen.example(row, "No Label Text"), "", "IconOnly", left, Variant="Outline", LeadingIconName="Settings")
    row = screen.examples(loading)
    screen.button(screen.example(row, "Busy Mode: Replace"), "Continue", "BusyReplace", left)
    screen.button(screen.example(row, "Beside"), "Saving", "BusyBeside", left, Variant="Secondary", BusyMode="Beside")
    screen.button(screen.example(row, "Fill"), "Loading", "BusyFill", left, Variant="Secondary", BusyMode="Fill", LoadingProgress=0.6)

    hold, fills = screen.cards(page, ("Hold to click", 1), ("Prism Loading Fill", 2))
    screen.button(screen.example(screen.examples(hold), "Requires Hold"), "Hold to delete", "Hold", left, Variant="Danger", bRequiresHold=True)
    screen.add(map_button.generated_class(), screen.example(screen.examples(fills), "In a button Blueprint of your own"), "OwnFill", left)
    return screen.finish(selected_controls=[f"Selected{variant}" for variant in VARIANTS],
                         loading_controls=["BusyReplace", "BusyBeside", "BusyFill", "OwnFill"])


def make_inputs(name):
    screen = Screen(name, unreal.PrismShowcasePage)
    columns = screen.add(unreal.HorizontalBox, name="Cards")
    first, second, third = [screen.add(unreal.VerticalBox, columns, slot={"size": share(1.0), "padding": unreal.Margin(GAP if index else 0, 0, 0, 0)})
                            for index in range(3)]

    def card(column, title):
        return screen.card(column, title, below(GAP))

    def stacked(parent, caption):
        """An example as wide as its card."""
        place = screen.add(unreal.VerticalBox, parent)
        screen.caption(parent, caption, {"padding": unreal.Margin(0, CAPTION_GAP, 0, 12)})
        return place

    fields = card(first, "Prism Text Input")
    write(screen.add(unreal.PrismTextInput, stacked(fields, "Hint Text")), hint_text="Player name")
    write(screen.add(unreal.PrismTextInput, stacked(fields, "Leading Icon and Show Clear Button"), bShowClearButton=True,
                     LeadingIcon=brush(f"{ICON_FOLDER}/T_PrismShowcaseSearch", 20)), text="lantern")
    write(screen.add(unreal.PrismTextInput, stacked(fields, "Has Error"), bHasError=True), text="Al", error_message="Use at least three letters")
    boxes = screen.examples(card(first, "Prism Check Box"), 24.0)
    for label, enabled in (("Subtitles", True), ("Show hints", True), ("Disabled", False)):
        write(screen.add(unreal.PrismCheckBox, boxes, label.replace(" ", "")), label_text=label).set_editor_property("is_enabled", enabled)
    switches = screen.examples(card(first, "Prism Switch"), 24.0)
    for label in ("Vibration", "Invert Y"):
        write(screen.add(unreal.PrismSwitch, switches, label.replace(" ", "")), label_text=label)

    group = screen.add(unreal.PrismRadioGroup, card(second, "Prism Radio Group and Radio Button"), "Difficulty",
                       bSelectionRequired=True, DefaultSelectedIndex=1, Orientation="Orient_Vertical")
    for label in ("Easy", "Normal", "Hard"):
        write(screen.add(unreal.PrismRadioButton, group, slot=below(8)), label_text=label)
    sliders = card(second, "Prism Slider")
    for caption, value, look in (("Value Position: Right", 0.7, {}), ("Show Changed: not its Default Value", 0.35, {"bShowChanged": True, "ChangedFill": {"Fills": [fill("Warning")]}})):
        write(screen.add(unreal.PrismSlider, stacked(sliders, caption), Value=value, DefaultValue=0.7, ValueMultiplier=100, ValueDecimals=0,
                         Look={"ValuePosition": "Right", **look}), value_format="{Value}%")
    marks = screen.examples(card(second, "Prism Indicator"), 28.0)
    kinds = ("Check", "Radio", "Switch", "Chevron")
    for kind in kinds:
        screen.add(unreal.PrismIndicator, screen.example(marks, kind), f"Mark{kind}", {"horizontal_alignment": LEFT}, Kind=kind)

    selects = card(third, "Prism Select")
    write(screen.add(unreal.PrismSelect, stacked(selects, "One of a few"), DefaultSelectedIndex=2), default_options=["Low", "Medium", "High", "Ultra"])
    write(screen.add(unreal.PrismSelect, stacked(selects, "Multi Select and Searchable"), bMultiSelect=True, bSearchable=True),
          placeholder="Choose languages", search_hint="Search", default_options=["English", "German", "French", "Spanish", "Japanese", "Turkish"])
    write(screen.add(unreal.PrismStepper, stacked(card(third, "Prism Stepper"), "Arrows, and a dot for each option"), DefaultSelectedIndex=1),
          default_options=["Low", "Medium", "High", "Ultra"])
    numbers = card(third, "Prism Number Box")
    write(screen.add(unreal.PrismNumberBox, stacked(numbers, "Hold a button, or click the number and type"), "Amount", Value=12, MinValue=1, MaxValue=360,
                     StyleName="NumberBox.Default"), value_format="{Value} potions")
    write(screen.add(unreal.PrismNumberBox, stacked(numbers, "Two Decimals, no Show Buttons"), "Sensitivity", Value=0.5, MinValue=0.05, MaxValue=5, StepSize=0.05,
                     LargeStep=0.5, Decimals=2, bShowButtons=False, StyleName="NumberBox.Default"), value_format="{Value}x")
    selector = screen.add(unreal.PrismKeySelector, screen.example(card(third, "Prism Key Selector"), "Press it, then the new key"), slot={"horizontal_alignment": LEFT})
    selector.set_editor_property("selected_key", make_chord("SpaceBar"))
    return screen.finish(checked_controls=["Subtitles", "Vibration"], shape_states={f"Mark{kind}": STATES["Selected"] for kind in kinds})


def get_entry_style(name, base, size, look):
    """The design of the lists' rows or tiles: a built-in button style with a size and looks of its own."""
    path = f"{FOLDER}/{name}"
    style = find(path)
    if style is None:
        style = unreal.EditorAssetLibrary.duplicate_asset(f"/PrismUI/Styles/{base}", path)
        check(style, f"Could not create {path}")
        set_json(style, {"bSetSize": True, **size})
        if look:
            set_json(style, {"Look": look})
        save(style)
    return style


def start_entry(name):
    """A row or a tile with a Prism Button's ready layout, which only a Blueprint made straight from Prism Button starts with."""
    screen = Screen(name, unreal.PrismButton)
    unreal.BlueprintEditorLibrary.reparent_blueprint(screen.blueprint, unreal.PrismShowcaseItemEntry)
    return screen


def make_row(name):
    """A row of a list: the item's name, and how many at its end."""
    screen = start_entry(name)
    row = screen.find_part("Row").get_editor_property("slot")
    row.set_editor_property("horizontal_alignment", LEFT)
    row.set_editor_property("padding", unreal.Margin(12, 0, 0, 0))
    screen.text(screen.find_part("Content"), "x1", "Body.Medium", "Text.Secondary", {
        "horizontal_alignment": unreal.HorizontalAlignment.H_ALIGN_RIGHT, "vertical_alignment": MIDDLE, "padding": unreal.Margin(0, 0, 12, 0)}, "CountText")
    style = get_entry_style("UI_PrismShowcaseRow", "UI_PrismButtonGhost", {
        "Padding": every_side(0), "PaddingTokens": every_side("None"), "MinHeight": {"Token": "None", "Value": 36}, "MinWidth": 0}, None)
    return screen.finish(prism_style=style)


def make_tile(name):
    """A tile of a grid: the item's icon, how many in a corner, and a dot while it is new."""
    screen = start_entry(name)
    corner = {"horizontal_alignment": unreal.HorizontalAlignment.H_ALIGN_RIGHT, "vertical_alignment": unreal.VerticalAlignment.V_ALIGN_TOP,
              "padding": unreal.Margin(0, 6, 6, 0)}
    content = screen.find_part("Content")
    screen.add(unreal.PrismBadge, content, "CountBadge", corner)
    screen.add(unreal.PrismBadge, content, "NewBadge", corner, bShowAsDot=True)
    style = get_entry_style("UI_PrismShowcaseTile", "UI_PrismButtonGhost", {
        "Padding": every_side(0), "PaddingTokens": every_side("None"), "MinHeight": {"Token": "None", "Value": 0}, "MinWidth": 0, "IconSize": {"Token": "Icon.Lg"}}, {
        # The border is for a light theme, where a tile and the card under it are both white.
        "Normal": {"Shape": {"Fills": [fill("Surface.Elevated")], "Strokes": [line("Border")]}},
        "Selected": {"bOverrideStrokes": True, "Strokes": [line("Primary")]}})
    return screen.finish(prism_style=style, show_name=False, show_icon=True, label_text=unreal.Text(""))


def make_stack_screen(name):
    """A screen for the stack on the page of lists."""
    screen = Screen(name, unreal.PrismShowcaseScreen)
    panel = screen.add(unreal.PrismShape, name="Panel", ContentPaddingTokens=every_side("Spacing.3"), Appearance={
        "Fills": [fill("Surface.Elevated")], "CornerRadius": {"Token": "Radius.Md"}, "Strokes": [line("Border")]})
    # In one line, so the arrow keys find the buttons from the card beside this one.
    row = screen.examples(panel, 8.0)
    screen.text(row, "Screen", "Label.Large", slot={"vertical_alignment": MIDDLE, "padding": unreal.Margin(0, 0, 4, 0)}, name="Title")
    screen.button(row, "Open another", "NextButton", Variant="Secondary", ControlSize="Small")
    screen.button(row, "Go back", "BackButton", Variant="Outline", ControlSize="Small")
    return screen.finish()


def get_entries():
    """The classes of the lists' rows and tiles."""
    return [(find(f"{FOLDER}/{name}") or make(name)).generated_class()
            for name, make in (("WBP_PrismShowcaseRow", make_row), ("WBP_PrismShowcaseTile", make_tile))]


def make_lists(name):
    row_class, tile_class = get_entries()
    stack_screen = find(f"{FOLDER}/WBP_PrismShowcaseScreen") or make_stack_screen("WBP_PrismShowcaseScreen")
    screen = Screen(name, unreal.PrismShowcaseListsPage)
    page = screen.add(unreal.VerticalBox, name="Cards")

    tabs, = screen.cards(page, ("Prism Tab Bar", 1))
    screen.tabs(tabs, "Tabs", ("Graphics", "Audio", "Controls", "Language"))
    switcher = screen.add(unreal.WidgetSwitcher, tabs, "TabPages", {"padding": unreal.Margin(0, 12, 0, 0)})
    for topic in ("Graphics", "Audio", "Controls", "Language"):
        screen.caption(switcher, f"The {topic.lower()} page of a Widget Switcher: the tabs turn its pages")

    lists, tiles, scroll = screen.cards(page, ("Prism List View", 1), ("Prism Tile View", 1), ("Prism Scroll Box", 1))
    screen.list(screen.box(lists, 172), unreal.PrismListView, "ItemList", row_class)
    screen.note(lists, "Rows are made only for what is visible")
    screen.list(screen.box(tiles, 172), unreal.PrismTileView, "ItemTiles", tile_class, EntryWidth=80, EntryHeight=80, TileAlignment="EvenlyWide",
                HorizontalEntrySpacing=8, VerticalEntrySpacing=8)
    screen.note(tiles, "The same for a grid")
    box = screen.add(unreal.PrismScrollBox, screen.box(scroll, 172), Look={"EdgeEffect": "Fade"})
    for paragraph in ("The lantern burns for ten minutes on a full tank. Below a quarter it flickers, and creatures that fear light come closer.",
                      "Oil is sold in the shop and found in barrels. A full tank needs three bottles.",
                      "Rain puts out a lantern without a glass. The smith sells one, and old houses have some left.",
                      "At night the shop is closed. A bell beside its door wakes the keeper, who then asks for twice the price."):
        screen.text(box, paragraph, "Body.Medium", "Text.Secondary", below(12)).set_editor_property("auto_wrap_text", True)
    screen.note(scroll, "Its edges show where more is")

    sections, reveal, stack = screen.cards(page, ("Prism Section", 1), ("Prism Reveal", 1), ("Prism Screen Stack", 1))
    for title, description, is_open, setting in (("Display", "Brightness, contrast and window mode", True, "V-Sync"), ("Advanced", "", False, "Show frame rate")):
        section = write(screen.add(unreal.PrismSection, sections, slot=below(8), bCollapsible=True, bExpanded=is_open), title=title, description=description)
        write(screen.put(section, "Content", unreal.PrismSwitch, f"{title}Switch"), label_text=setting)
    screen.note(sections, "Collapsible: one is open, one closed", 0)
    screen.button(reveal, "Hide details", "DetailsButton", below(12), Variant="Secondary", ControlSize="Small")
    details = screen.add(unreal.PrismReveal, reveal, "Details")
    note = screen.add(unreal.PrismShape, details, ContentPaddingTokens=every_side("Spacing.3"), Appearance={
        "Fills": [fill("Surface.Elevated")], "CornerRadius": {"Token": "Radius.Md"}, "Strokes": [line("Border")]})
    screen.text(note, "It opens to the height of what it holds, and what is below moves along.", "Body.Medium", "Text.Secondary").set_editor_property("auto_wrap_text", True)
    screen.note(reveal, "This line is below it")
    screen.add(unreal.PrismScreenStack, screen.box(stack, 120), "Screens")
    screen.note(stack, "A new screen comes over the last one. Back returns")
    return screen.finish(tab_switchers={"Tabs": "TabPages"}, checked_controls=["DisplaySwitch"], screen_class=stack_screen.generated_class(), items=[
        make_item(title, icon, count) for title, icon, count in (
            ("Old sword", "Sword", 1), ("Lamp oil", "Potion", 12), ("Round shield", "Shield", 1), ("Iron lock", "Lock", 3), ("Red potion", "Heart", 5),
            ("Camp flag", "Flag", 2), ("Leather bag", "Bag", 1), ("Star map", "Star", 1), ("Night oil", "Potion", 4), ("Short sword", "Sword", 2))])


def make_status(name):
    screen = Screen(name, unreal.PrismShowcasePage)
    page = screen.add(unreal.VerticalBox, name="Cards")
    left = {"horizontal_alignment": LEFT}

    bars, = screen.cards(page, ("Prism Progress Bar", 1))
    row = screen.add(unreal.HorizontalBox, bars)
    for caption, values in (("Percent: 0.6", {"Percent": 0.6}), ("Percent and Buffer Percent", {"Percent": 0.4, "BufferPercent": 0.75}),
                            ("Segments: 5", {"Percent": 0.6, "Segments": 5}), ("Indeterminate", {"bIndeterminate": True})):
        column = screen.add(unreal.VerticalBox, row, slot={"size": share(1.0), "vertical_alignment": BOTTOM, "padding": unreal.Margin(0, 0, 24, 0)})
        screen.add(unreal.PrismProgressBar, column, **values)
        screen.caption(column, caption, {"padding": unreal.Margin(0, 8, 0, 0)})
    screen.add(unreal.PrismProgressBar, screen.example(row, "Shape: Ring"), slot=left, Shape="Ring", Percent=0.68)

    layered, spinners = screen.cards(page, ("Prism Layered Bar", 1), ("Prism Spinner", 1))
    screen.add(unreal.PrismLayeredBar, layered, Look=get_health_look("Success"), Values={"Health": 62, "Poison": 12, "Healing": 14, "Hunger": 16})
    screen.note(layered, "Health, what poison will take and healing will add, and a maximum that hunger lowered", 8, GAP)
    screen.add(unreal.PrismLayeredBar, layered, Values={"Value": 45})
    screen.note(layered, "As it is: one layer", 8)
    row = screen.examples(spinners, 28.0)
    line_look = {"Thickness": {"Token": "None", "Value": 3}, "bRoundCaps": True}
    for caption, look in (("Ring", {"Kind": "Ring", "Size": {"Token": "None", "Value": 32}}),
                          ("Rectangle", {"Kind": "Outline", "Size": {"Token": "None", "Value": 32}, "Height": {"Token": "None", "Value": 32}, "CornerRadius": {"Token": "None", "Value": 6}}),
                          ("Polygon", {"Kind": "Outline", "OutlineShape": "Polygon", "Sides": 6, "Size": {"Token": "None", "Value": 34}, "Height": {"Token": "None", "Value": 34}}),
                          ("Bar", {"Kind": "Bar", "BarLength": {"Token": "None", "Value": 72}}),
                          ("Wave", {"Kind": "Bar", "BarShape": "Wave", "BarLength": {"Token": "None", "Value": 72}, "WaveHeight": {"Token": "None", "Value": 5}}),
                          ("Dots", {"Kind": "Dots"})):
        screen.add(unreal.PrismSpinner, screen.example(row, caption), slot=left, bActive=True, ShowDelay=0, Look={**line_look, **look})

    badges, skeletons = screen.cards(page, ("Prism Badge", 1), ("Prism Skeleton", 1))
    row = screen.examples(badges, 28.0)
    screen.add(unreal.PrismBadge, screen.example(row, "Count: 3"), slot=left, Count=3)
    screen.add(unreal.PrismBadge, screen.example(row, "Max Count: 99"), slot=left, Count=120)
    screen.add(unreal.PrismBadge, screen.example(row, "Show As Dot"), slot=left, Count=1, bShowAsDot=True)
    overlay = screen.add(unreal.Overlay, screen.example(row, "On a button"), slot=left)
    screen.button(overlay, "Messages", "Messages", {"padding": unreal.Margin(0, 6, 6, 0)}, Variant="Secondary")
    screen.add(unreal.PrismBadge, overlay, slot={"horizontal_alignment": unreal.HorizontalAlignment.H_ALIGN_RIGHT}, Count=7)
    row = screen.add(unreal.HorizontalBox, skeletons)
    screen.add(unreal.PrismSkeleton, row, slot={"padding": unreal.Margin(0, 0, 12, 0)}, bActive=True, Shape="Circle", MinSize={"X": 48, "Y": 48})
    column = screen.add(unreal.VerticalBox, row, slot={"size": share(1.0), "vertical_alignment": MIDDLE})
    screen.add(unreal.PrismSkeleton, column, slot={**left, "padding": unreal.Margin(0, 0, 0, 8)}, bActive=True, MinSize={"X": 200, "Y": 14})
    screen.add(unreal.PrismSkeleton, column, bActive=True, MinSize={"X": 200, "Y": 14})
    screen.note(skeletons, "In place of a row that is still on its way")

    hints, actions = screen.cards(page, ("Prism Key Hint", 1), ("Prism Action Bar", 1))
    row = screen.examples(hints, 28.0)
    for caption, name_of_key in (("A key", "Escape"), ("A mouse button", "LeftMouseButton"), ("A gamepad button", "Gamepad_FaceButton_Bottom")):
        hint = screen.add(unreal.PrismKeyHint, screen.example(row, caption), slot=left)
        hint.set_editor_property("key", make_key(name_of_key))
    hint = screen.add(unreal.PrismKeyHint, screen.example(row, "A combo"), slot=left, Source="Combo")
    hint.set_editor_property("combo", make_chord("S", ctrl=True))
    hint = screen.add(unreal.PrismKeyHint, screen.example(row, "An Input Action, for the device in use"), slot=left, Source="InputAction")
    hint.set_editor_property("input_action", find(f"{INPUT_FOLDER}/IA_PrismShowcaseNextPage"))
    screen.add(unreal.PrismActionBar, actions, "PageActions", left)
    screen.note(actions, "What the screen in front accepts, as at the bottom of this one")
    return screen.finish()


def make_overlays(name):
    screen = Screen(name, unreal.PrismShowcaseOverlaysPage)
    row = screen.add(unreal.HorizontalBox, name="Cards")
    first = screen.add(unreal.VerticalBox, row, slot={"size": share(1.0)})
    second = screen.add(unreal.VerticalBox, row, slot={"size": share(1.0), "padding": unreal.Margin(GAP, 0, 0, 0)})

    dialogs = screen.card(first, "Prism Dialog", below(GAP))
    buttons = screen.examples(dialogs)
    for label, opener, variant in (("Ask a question", "Ask", "Primary"), ("Three answers", "Choose", "Secondary"), ("With a countdown", "Countdown", "Secondary")):
        screen.button(buttons, label, opener, Variant=variant)
    screen.text(dialogs, "It opens over the whole screen and holds the input until you choose", "Caption", "Text.Secondary",
                {"padding": unreal.Margin(0, 12, 0, 0)}, "AnswerText").set_editor_property("auto_wrap_text", True)

    tooltips = screen.card(first, "Prism Tooltip and Tooltip Area", below(GAP))
    content = unreal.PrismTooltipContent()
    for key, value in {"title": "Lamp oil", "body": "Fills a third of the lantern.", "hint": "Sold in the shop"}.items():
        content.set_editor_property(key, unreal.Text(value))
    examples = screen.examples(tooltips, 28.0)
    screen.add(unreal.PrismTooltipWidget, screen.example(examples, "The tooltip itself"), "Tooltip", {"horizontal_alignment": LEFT})
    area = screen.add(unreal.PrismTooltipArea, screen.example(examples, "Shown by pointing, or by the focus"), "TooltipArea", {"horizontal_alignment": LEFT})
    screen.button(area, "Point at this", "Pointed", Variant="Outline", LeadingIconName="Potion")

    host = screen.card(first, "Prism Toast Host", below(GAP))
    senders = screen.examples(host, 8.0)
    place = screen.add(unreal.PrismShape, host, slot={"padding": unreal.Margin(0, 12, 0, 0)}, Size={"bOverrideHeight": True, "Height": 300},
                       Appearance={"Fills": [fill("Background")], "CornerRadius": {"Token": "Radius.Md"}, "Strokes": [line("Border")]})
    screen.add(unreal.PrismToastHost, place, "Host")
    screen.note(host, "The host stacks them in a corner of its area, and each leaves after its time")

    toasts = screen.card(second, "Prism Toast", below(GAP))
    shown = []
    for kind, icon, title, body, time_left in (("Info", "Info", "Autosave is on", "The game saves at every lantern.", 0.8), ("Success", "Check", "Game saved", "Slot 2, a moment ago.", 0.62),
                                         ("Warning", "Warning", "Low on oil", "About two minutes of light left.", 0.4), ("Error", "Close", "Could not connect", "Trying again in ten seconds.", 0.2)):
        screen.button(senders, kind, f"Send{kind}", Variant="Secondary", ControlSize="Small")
        screen.add(unreal.PrismToast, toasts, f"Toast{kind}", {"horizontal_alignment": LEFT, "padding": unreal.Margin(0, 0, 0, 8)})
        notification = make_struct(unreal.PrismNotification, id=f"PrismShowcase{kind}", title=unreal.Text(title), body=unreal.Text(body), icon=icon,
                                   kind=getattr(unreal.PrismNotificationKind, kind.upper()))
        shown.append(make_struct(unreal.PrismShowcaseToast, sender=f"Send{kind}", toast=f"Toast{kind}", time_left=time_left, notification=notification))

    def answer(answer_id, label, variant="Secondary", **more):
        return make_struct(unreal.PrismDialogButton, id=answer_id, label=unreal.Text(label), variant=getattr(unreal.PrismButtonVariant, variant.upper()), **more)

    def dialog(opener, title, body, buttons, seconds=0.0):
        return make_struct(unreal.PrismShowcaseDialog, opener=opener, title=unreal.Text(title), body=unreal.Text(body), buttons=buttons, timeout_seconds=seconds)

    return screen.finish(tooltip_content=content, toasts=shown, dialogs=[
        dialog("Ask", "Quit the game?", "Everything after <b>the last lantern</> is lost.", [answer("Stay", "Stay", cancel=True), answer("Quit", "Quit", "Danger")]),
        dialog("Choose", "Save the changes?", "The settings were changed.",
               [answer("Cancel", "Cancel", "Ghost", cancel=True), answer("Discard", "Discard"), answer("Save", "Save", "Primary")]),
        dialog("Countdown", "Keep this resolution?", "It goes back in {Seconds} seconds.",
               [answer("Revert", "Revert ({Seconds})", cancel=True), answer("Keep", "Keep", "Primary")], 10.0)])


def add_slide(screen, carousel, name, colors, icon, title, text, buttons=()):
    """A page of a carousel: a colored card with a title, a line of text and its buttons. buttons: (label, name, settings)."""
    card = screen.add(unreal.PrismShape, carousel, name, ContentPaddingTokens=every_side("Spacing.6"), ContentVerticalAlignment="VAlign_Bottom", Appearance={
        "CornerRadius": {"Token": "Radius.Lg"}, "Fills": [{"Type": "LinearGradient", "Angle": 140, "Stops": [stop(0, colors[0]), stop(1, colors[1])]}]})
    column = screen.add(unreal.VerticalBox, card)
    screen.icon(column, icon, "Icon.Xl", "On.Primary", {"horizontal_alignment": LEFT, "padding": unreal.Margin(0, 0, 0, 12)})
    screen.text(column, title, "Heading.Medium", "On.Primary", below(4))
    screen.text(column, text, "Body.Medium", "On.Primary").set_editor_property("auto_wrap_text", True)
    if buttons:
        row = screen.add(unreal.HorizontalBox, column, slot={"padding": unreal.Margin(0, 16, 0, 0)})
        for label, button_name, values in buttons:
            screen.button(row, label, button_name, {"padding": unreal.Margin(0, 0, 8, 0)}, **values)


def make_carousel(name):
    screen = Screen(name, unreal.PrismShowcasePage)
    page = screen.add(unreal.VerticalBox, name="Cards")
    ground = screen.add(unreal.PrismShape, page, "Ground", below(GAP), ContentPaddingTokens=every_side("Spacing.6"), Appearance={
        "Fills": [{"Type": "LinearGradient", "Angle": 160, "Stops": [stop(0, "Surface.Elevated"), stop(0.6, "Background")]}],
        "CornerRadius": {"Token": "Radius.Lg"}, "Strokes": [line("Border")]})
    home = screen.add(unreal.HorizontalBox, ground)
    menu = screen.add(unreal.VerticalBox, home, slot={"padding": unreal.Margin(0, 0, 24, 0), "vertical_alignment": MIDDLE})
    for label, variant in (("Continue", "Primary"), ("New game", "Secondary"), ("Settings", "Secondary"), ("Quit", "Ghost")):
        box = screen.add(unreal.SizeBox, menu, slot=below(8), MinDesiredWidth=200, bOverride_MinDesiredWidth=True)
        screen.button(box, label, f"Menu{label.replace(' ', '')}", Variant=variant, ControlSize="Large")
    column = screen.add(unreal.VerticalBox, home, slot={"size": share(1.0)})
    news = screen.add(unreal.PrismCarousel, screen.box(column, 400), "News", Peek=64, AutoAdvance=8, StyleName="Carousel.Default")
    add_slide(screen, news, "SlideHarbor", ("Primary.Pressed", "Accent"), "Flag", "A new map: the harbor", "When the lighthouse goes out, so does everything else.",
              (("See the map", "HarborOpen", {"Variant": "Secondary"}),))
    add_slide(screen, news, "SlideShadow", ("Accent", "Primary.Pressed"), "Star", "A shadow among us", "A new character with three new abilities.",
              (("Abilities", "ShadowOpen", {"Variant": "Secondary"}), ("Try it", "ShadowTry", {"Variant": "Secondary"})))
    add_slide(screen, news, "SlideHint", ("Secondary.Pressed", "Primary.Pressed"), "Info", "Did you know?", "Oil burns faster while you run. Nothing to press here: the page itself has the focus.")
    add_slide(screen, news, "SlideTeam", ("Primary", "Primary.Pressed"), "Heart", "Team of the week", "Four players, one life, 61 minutes.", (("Watch", "TeamOpen", {"Variant": "Secondary"}),))
    screen.note(column, "Pages change by themselves until you turn one. Left and right go through a page's buttons first, then turn it")

    for column, carousel_name, slides, note, values in zip(
            screen.cards(page, ("Wrap", 1), ("Without arrows", 1)), ("Ring", "Plain"),
            ((("Play", "Walk"), ("Next", "Run"), ("Star", "Sneak")), (("Sword", "Fight"), ("Shield", "Block"), ("Potion", "Heal"))),
            ("The first page follows the last, and one page takes the whole width", "Dots only: for buttons of your own, call Next Page and Previous Page"),
            ({"bWrap": True}, {"bShowArrows": False})):
        carousel = screen.add(unreal.PrismCarousel, screen.box(column, 220), carousel_name, StyleName="Carousel.Default", **values)
        for icon, title in slides:
            slide = screen.add(unreal.PrismShape, carousel, f"Slide{title}", ContentHorizontalAlignment="HAlign_Center", ContentVerticalAlignment="VAlign_Center",
                               Appearance={"Fills": [fill("Surface.Elevated")], "CornerRadius": {"Token": "Radius.Lg"}, "Strokes": [line("Border")]})
            content = screen.add(unreal.VerticalBox, slide)
            screen.icon(content, icon, "Icon.Xl", slot={"horizontal_alignment": unreal.HorizontalAlignment.H_ALIGN_CENTER, "padding": unreal.Margin(0, 0, 0, 8)})
            screen.text(content, title, "Heading.Small", slot={"horizontal_alignment": unreal.HorizontalAlignment.H_ALIGN_CENTER})
        screen.note(column, note)
    return screen.finish()


def make_sample(name):
    row_class, tile_class = get_entries()
    screen = Screen(name, unreal.PrismShowcaseSamplePage)
    ground = screen.add(unreal.PrismShape, name="Ground", ContentPaddingTokens=every_side("Spacing.6"), Appearance={
        "Fills": [{"Type": "LinearGradient", "Angle": 160, "Stops": [stop(0, "Surface.Elevated"), stop(0.6, "Background")]}],
        "CornerRadius": {"Token": "Radius.Lg"}, "Strokes": [line("Border")]})
    page = screen.add(unreal.VerticalBox, ground)

    top = screen.add(unreal.HorizontalBox, page, slot=below(20))
    bars = screen.add(unreal.VerticalBox, top, slot={"size": share(1.0), "vertical_alignment": MIDDLE})
    for icon, token, look, values in (("Heart", "Error", get_health_look("Error"), {"Health": 72, "Poison": 10}), ("Star", "Warning", get_bar_look(("Stamina", "Fill", "Warning", {}), ("Hunger", "Cap", "Secondary.Pressed", {})), {"Stamina": 55, "Hunger": 15})):
        row = screen.add(unreal.HorizontalBox, bars, slot=below(8))
        screen.icon(row, icon, "Icon.Md", token, {"vertical_alignment": MIDDLE, "padding": unreal.Margin(0, 0, 10, 0)})
        screen.add(unreal.PrismLayeredBar, row, slot={"vertical_alignment": MIDDLE}, Look=look, Values=values, Length=240)
    tabs = screen.tabs(top, "Tabs", ("Bag", "Map", "Quests"), {"vertical_alignment": MIDDLE})
    # As tall for every tab.
    switcher = screen.add(unreal.WidgetSwitcher, screen.box(page, 530), "TabPages")

    bag_page = screen.add(unreal.VerticalBox, switcher)
    bag = screen.add(unreal.HorizontalBox, bag_page)
    # The bag is lower than its items: an item held at its edge scrolls it.
    tiles = {"EntryWidth": 140, "EntryHeight": 108, "HorizontalEntrySpacing": 12, "VerticalEntrySpacing": 12, "bAllowDragDrop": True}
    places = screen.add(unreal.VerticalBox, bag, slot={"size": share(1.0)})
    screen.list(screen.box(places, 340), unreal.PrismTileView, "Bag", tile_class, TileAlignment="EvenlyWide", **tiles)
    others = screen.add(unreal.HorizontalBox, places, slot={"padding": unreal.Margin(0, 12, 0, 0)})
    for widget_name, label, slot in (("WeaponSlot", "Weapon", {"padding": unreal.Margin(0, 0, 24, 0)}), ("Chest", "Chest", {"size": share(1.0)})):
        column = screen.add(unreal.VerticalBox, others, slot=slot)
        screen.text(column, label, "Label.Medium", "Text.Secondary", slot={"padding": unreal.Margin(6, 0, 0, 2)})
        box = screen.box(column, 108)
        if widget_name == "WeaponSlot":
            set_json(box, {"WidthOverride": 140, "bOverride_WidthOverride": True})
        screen.list(box, unreal.PrismTileView, widget_name, tile_class, TileAlignment="LeftAligned", **tiles)
    panel = screen.add(unreal.PrismShape, bag, "ItemPanel", {"padding": unreal.Margin(24, 0, 0, 0)}, ContentPaddingTokens=every_side("Spacing.5"),
                       Size={"bOverrideWidth": True, "Width": 340}, Appearance={
        "Fills": [fill("Surface.Elevated")], "CornerRadius": {"Token": "Radius.Md"}, "Strokes": [line("Border")], "ShadowPreset": "Shadow.Md"})
    column = screen.add(unreal.VerticalBox, panel)
    picture = screen.add(unreal.PrismShape, column, slot=below(14), Size={"bOverrideHeight": True, "Height": 112}, ContentHorizontalAlignment="HAlign_Center",
                         ContentVerticalAlignment="VAlign_Center", Appearance={"CornerRadius": {"Token": "Radius.Md"}, "Fills": [
                             {"Type": "LinearGradient", "Angle": 140, "Stops": [stop(0, "Primary.Pressed"), stop(1, "Accent")]}]})
    screen.add(unreal.PrismIcon, picture, "ItemIcon", Icon="Sword", Size={"Token": "None", "Value": 56}, bUseContentColor=False, Color=color("On.Primary"))
    screen.text(column, "Item", "Heading.Small", slot=below(4), name="ItemName")
    screen.add(unreal.PrismRichText, column, "ItemDescription", below(14), Typography="Body.Medium", ColorMode="Custom", TextColor=color("Text.Secondary"), AutoWrapText=True)
    for label in ("Damage", "Speed"):
        row = screen.add(unreal.HorizontalBox, column, slot=below(10))
        box = screen.add(unreal.SizeBox, row, MinDesiredWidth=72, bOverride_MinDesiredWidth=True)
        screen.text(box, label, "Body.Medium", "Text.Secondary", {"padding": unreal.Margin(0, 0, 10, 0)})
        screen.add(unreal.PrismProgressBar, row, f"{label}Bar", {"size": share(1.0), "vertical_alignment": MIDDLE, "padding": unreal.Margin(0, 0, 12, 0)}, Percent=0)
        box = screen.add(unreal.SizeBox, row, MinDesiredWidth=24, bOverride_MinDesiredWidth=True)
        screen.text(box, "0", name=f"{label}Text")
    screen.add(unreal.Spacer, column, slot={"size": share(1.0)})
    row = screen.add(unreal.HorizontalBox, column)
    for label, widget_name, slot, action, values in (
            ("Equip", "EquipButton", {"size": share(1.0), "padding": unreal.Margin(0, 0, 8, 0)}, "Equip", {}),
            ("Drop", "DropButton", {}, "Drop", {"Variant": "Outline", "LeadingIconName": "Delete", "bRequiresHold": True})):
        button = screen.button(row, label, widget_name, slot, **values)
        button.set_editor_property("triggering_enhanced_input_action", find(f"{INPUT_FOLDER}/IA_PrismShowcase{action}"))

    world = screen.add(unreal.PrismShape, switcher, ContentHorizontalAlignment="HAlign_Center", ContentVerticalAlignment="VAlign_Center",
                       Appearance={"CornerRadius": {"Token": "Radius.Md"}, "Strokes": [line("Border")], "Fills": [
                           fill("Surface"), image("/PrismUI/Materials/MI_PrismNoise_Worley", 256, "Fill", "Primary", 0.25)]})
    screen.icon(world, "Flag", "Icon.Xl", "Warning")
    quests = screen.add(unreal.VerticalBox, switcher)
    for widget_name, quest in (("QuestLantern", "Light the first lantern"), ("QuestMap", "Find a map of the harbor"), ("QuestOil", "Buy oil before the shop closes")):
        write(screen.add(unreal.PrismCheckBox, quests, widget_name, below(12)), label_text=quest)

    bottom = screen.add(unreal.HorizontalBox, bag_page, slot={"padding": unreal.Margin(0, 16, 0, 0), "horizontal_alignment": unreal.HorizontalAlignment.H_ALIGN_RIGHT})
    for action, label in (("Move", "Move"), ("Menu", "Menu"), ("Equip", "Equip"), ("Drop", "Hold to drop")):
        hint = screen.add(unreal.PrismKeyHint, bottom, slot={"vertical_alignment": MIDDLE, "padding": unreal.Margin(20, 0, 8, 0)}, Source="InputAction")
        hint.set_editor_property("input_action", find(f"{INPUT_FOLDER}/IA_PrismShowcase{action}"))
        screen.text(bottom, label, "Label.Medium", slot={"vertical_alignment": MIDDLE})
    # Its rows come from the page.
    check(unreal.PrismWidgetScripting.add_component_to_widget(screen.blueprint, unreal.PrismMenuComponent, "Bag"), "Could not add the bag's menu")
    return screen.finish(tab_switchers={"Tabs": "TabPages"}, checked_controls=["QuestLantern"], items=[make_item(*values) for values in (
        ("Old sword", "Sword", 1, "Found near the first lantern. <c color=\"Warning\">Burns</> what fears the light.", False, 31, 20, True),
        ("Round shield", "Shield", 1, "Oak and iron. It has stopped worse than wolves.", False, 6, 12),
        ("Lamp oil", "Potion", 5, "Fills a third of the lantern.", False, 0, 0),
        ("Iron lock", "Lock", 1, "Somebody has the key to it.", False, 2, 4),
        ("Star map", "Star", 1, "<i>New.</> It shows the way when no lantern does.", True, 0, 0, False, True),
        ("Leather bag", "Bag", 1, "Room for five more things.", False, 0, 0),
        ("Red potion", "Heart", 2, "Restores health, and tastes of rust.", False, 0, 0),
        ("Camp flag", "Flag", 1, "Marks a place to come back to.", False, 3, 8),
        ("Short sword", "Sword", 1, "Light and quick.", False, 18, 41, True),
        ("Night oil", "Potion", 3, "Burns <b>blue</>, and draws no moths.", False, 0, 0))],
        chest_items=[make_item(*values) for values in (
            ("Lamp oil", "Potion", 2, "Fills a third of the lantern."),
            ("Long sword", "Sword", 1, "Two hands, and some room to swing it.", False, 44, 9, True))])


# In the order of the page list.
PAGES = (
    ("Foundations", "WBP_PrismShowcaseFoundations", make_foundations),
    ("Shapes", "WBP_PrismShowcaseShapes", make_shapes),
    ("Text and icons", "WBP_PrismShowcaseText", make_text),
    ("Buttons", "WBP_PrismShowcaseButtons", make_buttons),
    ("Inputs", "WBP_PrismShowcaseInputs", make_inputs),
    ("Lists and navigation", "WBP_PrismShowcaseLists", make_lists),
    ("Status and keys", "WBP_PrismShowcaseStatus", make_status),
    ("Overlays", "WBP_PrismShowcaseOverlays", make_overlays),
    ("Carousel", "WBP_PrismShowcaseCarousel", make_carousel),
    ("Sample screen", "WBP_PrismShowcaseSample", make_sample),
)


def make_frame(name):
    screen = Screen(name, unreal.PrismShowcase)

    def bar(parent, side, padding, slot=None, **values):
        """A strip of the frame, with a line on the side toward the page."""
        return screen.add(unreal.PrismShape, parent, slot=slot, ContentPaddingTokens=padding, Appearance={
            "Fills": [fill("Surface")], "CornerRadius": SQUARE,
            "Strokes": [{"Alignment": "Inside", "bPerSideWidth": True, "SideWidthTokens": {side: "Border.Thin"}, "Paint": fill("Border")}],
        }, **values)

    ground = screen.add(unreal.PrismShape, name="Ground", Appearance={"Fills": [fill("Background")], "CornerRadius": SQUARE})
    column = screen.add(unreal.VerticalBox, ground)

    top = screen.add(unreal.HorizontalBox, bar(column, "Bottom", {"Left": "Spacing.6", "Top": "Spacing.3", "Right": "Spacing.6", "Bottom": "Spacing.3"}))
    screen.text(top, "Prism UI", "Heading.Small", slot={"size": share(1.0), "vertical_alignment": MIDDLE})
    for label, widget_class, widget_name, width in (("Theme", unreal.PrismSelect, "ThemeSelect", 232), ("Text size", unreal.PrismStepper, "TextSizeStepper", 132)):
        screen.caption(top, label, {"vertical_alignment": MIDDLE, "padding": unreal.Margin(0, 0, 8, 0)})
        box = screen.add(unreal.SizeBox, top, slot={"vertical_alignment": MIDDLE, "padding": unreal.Margin(0, 0, 24, 0)},
                         MinDesiredWidth=width, bOverride_MinDesiredWidth=True)
        screen.add(widget_class, box, widget_name)
    motion = screen.add(unreal.PrismSwitch, top, "ReducedMotionSwitch", {"vertical_alignment": MIDDLE})
    motion.set_editor_property("label_text", unreal.Text("Reduced motion"))

    middle = screen.add(unreal.HorizontalBox, column, slot={"size": share(1.0)})
    tabs = bar(middle, "Right", {"Left": "Spacing.3", "Top": "Spacing.4", "Right": "Spacing.3", "Bottom": "Spacing.4"},
               Size={"bOverrideMinWidth": True, "MinWidth": 232}, ContentVerticalAlignment="VAlign_Top")
    screen.add(unreal.PrismTabBar, tabs, "PageTabs", Orientation="Orient_Vertical", TabContentAlignment="Left")
    page = screen.add(unreal.VerticalBox, middle, slot={"size": share(1.0), "padding": unreal.Margin(24, 24, 12, 0)})
    screen.text(page, "Page", "Heading.Medium", slot=below(GAP), name="PageTitle")
    screen.add(unreal.PrismScrollBox, page, "PageScroll", {"size": share(1.0)})

    bottom = bar(column, "Top", {"Left": "Spacing.6", "Top": "Spacing.2", "Right": "Spacing.6", "Bottom": "Spacing.2"},
                 ContentHorizontalAlignment="HAlign_Right")
    screen.add(unreal.PrismActionBar, bottom, "ActionBar")
    return screen.finish()


def make_page_entry(title, blueprint):
    entry = unreal.PrismShowcasePageEntry()
    entry.set_editor_property("name", unreal.Text(title))
    entry.set_editor_property("widget", blueprint.generated_class())
    return entry


def make_map(showcase):
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    # Not the project's own game mode: the showcase needs a player and nothing of the game.
    world.get_world_settings().set_editor_property("default_game_mode", unreal.GameModeBase)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 100))
    opener = actors.spawn_actor_from_class(unreal.PrismShowcaseOpener, unreal.Vector(0, 0, 0))
    opener.set_editor_property("showcase_class", showcase.generated_class())
    check(unreal.EditorLoadingAndSavingUtils.save_map(world, MAP), f"Could not save {MAP}")


def main():
    # A commandlet starts before the registry has looked everywhere: without this, existing assets look missing.
    unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(["/PrismUI"], True)
    icons = get_icons()
    themes = [get_theme(name, icons) for name in THEMES]
    previous_page, next_page, context = get_input()
    pages = [make_page_entry(title, find(f"{FOLDER}/{name}") or make(name)) for title, name, make in PAGES]
    showcase = find(f"{FOLDER}/WBP_PrismShowcase") or make_frame("WBP_PrismShowcase")
    set_defaults(showcase, pages=pages, themes=themes, previous_page_action=previous_page, next_page_action=next_page, input_mapping=context)
    if not unreal.EditorAssetLibrary.does_asset_exist(MAP):
        make_map(showcase)
    unreal.log(f"[PrismShowcase] Result=OK pages={len(pages)} themes={len(themes)} icons={len(icons)}")


main()
