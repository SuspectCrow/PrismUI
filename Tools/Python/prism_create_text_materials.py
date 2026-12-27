"""Creates the Prism UI text materials in /PrismUI/Materials: M_PrismTextGradient, M_PrismTextImage, M_PrismTextShadow,
M_PrismTextInnerShadow and M_PrismTextGradientRamp.

Run: powershell -NoProfile -ExecutionPolicy Bypass -File Tools/Scripts/Run.ps1 -Python Plugins/PrismUI/Tools/Python/prism_create_text_materials.py
Only some: add -ExtraArgs "-PrismTextMaterials=M_PrismTextGradientRamp" (names separated by commas). The materials are
lockable assets, so a run should rewrite only the ones whose graph changed.

A text material goes in a Prism Text's Material (Effects) or a Text Style's, or in any text block's Font Material. Make
a Material Instance of one of these, set its colours or image there, and give the text the instance. Slate multiplies
a text material by the text's colour, so a white text shows the material's colours as they are. Their code is
Plugins/PrismUI/Shaders/Private/PrismText.ush.

- M_PrismTextGradient: 2 to 4 colour stops along an angle. Vertical gradients follow each line exactly; horizontal ones
  go by letter order, because that is what Slate tells a text material.
- M_PrismTextImage: a texture, stretched over each line or tiled in screen pixels.
- M_PrismTextShadow: not for texts. Prism Text draws its soft, inner and long shadows with it, from a one-channel
  mask of the letters (its red channel is the opacity, inverted for an inner shadow); Slate tints the white with the
  shadow's colour.
- M_PrismTextInnerShadow: not for texts either. The font material of a Prism Text's inner shadow layer: it colours the
  letters with a texture that holds the text's inner shadows, found from the screen pixel it draws.
- M_PrismTextGradientRamp: not for texts either. The font material of a Prism Text in its Gradient colour mode: it
  finds where the pixel it draws is in the text's box (from Slate's vertex position, so a Retainer Box works too), the gradient's position there, and reads the colour from
  a one-row texture of the gradient's stops (PrismGradientRamp in C++). Prism Text sets every parameter.

Those named (all of them by default) are rebuilt, so a change to the graphs below reaches them; instances keep working
because the parameter names stay. Run it after building the PrismUI module (the image material's Mode uses one of its
enums).
"""

import re

import unreal

FOLDER = "/PrismUI/Materials"
SHADER = "/Plugin/PrismUI/Private/PrismText.ush"
GRADIENT = "M_PrismTextGradient"
IMAGE = "M_PrismTextImage"
SHADOW = "M_PrismTextShadow"
INNER = "M_PrismTextInnerShadow"
RAMP = "M_PrismTextGradientRamp"
DEFAULT_IMAGE = "/PrismUI/Textures/T_PrismStripes"
# Prism Text sets the real mask at run time; white shows the whole quad in the material editor's preview.
DEFAULT_MASK = "/Engine/EngineResources/WhiteSquareTexture"
IMAGE_MODE_ENUM = "/Script/PrismUI.EPrismTextImageMode"

GRADIENT_GROUP = "Gradient"
IMAGE_GROUP = "Image"

# (parameter, description): set by Prism Text, the mapping from a screen pixel to the inner shadows' texture.
INNER_VECTORS = [
    ("Origin", "Set by Prism Text: the texture coordinate of screen pixel 0,0 (x, y)."),
    ("PerPixel", "Set by Prism Text: how far one screen pixel right (x, y) and one down (z, w) move in the texture."),
]


def srgb_hex(hex_color):
    """A linear colour from an sRGB hex string, the way the colour picker shows it."""
    def channel(text):
        value = int(text, 16) / 255.0
        return value / 12.92 if value <= 0.04045 else ((value + 0.055) / 1.055) ** 2.4
    return unreal.LinearColor(channel(hex_color[0:2]), channel(hex_color[2:4]), channel(hex_color[4:6]), 1.0)


# The default is a gold heading, so a new instance shows something at once.
# (parameter, Custom node input, default, description)
GRADIENT_SCALARS = [
    ("Angle", "Angle", 180.0, "Direction in degrees, as in CSS: 180 is top to bottom, 90 left to right. Horizontal goes by letter order."),
    ("Stop Count", "Stops", 2.0, "How many of the stops below are used, 2 to 4."),
    ("Blend In sRGB", "BlendSrgb", 1.0, "1 mixes the colours as Figma and CSS do (in sRGB); 0 mixes them in linear light."),
]
GRADIENT_STOPS = [
    # (colour parameter, position parameter, Custom colour input, Custom position input, colour, position)
    ("Color 1", "Position 1", "Color1", "Position1", srgb_hex("FFE7A0"), 0.0),
    ("Color 2", "Position 2", "Color2", "Position2", srgb_hex("C98A1E"), 1.0),
    ("Color 3", "Position 3", "Color3", "Position3", srgb_hex("FFFFFF"), 1.0),
    ("Color 4", "Position 4", "Color4", "Position4", srgb_hex("FFFFFF"), 1.0),
]
GRADIENT_INPUTS = ["UV", "Angle", "Stops", "Color1", "Position1", "Color2", "Position2", "Color3", "Position3",
                   "Color4", "Position4", "BlendSrgb"]

