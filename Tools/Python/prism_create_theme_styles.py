"""Creates the Prism UI style assets a theme names, and lists them in the dark theme asset.

Run: powershell -NoProfile -ExecutionPolicy Bypass -File Tools/Scripts/Run.ps1 -Python Plugins/PrismUI/Tools/Python/prism_create_theme_styles.py

- UI_PrismButton*: one for each Variant of a Prism Button, with the look the Variant has in code. Set Size is off, so a
  button's own Size still works.
- UI_PrismSelectDefault, UI_PrismSectionDefault, UI_PrismDialogDefault, UI_PrismMenuDefault, UI_PrismCarouselDefault,
  UI_PrismNumberBoxDefault, UI_PrismDragDefault: the look a new one of these has.

They are a starting point taken from the code at the time of the run: edit them, or give a theme others under the same
names. The built-in theme lists them too (PrismTheme.cpp), so the names are there before a project has a theme asset. An
asset that already exists is left alone (it may hold someone's edits), and so is a name the dark theme already has.
"""

import unreal

FOLDER = "/PrismUI/Styles"
DARK_THEME = "/PrismUI/Themes/UI_PrismThemeDark"

VARIANTS = {
    "Primary": unreal.PrismButtonVariant.PRIMARY,
    "Secondary": unreal.PrismButtonVariant.SECONDARY,
    "Outline": unreal.PrismButtonVariant.OUTLINE,
    "Ghost": unreal.PrismButtonVariant.GHOST,
    "Danger": unreal.PrismButtonVariant.DANGER,
    "Tab": unreal.PrismButtonVariant.TAB,
}

OTHERS = {
    "Select": unreal.PrismSelectStyle,
    "Section": unreal.PrismSectionStyle,
    "Dialog": unreal.PrismDialogStyle,
    "Menu": unreal.PrismMenuStyle,
    "Carousel": unreal.PrismCarouselStyle,
    "NumberBox": unreal.PrismNumberBoxStyle,
    "Drag": unreal.PrismDragStyle,
}


def save(asset):
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f"[PrismStyles] Could not save {asset.get_path_name()}")


def get_or_create(name, style_class, setup=None):
    """The style asset of this name, made and saved when it is not there yet. Returns it and whether it was made."""
    path = f"{FOLDER}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.log(f"[PrismStyles] Skipped {path}: it exists")
        return unreal.EditorAssetLibrary.load_asset(path), False

    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", style_class)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, style_class, factory)
    if asset is None:
        raise RuntimeError(f"[PrismStyles] Could not create {path}")
    if setup:
        setup(asset)
    save(asset)
    unreal.log(f"[PrismStyles] Created {path}")
    return asset, True


def main():
    # A commandlet starts before the asset registry has scanned the plugin; without this an existing asset looks
    # missing and would be replaced.
    unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([FOLDER, "/PrismUI/Themes"], True)
    dark = unreal.EditorAssetLibrary.load_asset(DARK_THEME)
    if dark is None:
        raise RuntimeError(f"[PrismStyles] {DARK_THEME} is not there: run prism_create_theme_assets.py first")

    named, created = {}, 0
    for variant_name, variant in VARIANTS.items():

        def setup(asset, variant=variant):
            asset.set_editor_property("look", unreal.PrismThemeLibrary.get_built_in_button_look(variant))
            asset.set_editor_property("set_size", False)

        asset, made = get_or_create(f"UI_PrismButton{variant_name}", unreal.PrismButtonStyle, setup)
        named[f"Button.{variant_name}"] = asset
        created += made
    for widget, style_class in OTHERS.items():
        asset, made = get_or_create(f"UI_Prism{widget}Default", style_class)
        named[f"{widget}.Default"] = asset
        created += made

    styles = dark.get_editor_property("styles")
    present = {str(name) for name in styles.keys()}
    missing = [name for name in named if name not in present]
    for name in missing:
        styles[name] = named[name]
    if missing:
        dark.set_editor_property("styles", styles)
        save(dark)

    unreal.log(f"[PrismStyles] Done. Created={created} Listed={len(missing)} Failed=0")


main()
