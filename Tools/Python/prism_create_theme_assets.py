"""Creates the Prism UI theme assets from the themes built into the plugin's code.

Run: powershell -NoProfile -ExecutionPolicy Bypass -File Tools/Scripts/Run.ps1 -Python Plugins/PrismUI/Tools/Python/prism_create_theme_assets.py

- UI_PrismThemeDark: every token of the built-in dark theme, so all of them can be seen and edited in the asset.
- UI_PrismThemeLight: only the colours of the built-in light theme, with the dark asset as its parent, the way the
  light theme is built in code.

- UI_PrismThemeDarkColorBlind, UI_PrismThemeLightColorBlind: the state colours in shades that a player with any kind of
  colour blindness tells apart, over the dark and the light asset. The test PrismSettings.UI.ColorBlindThemes measures them.

The assets are a starting point taken from the code at the time of the run. An asset that already exists keeps every
value it has (it may hold someone's edits): delete it in the editor first to make it again. Only names the built-in dark
theme has gained since are added to the dark asset; the editor's data validation says when some are missing.
"""

import unreal

FOLDER = "/PrismUI/Themes"
DARK_NAME = "UI_PrismThemeDark"
LIGHT_NAME = "UI_PrismThemeLight"

# Error is more orange, Success more cyan and Warning more yellow than usual, and they differ in brightness.
SAFE_COLORS = {
    DARK_NAME: ("Prism Dark, Color Blind", {"Error": "F0553C", "Success": "7DEBDD", "Warning": "FFC233"}),
    LIGHT_NAME: ("Prism Light, Color Blind", {"Error": "A81C1C", "Success": "005C73", "Warning": "BA7D12"}),
}

# Every token map of a theme, as Python property names.
TOKEN_MAPS = ("colors", "fonts", "typography", "numbers", "shadows", "easings", "sounds")


def asset_path(name):
    return f"{FOLDER}/{name}"


def create_theme(name, source, maps, parent=None):
    """Creates one theme asset with the display name and the given token maps of source, and saves it."""
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.PrismTheme)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.PrismTheme, factory)
    if asset is None:
        raise RuntimeError(f"[PrismThemes] Could not create {asset_path(name)}")

    asset.set_editor_property("display_name", source.get_editor_property("display_name"))
    for prop in maps:
        asset.set_editor_property(prop, source.get_editor_property(prop))
    if parent is not None:
        asset.set_editor_property("parent", parent)

    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f"[PrismThemes] Could not save {asset_path(name)}")
    unreal.log(f"[PrismThemes] Created {asset_path(name)}")
    return asset


def add_missing_tokens(asset, source, maps):
    """Adds the names source has and asset lacks, with their values, and saves. Returns the names."""
    added = []
    aliases = {str(name) for prop in ("color_aliases", "number_aliases") for name in asset.get_editor_property(prop)}
    for prop in maps:
        values = asset.get_editor_property(prop)
        missing = [name for name in source.get_editor_property(prop) if name not in values and str(name) not in aliases]
        for name in missing:
            values[name] = source.get_editor_property(prop)[name]
        if missing:
            asset.set_editor_property(prop, values)
            added += [str(name) for name in missing]
    if added and not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f"[PrismThemes] Could not save {asset.get_path_name()}")
    return added


def linear(hex_color):
    def channel(start):
        value = int(hex_color[start:start + 2], 16) / 255.0
        return value / 12.92 if value <= 0.04045 else ((value + 0.055) / 1.055) ** 2.4
    return unreal.LinearColor(channel(0), channel(2), channel(4), 1.0)


def create_safe_theme(base_name):
    """Creates the colour-blind variant of a theme asset. Returns whether it was missing."""
    name = f"{base_name}ColorBlind"
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path(name)):
        unreal.log(f"[PrismThemes] Skipped {asset_path(name)}: it exists")
        return False
    display_name, colors = SAFE_COLORS[base_name]
    source = unreal.new_object(unreal.PrismTheme)
    source.set_editor_property("display_name", display_name)
    source.set_editor_property("colors", {token: linear(value) for token, value in colors.items()})
    create_theme(name, source, ("colors",), parent=unreal.EditorAssetLibrary.load_asset(asset_path(base_name)))
    return True


def main():
    dark_source = unreal.PrismThemeLibrary.get_built_in_theme(False)
    light_source = unreal.PrismThemeLibrary.get_built_in_theme(True)
    if dark_source is None or light_source is None:
        raise RuntimeError("[PrismThemes] The built-in themes are not available; is the PrismUI plugin enabled?")

    # A commandlet starts before the asset registry has scanned the plugin; without this an existing asset looks
    # missing and would be replaced.
    unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([FOLDER], True)

    # Check everything first, then change.
    dark_exists = unreal.EditorAssetLibrary.does_asset_exist(asset_path(DARK_NAME))
    light_exists = unreal.EditorAssetLibrary.does_asset_exist(asset_path(LIGHT_NAME))

    created, skipped = 0, 0
    if dark_exists:
        dark = unreal.EditorAssetLibrary.load_asset(asset_path(DARK_NAME))
        added = add_missing_tokens(dark, dark_source, TOKEN_MAPS)
        unreal.log(f"[PrismThemes] Kept {asset_path(DARK_NAME)}: it exists. Added={', '.join(added) or 'nothing'}")
        skipped += 1
    else:
        dark = create_theme(DARK_NAME, dark_source, TOKEN_MAPS)
        created += 1

    if light_exists:
        unreal.log(f"[PrismThemes] Skipped {asset_path(LIGHT_NAME)}: it exists")
        skipped += 1
    else:
        create_theme(LIGHT_NAME, light_source, ("colors",), parent=dark)
        created += 1

    for base_name in SAFE_COLORS:
        if create_safe_theme(base_name):
            created += 1
        else:
            skipped += 1

    unreal.log(f"[PrismThemes] Done. Created={created} Skipped={skipped} Failed=0")


main()
