"""Creates Prism UI's test sounds: /PrismUI/Sounds, from Kenney's Interface Sounds pack (CC0), and puts them in the theme.

1. Download the pack (1.0 was used) from https://kenney.nl/assets/interface-sounds, or from
   https://opengameart.org/content/interface-sounds where Kenney uploaded it too, and unpack it into Saved/UISounds/, so
   that Saved/UISounds/License.txt and Saved/UISounds/Audio/ exist.
2. Run: powershell -NoProfile -ExecutionPolicy Bypass -File Tools/Scripts/Run.ps1 -Python Plugins/PrismUI/Tools/Python/prism_create_sounds.py

It makes an S_Prism<Name> sound for every entry of SOUNDS, the sound class SCL_PrismUI they belong to, and gives
UI_PrismThemeDark a Sound.<Name> token for each; the light theme has them from the dark one. The theme built into the
plugin's code names the same assets. A token the theme already has keeps its sound, so a choice made by hand stays; sounds
that exist are updated in place. The pack's license is kept beside the sounds.
"""

import os
import shutil

import unreal

FOLDER = "/PrismUI/Sounds"
CLASS_NAME = "SCL_PrismUI"
THEME = "/PrismUI/Themes/UI_PrismThemeDark"
SOURCE = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "UISounds")

# Token name after "Sound." -> (the pack's file name, volume). The pack's files differ by 12 dB. These volumes bring the
# loudest 10 ms of each to about -16 dB, opening and closing to -17, and what is heard all the time lower: Tick to -24,
# Hover to -27 (the owner found -24 a little loud, 2026-12-24). Error is 5 dB below the rest: it grated (2026-12-25).
SOUNDS = {
    "Hover": ("tick_002", 0.21),
    "Click": ("click_001", 1.0),
    "Back": ("back_001", 1.0),
    "Toggle": ("toggle_004", 0.65),
    "Tick": ("tick_001", 0.35),
    "Error": ("error_008", 0.55),
    "Open": ("open_001", 0.45),
    "Close": ("close_001", 0.45),
    "Notify": ("confirmation_001", 0.35),
}


def asset_name(name):
    return f"S_Prism{name}"


def source_path(file_name):
    return os.path.join(SOURCE, "Audio", f"{file_name}.ogg")


def load_or_create_class():
    """One sound class for every UI sound, so a game can set their volume together."""
    path = f"{FOLDER}/{CLASS_NAME}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.EditorAssetLibrary.load_asset(path)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(CLASS_NAME, FOLDER, unreal.SoundClass, unreal.SoundClassFactory())
    if asset is None:
        raise RuntimeError(f"[PrismSounds] Could not create {path}")
    properties = asset.get_editor_property("properties")
    properties.set_editor_property("is_ui_sound", True)
    # UI sounds are dry: no room of the level around them.
    properties.set_editor_property("reverb", False)
    asset.set_editor_property("properties", properties)
    if not unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False):
        raise RuntimeError(f"[PrismSounds] Save failed: {path}")
    return asset


def import_sounds(sound_class):
    """Imports every sound and returns {name: sound}."""
    tasks = []
    for name, (file_name, _) in SOUNDS.items():
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", source_path(file_name))
        task.set_editor_property("destination_path", FOLDER)
        task.set_editor_property("destination_name", asset_name(name))
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", False)
        tasks.append(task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

    sounds = {}
    for (name, (file_name, volume)), task in zip(SOUNDS.items(), tasks):
        path = f"{FOLDER}/{asset_name(name)}"
        sound = unreal.EditorAssetLibrary.load_asset(path) if task.get_editor_property("imported_object_paths") else None
        if not isinstance(sound, unreal.SoundWave):
            raise RuntimeError(f"[PrismSounds] Import failed: {path}")
        sound.set_editor_property("sound_class_object", sound_class)
        sound.set_editor_property("volume", volume)
        # A few KB each and played at once on a click: kept whole in memory with the theme, never streamed.
        sound.set_editor_property("loading_behavior", unreal.SoundWaveLoadingBehavior.FORCE_INLINE)
        # Only the file's name: the plugin is public, and the folder on this computer is nobody's business.
        sound.get_editor_property("asset_import_data").scripted_add_filename(f"{file_name}.ogg", 0, "")
        if not unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False):
            raise RuntimeError(f"[PrismSounds] Save failed: {path}")
        sounds[name] = sound
    return sounds


def add_to_theme(sounds):
    theme = unreal.EditorAssetLibrary.load_asset(THEME)
    if not isinstance(theme, unreal.PrismTheme):
        raise RuntimeError(f"[PrismSounds] {THEME} is missing (Tools/Python/prism_create_theme_assets.py makes it)")
    entries = theme.get_editor_property("sounds")
    existing = {str(token) for token in entries.keys()}
    added = [name for name in sounds if f"Sound.{name}" not in existing]
    for name in added:
        entries[f"Sound.{name}"] = sounds[name]
    if added:
        theme.set_editor_property("sounds", entries)
        if not unreal.EditorAssetLibrary.save_asset(THEME, only_if_is_dirty=False):
            raise RuntimeError(f"[PrismSounds] Save failed: {THEME}")
    return added


def main():
    license_path = os.path.join(SOURCE, "License.txt")
    wanted = [license_path] + [source_path(file_name) for file_name, _ in SOUNDS.values()]
    missing = [path for path in wanted if not os.path.isfile(path)]
    if missing:
        raise RuntimeError(f"[PrismSounds] {len(missing)} files of the pack are missing, the first is {missing[0]}")

    # A commandlet starts before the registry has looked everywhere: without this, existing assets look missing.
    unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([FOLDER, "/PrismUI/Themes"], True)
    sounds = import_sounds(load_or_create_class())
    added = add_to_theme(sounds)

    content = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_plugins_dir())
    shutil.copyfile(license_path, os.path.join(content, "PrismUI", "Content", "Sounds", "KenneyInterfaceSounds-License.txt"))

    # Read back from the asset: what a game will find.
    entries = unreal.EditorAssetLibrary.load_asset(THEME).get_editor_property("sounds")
    tokens = {str(token): sound for token, sound in entries.items()}
    empty = [name for name in SOUNDS if tokens.get(f"Sound.{name}") is None]
    if empty:
        raise RuntimeError(f"[PrismSounds] The theme has no sound for {empty}")
    for name, sound in sounds.items():
        unreal.log(f"[PrismSounds] {asset_name(name)} {sound.get_editor_property('duration') * 1000:.0f} ms, volume {sound.get_editor_property('volume'):.2f}")
    unreal.log(f"[PrismSounds] {len(sounds)} sounds in {FOLDER}, {len(added)} tokens added to {THEME}")


main()
