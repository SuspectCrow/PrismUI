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
    """The two actions that turn the pages, and their keys."""
    def get_action(name, description):
        def set_up(action):
            action.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
            action.set_editor_property("action_description", unreal.Text(description))
        return get_or_make(INPUT_FOLDER, name, unreal.InputAction, unreal.InputAction_Factory(), set_up)

    previous_page = get_action("IA_PrismShowcasePreviousPage", "Previous page")
    next_page = get_action("IA_PrismShowcaseNextPage", "Next page")

    def set_up_context(context):
        for action, keys in ((previous_page, ("Q", "Gamepad_LeftShoulder")), (next_page, ("E", "Gamepad_RightShoulder"))):
            for name in keys:
                context.map_key(action, make_key(name))

    context = get_or_make(INPUT_FOLDER, "IMC_PrismShowcase", unreal.InputMappingContext, unreal.InputMappingContext_Factory(), set_up_context)
    return previous_page, next_page, context


# Widgets

def set_json(target, values):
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
        self.text(column, title, "Label.Large", slot=below(GAP))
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


# In the order of the page list.
PAGES = (
    ("Foundations", "WBP_PrismShowcaseFoundations", make_foundations),
    ("Buttons", "WBP_PrismShowcaseButtons", make_buttons),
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
