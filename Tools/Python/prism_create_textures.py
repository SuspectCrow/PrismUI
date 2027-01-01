"""Creates the Prism UI textures that do not exist yet: /PrismUI/Textures/T_PrismStripes and T_PrismNoise.

Run: powershell -NoProfile -ExecutionPolicy Bypass -File Tools/Scripts/Run.ps1 -Python Plugins/PrismUI/Tools/Python/prism_create_textures.py

Both are used as an Image fill with Image Fit Tile over a colour fill. The Image fill's Color tints the texture, its
Opacity sets how strong it is, and the brush's Image Size sets how big one tile is.

- T_PrismStripes: white diagonal stripes on transparent, 32 x 32 pixels, seamless when tiled. The stripes run from
  bottom-left to top-right and cover half the area. A smaller Image Size gives thinner stripes.
- T_PrismNoise: grain, 128 x 128 pixels. Each pixel is white or black with a random alpha, so the grain lightens some
  pixels of the colour below and darkens others. The same every run (fixed seed). Nearest filtering and no compression
  keep the grain sharp; at Image Size 128 one texel is one pixel at DPI scale 1.

An asset that already exists is left alone: delete it in the editor first to make it again.
"""

import os
import random
import struct
import zlib

import unreal

FOLDER = "/PrismUI/Textures"

STRIPES_SIZE = 32
# Pixels from one stripe to the next along x + y. It divides STRIPES_SIZE, so the tile is seamless.
STRIPES_PERIOD = 16
# Samples per pixel side, for smooth stripe edges.
STRIPES_SAMPLES = 4

NOISE_SIZE = 128
NOISE_SEED = 1

INTERCHANGE_PNG = "Interchange.FeatureFlags.Import.PNG"


def stripe_alpha(x, y):
    """Share of the pixel (x, y) covered by a stripe, 0..255."""
    inside = 0
    for sy in range(STRIPES_SAMPLES):
        for sx in range(STRIPES_SAMPLES):
            u = x + (sx + 0.5) / STRIPES_SAMPLES
            v = y + (sy + 0.5) / STRIPES_SAMPLES
            if (u + v) % STRIPES_PERIOD < STRIPES_PERIOD / 2:
                inside += 1
    return round(255 * inside / (STRIPES_SAMPLES * STRIPES_SAMPLES))


def stripes_pixels():
    """RGBA rows of the stripe texture."""
    return [[(255, 255, 255, stripe_alpha(x, y)) for x in range(STRIPES_SIZE)] for y in range(STRIPES_SIZE)]


def noise_pixels():
    """RGBA rows of the grain texture: white above zero, black below, alpha from the value's size."""
    rng = random.Random(NOISE_SEED)
    rows = []
    for _ in range(NOISE_SIZE):
        row = []
        for _ in range(NOISE_SIZE):
            value = rng.uniform(-1.0, 1.0)
            level = 255 if value > 0.0 else 0
            row.append((level, level, level, round(255 * abs(value))))
        rows.append(row)
    return rows


def write_png(path, rows):
    """Writes the rows as an 8-bit RGBA PNG with the standard library only (no imaging package in the editor)."""
    data = b""
    for row in rows:
        data += b"\x00"  # filter type: none
        for pixel in row:
            data += bytes(pixel)

    def chunk(kind, payload):
        return struct.pack(">I", len(payload)) + kind + payload + struct.pack(">I", zlib.crc32(kind + payload) & 0xFFFFFFFF)

    header = struct.pack(">IIBBBBB", len(rows[0]), len(rows), 8, 6, 0, 0, 0)
    with open(path, "wb") as file:
        file.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(data, 9)) + chunk(b"IEND", b""))


def create_texture(name, make_rows, extra_properties):
    """Imports the rows as a UI texture that repeats on both axes. Returns False when the asset already exists."""
    asset_path = f"{FOLDER}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        unreal.log_warning(f"[PrismTextures] {asset_path} exists; left alone")
        return False

    folder = os.path.join(unreal.Paths.project_saved_dir(), "PrismUI")
    os.makedirs(folder, exist_ok=True)
    png_path = os.path.join(folder, f"{name}.png")
    write_png(png_path, make_rows())

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", png_path)
    task.set_editor_property("destination_path", FOLDER)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("save", False)
    # Interchange, the newer importer, also keeps the file's whole path in the asset: the plugin is public, so not with it.
    unreal.SystemLibrary.execute_console_command(None, f"{INTERCHANGE_PNG} 0")
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    unreal.SystemLibrary.execute_console_command(None, f"{INTERCHANGE_PNG} 1")

    # An import that made nothing must not go on to change an asset that was already there.
    if not task.get_editor_property("imported_object_paths"):
        raise RuntimeError(f"[PrismTextures] Import made nothing: {asset_path}")
    texture = unreal.EditorAssetLibrary.load_asset(asset_path)
    if texture is None:
        raise RuntimeError(f"[PrismTextures] Import failed: {asset_path}")

    # UI group: no mips, never streamed. Wrap on both axes so the tile repeats.
    texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property("address_x", unreal.TextureAddress.TA_WRAP)
    texture.set_editor_property("address_y", unreal.TextureAddress.TA_WRAP)
    texture.set_editor_property("srgb", True)
    for key, value in extra_properties.items():
        texture.set_editor_property(key, value)
    # Only the file's name here too.
    texture.get_editor_property("asset_import_data").scripted_add_filename(f"{name}.png", 0, "")
    if not unreal.EditorAssetLibrary.save_asset(asset_path, only_if_is_dirty=False):
        raise RuntimeError(f"[PrismTextures] Save failed: {asset_path}")

    unreal.log(
        f"[PrismTextures] Created {asset_path}: {texture.blueprint_get_size_x()}x{texture.blueprint_get_size_y()}, "
        f"filter {texture.get_editor_property('filter')}, compression {texture.get_editor_property('compression_settings')}"
    )
    return True


def main():
    # A commandlet starts before the registry knows plugin content: without this, existing assets look missing.
    unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([FOLDER], True)
    created = 0
    created += create_texture("T_PrismStripes", stripes_pixels, {})
    created += create_texture(
        "T_PrismNoise",
        noise_pixels,
        {
            "filter": unreal.TextureFilter.TF_NEAREST,
            # Uncompressed: block compression smears single-pixel grain. 64 KB at 128 x 128.
            "compression_settings": unreal.TextureCompressionSettings.TC_EDITOR_ICON,
        },
    )
    unreal.log(f"[PrismTextures] Done: {created} created")


main()