IMAGE_SCALARS = [
    ("Mode", "Mode", 0.0, "Stretch: one image over each line. Tile: repeats every Tile Width x Tile Height screen pixels and stays put when the text moves.", 0, 1, IMAGE_MODE_ENUM),
    ("Tile Width", "TileWidth", 32.0, "Tile: the image's width in screen pixels.", 1, 512, None),
    ("Tile Height", "TileHeight", 32.0, "Tile: the image's height in screen pixels.", 1, 512, None),
]

# Set by Prism Text from its gradient (PrismGradientRamp::ApplyToTextMaterial) and from where it is drawn
# (PrismGradientRamp::SetTextBox). Scalars: (parameter, Custom node input, default, description, slider min, slider max)
RAMP_SCALARS = [
    ("Type", "Type", 0.0, "Set by Prism Text: 0 linear, 1 radial, 2 angular.", 0.0, 2.0),
    ("Angle", "Angle", 180.0, "Set by Prism Text: the linear direction or the angular start, in degrees as in CSS.", 0.0, 360.0),
    ("Ramp Width", "RampWidth", 1024.0, "Set by Prism Text: how many texels the Ramp texture has.", 2.0, 4096.0),
]
# Vectors: (parameter, Custom node input, default, description)
RAMP_VECTORS = [
    ("Center", "Center", (0.5, 0.5, 0.0, 0.0), "Set by Prism Text: the radial or angular centre, a share of the box (x, y)."),
    ("Radius", "Radius", (0.5, 0.5, 0.0, 0.0), "Set by Prism Text: the radial radius, a share of the box (x, y)."),
    ("Box", "Box", (0.0, 0.0, 100.0, 100.0), "Set by Prism Text: the local position of screen pixel 0,0 (x, y) and the box's size (z, w)."),
    ("Box Per Pixel", "PerPixel", (1.0, 0.0, 0.0, 1.0), "Set by Prism Text: the local step per screen pixel right (x, y) and down (z, w)."),
]

MEL = unreal.MaterialEditingLibrary
# For a font, Slate reads texture coordinate 0 from Customized UV 1 (see build_gradient_ramp). The engine's Python API
# cannot connect Customized UVs; PrismUIEditor's UPrismMaterialScripting can.
CUSTOMIZED_UV_POSITION = 1


def node(material, cls, x, y):
    expression = MEL.create_material_expression(material, cls, x, y)
    if expression is None:
        raise RuntimeError(f"[PrismText] Could not add {cls.__name__} to {material.get_name()}")
    return expression


def connect(source, output, target, input_name):
    if not MEL.connect_material_expressions(source, output, target, input_name):
        raise RuntimeError(f"[PrismText] Could not connect {source.get_name()}.{output!r} to {target.get_name()}.{input_name!r}")


def custom(material, x, y, description, code, inputs, output_type):
    expression = node(material, unreal.MaterialExpressionCustom, x, y)
    expression.set_editor_property("description", description)
    expression.set_editor_property("output_type", output_type)
    expression.set_editor_property("include_file_paths", [SHADER])
    expression.set_editor_property("code", code)
    custom_inputs = []
    for name in inputs:
        custom_input = unreal.CustomInput()
        custom_input.set_editor_property("input_name", name)
        custom_inputs.append(custom_input)
    expression.set_editor_property("inputs", custom_inputs)
    return expression


def scalar(material, name, default, group, sort, desc, x, y, low=0.0, high=1.0, enum_path=None):
    expression = node(material, unreal.MaterialExpressionScalarParameter, x, y)
    expression.set_editor_property("parameter_name", name)
    expression.set_editor_property("default_value", default)
    expression.set_editor_property("group", group)
    expression.set_editor_property("sort_priority", sort)
    expression.set_editor_property("desc", desc)
    expression.set_editor_property("slider_min", low)
    expression.set_editor_property("slider_max", high)
    if enum_path:
        enum = unreal.load_object(None, enum_path)
        if enum is None:
            raise RuntimeError(f"[PrismText] Missing enum {enum_path}: build the PrismUI module first")
        expression.set_editor_property("control_type", unreal.MaterialScalarParameterControlType.ENUMERATION)
        expression.set_editor_property("enumeration", enum)
    return expression


def output(material, color_source, color_output, opacity_source, opacity_output):
    if not MEL.connect_material_property(color_source, color_output, unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError(f"[PrismText] {material.get_name()}: could not connect Final Color")
    if not MEL.connect_material_property(opacity_source, opacity_output, unreal.MaterialProperty.MP_OPACITY):
        raise RuntimeError(f"[PrismText] {material.get_name()}: could not connect Opacity")


def delete_all(count, delete, owner):
    """Empties a graph. The engine's delete-all removes only about half the nodes per call (5.8: it deletes from the
    list it walks), and a leftover parameter with the same name as a new one makes instances set the leftover."""
    while count() > 0:
        before = count()
        delete()
        if count() >= before:
            raise RuntimeError(f"{owner}: could not delete its old nodes")


def prepare(material):
    # Slate draws text materials only from the User Interface domain.
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    delete_all(lambda: MEL.get_num_material_expressions(material),
               lambda: MEL.delete_all_material_expressions(material), f"[PrismText] {material.get_name()}")


def build_gradient(material):
    """Texture coordinate 0 and the parameters -> PrismTextGradient -> colour and opacity."""
    prepare(material)
    gradient = custom(material, -250, 0, "PrismTextGradient", f"return PrismTextGradient({', '.join(GRADIENT_INPUTS)});",
                      GRADIENT_INPUTS, unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    connect(node(material, unreal.MaterialExpressionTextureCoordinate, -800, -300), "", gradient, "UV")

    sort = 0
    row = 0
    for name, input_name, default, desc in GRADIENT_SCALARS:
        low, high = (0.0, 360.0) if name == "Angle" else ((2.0, 4.0) if name == "Stop Count" else (0.0, 1.0))
        connect(scalar(material, name, default, GRADIENT_GROUP, sort, desc, -800, row * 70 - 200, low, high), "", gradient, input_name)
        sort += 1
        row += 1
    for color_name, position_name, color_input, position_input, color, position in GRADIENT_STOPS:
        color_node = node(material, unreal.MaterialExpressionVectorParameter, -800, row * 70 - 200)
        color_node.set_editor_property("parameter_name", color_name)
        color_node.set_editor_property("default_value", color)
        color_node.set_editor_property("group", GRADIENT_GROUP)
        color_node.set_editor_property("sort_priority", sort)
        color_node.set_editor_property("desc", "Colour and opacity of this stop.")
        rgba = node(material, unreal.MaterialExpressionAppendVector, -500, row * 70 - 200)
        connect(color_node, "", rgba, "A")
        connect(color_node, "A", rgba, "B")
        connect(rgba, "", gradient, color_input)
        position_node = scalar(material, position_name, position, GRADIENT_GROUP, sort + 1,
                               "Where this stop is: 0 the start, 1 the end. Keep the stops in order.",
                               -800, row * 70 - 130)
        connect(position_node, "", gradient, position_input)
        sort += 2
        row += 2

    rgb = node(material, unreal.MaterialExpressionComponentMask, 100, -40)
    alpha = node(material, unreal.MaterialExpressionComponentMask, 100, 60)
    for channel in ("r", "g", "b", "a"):
        rgb.set_editor_property(channel, channel != "a")
        alpha.set_editor_property(channel, channel == "a")
    connect(gradient, "", rgb, "")
    connect(gradient, "", alpha, "")
    output(material, rgb, "", alpha, "")


def build_image(material):
    """Texture coordinate 0 or the screen pixel -> PrismTextImageUV -> the Image texture."""
    prepare(material)
    inputs = ["TextUV", "Mode", "TileWidth", "TileHeight"]
    uv = custom(material, -400, 0, "PrismTextImageUV",
                "return PrismTextImageUV(TextUV, Parameters.SvPosition.xy, Mode, TileWidth, TileHeight);",
                inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    connect(node(material, unreal.MaterialExpressionTextureCoordinate, -900, -200), "", uv, "TextUV")
    for sort, (name, input_name, default, desc, low, high, enum_path) in enumerate(IMAGE_SCALARS, start=1):
        connect(scalar(material, name, default, IMAGE_GROUP, sort, desc, -900, sort * 80 - 200, low, high, enum_path), "", uv, input_name)

    texture = unreal.EditorAssetLibrary.load_asset(DEFAULT_IMAGE)
    if texture is None:
        raise RuntimeError(f"[PrismText] Missing {DEFAULT_IMAGE}: run prism_create_textures.py first")
    sample = node(material, unreal.MaterialExpressionTextureSampleParameter2D, -50, 0)
    sample.set_editor_property("parameter_name", "Image")
    sample.set_editor_property("texture", texture)
    sample.set_editor_property("group", IMAGE_GROUP)
    sample.set_editor_property("sort_priority", 0)
    sample.set_editor_property("desc", "The texture drawn on the letters. Its alpha is the letters' opacity.")
    connect(uv, "", sample, "UVs")
    output(material, sample, "", sample, "A")


def build_shadow(material):
    """White, with the mask's red channel (or its inverse, for an inner shadow) as opacity. Slate tints it."""
    prepare(material)
    texture = unreal.EditorAssetLibrary.load_asset(DEFAULT_MASK)
    if texture is None:
        raise RuntimeError(f"[PrismText] Missing engine texture {DEFAULT_MASK}")
    sample = node(material, unreal.MaterialExpressionTextureSampleParameter2D, -700, 100)
    sample.set_editor_property("parameter_name", "Mask")
    sample.set_editor_property("texture", texture)
    sample.set_editor_property("desc", "Set by Prism Text: its letters, grown and blurred, in the red channel.")
    invert = scalar(material, "Invert", 0.0, "", 1, "Set by Prism Text: 1 for an inner shadow, which is the outside of the letters.", -700, 350)
    opacity = custom(material, -300, 150, "PrismTextShadowOpacity", "return PrismTextShadowOpacity(Mask, Invert);",
                     ["Mask", "Invert"], unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    connect(sample, "R", opacity, "Mask")
    connect(invert, "", opacity, "Invert")
    white = node(material, unreal.MaterialExpressionConstant3Vector, -300, -100)
    white.set_editor_property("constant", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    output(material, white, "", opacity, "")


def rgba(material, color_node, x, y):
    """A vector parameter's four channels: its default output has three."""
    append = node(material, unreal.MaterialExpressionAppendVector, x, y)
    connect(color_node, "", append, "A")
    connect(color_node, "A", append, "B")
    return append


def build_inner(material):
    """The screen pixel -> the place in the inner shadows' texture -> its colour, unpremultiplied, on the letters."""
    prepare(material)
    uv = custom(material, -400, 0, "PrismTextInnerShadowUV",
                "return PrismTextInnerShadowUV(Parameters.SvPosition.xy, Origin, PerPixel);",
                ["Origin", "PerPixel"], unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    for row, (name, desc) in enumerate(INNER_VECTORS):
        parameter = node(material, unreal.MaterialExpressionVectorParameter, -1000, row * 150 - 100)
        parameter.set_editor_property("parameter_name", name)
        parameter.set_editor_property("desc", desc)
        connect(rgba(material, parameter, -700, row * 150 - 100), "", uv, name)

    texture = unreal.EditorAssetLibrary.load_asset(DEFAULT_MASK)
    if texture is None:
        raise RuntimeError(f"[PrismText] Missing engine texture {DEFAULT_MASK}")
    sample = node(material, unreal.MaterialExpressionTextureSampleParameter2D, -100, 0)
    sample.set_editor_property("parameter_name", "Shadows")
    sample.set_editor_property("texture", texture)
    sample.set_editor_property("desc", "Set by Prism Text: the text's inner shadows, coloured, premultiplied.")
    connect(uv, "", sample, "UVs")
    visible = scalar(material, "Visible", 0.0, "", 3, "Set by Prism Text: 1 once the texture holds the shadows.", -100, 300)
    color = custom(material, 250, 0, "PrismTextInnerShadowColor", "return PrismTextInnerShadowColor(Shadows, Visible);",
                   ["Shadows", "Visible"], unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    connect(sample, "RGBA", color, "Shadows")
    connect(visible, "", color, "Visible")
    rgb = node(material, unreal.MaterialExpressionComponentMask, 550, -40)
    alpha = node(material, unreal.MaterialExpressionComponentMask, 550, 60)
    for channel in ("r", "g", "b", "a"):
        rgb.set_editor_property(channel, channel != "a")
        alpha.set_editor_property(channel, channel == "a")
    connect(color, "", rgb, "")
    connect(color, "", alpha, "")
    output(material, rgb, "", alpha, "")


def build_gradient_ramp(material):
    """Where Slate draws the pixel and the parameters -> PrismTextGradientRampUV -> the Ramp texture's colour, on the letters.

    The pixel's place is the vertex position Slate gives the vertex shader, the space the widget's geometry is in, not
    the screen pixel (SvPosition): a Retainer Box draws its content into its own texture shifted by its position, so
    the screen pixel there is not where the geometry says the letters are (the text showed only its first colour).
    Customized UV 1 carries the position to the pixel shader; for a font, Slate hands customized UV 1 to texture
    coordinate 0 and keeps UV 0 for the font atlas (SlateElementPixelShader.usf, FillTexCoords, UE 5.8).
    """
    prepare(material)
    material.set_editor_property("num_customized_u_vs", 2)
    position = custom(material, -1000, -500, "Slate position",
                      "return Parameters.WorldPosition.xy;", [], unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    if not unreal.PrismMaterialScripting.connect_customized_uv(material, position, 0, CUSTOMIZED_UV_POSITION):
        raise RuntimeError(f"[PrismText] {material.get_name()}: could not connect Customized UV {CUSTOMIZED_UV_POSITION}")
    inputs = ["Pixel", "Box", "PerPixel", "Type", "Angle", "Center", "Radius", "RampWidth", "AskForUV1"]
    uv = custom(material, -400, 0, "PrismTextGradientRampUV",
                "return PrismTextGradientRampUV(Pixel, Box, PerPixel, Type, Angle, Center.xy, Radius.xy, RampWidth);",
                inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    connect(node(material, unreal.MaterialExpressionTextureCoordinate, -700, -500), "", uv, "Pixel")
    # Not read: the material compiles a Customized UV only for texture coordinates its pixel shader asks for
    # (HLSLMaterialTranslator.cpp, UE 5.8), so it asks for coordinate 1 here, and Customized UV 1 then carries the position.
    uv1 = node(material, unreal.MaterialExpressionTextureCoordinate, -700, -420)
    uv1.set_editor_property("coordinate_index", 1)
    connect(uv1, "", uv, "AskForUV1")
    for row, (name, input_name, default, desc, low, high) in enumerate(RAMP_SCALARS):
        connect(scalar(material, name, default, "", row, desc, -1000, row * 80 - 300, low, high), "", uv, input_name)
    for row, (name, input_name, default, desc) in enumerate(RAMP_VECTORS, start=len(RAMP_SCALARS)):
        parameter = node(material, unreal.MaterialExpressionVectorParameter, -1000, row * 120 - 300)
        parameter.set_editor_property("parameter_name", name)
        parameter.set_editor_property("default_value", unreal.LinearColor(*default))
        parameter.set_editor_property("sort_priority", row)
        parameter.set_editor_property("desc", desc)
        connect(rgba(material, parameter, -700, row * 120 - 300), "", uv, input_name)

    texture = unreal.EditorAssetLibrary.load_asset(DEFAULT_MASK)
    if texture is None:
        raise RuntimeError(f"[PrismText] Missing engine texture {DEFAULT_MASK}")
    sample = node(material, unreal.MaterialExpressionTextureSampleParameter2D, -50, 0)
    sample.set_editor_property("parameter_name", "Ramp")
    sample.set_editor_property("texture", texture)
    sample.set_editor_property("desc", "Set by Prism Text: the gradient's colours in one row, shared by texts with the same stops.")
    connect(uv, "", sample, "UVs")
    output(material, sample, "", sample, "A")


def build(asset_tools, name, builder):
    path = f"{FOLDER}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = unreal.EditorAssetLibrary.load_asset(path)
    else:
        material = asset_tools.create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise RuntimeError(f"[PrismText] Could not create {path}")
    builder(material)
    errors = MEL.recompile_material(material)
    if errors:
        raise RuntimeError(f"[PrismText] {name} does not compile:\n" + "\n".join(errors))
    if not unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False):
        raise RuntimeError(f"[PrismText] Could not save {path}")
    unreal.log(f"[PrismText] Built {path}")


BUILDERS = [(GRADIENT, build_gradient), (IMAGE, build_image), (SHADOW, build_shadow), (INNER, build_inner),
            (RAMP, build_gradient_ramp)]


def requested():
    """The names given with -PrismTextMaterials=A,B on the command line; all of them without it."""
    known = [name for name, _ in BUILDERS]
    match = re.search(r"-PrismTextMaterials=([\w,]+)", unreal.SystemLibrary.get_command_line())
    if not match:
        return known
    names = [name for name in match.group(1).split(",") if name]
    unknown = [name for name in names if name not in known]
    if unknown:
        raise RuntimeError(f"[PrismText] Unknown materials {unknown}; these exist: {known}")
    return names


def main():
    unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([FOLDER, "/PrismUI/Textures"], True)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    names = requested()
    for name, builder in BUILDERS:
        if name in names:
            build(asset_tools, name, builder)


main()
