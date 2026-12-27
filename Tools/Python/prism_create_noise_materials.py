"""Creates the Prism UI noise function, material and ready-made instances in /PrismUI/Materials.

Run: powershell -NoProfile -ExecutionPolicy Bypass -File Tools/Scripts/Run.ps1 -Python Plugins/PrismUI/Tools/Python/prism_create_noise_materials.py

MF_PrismNoise is the noise as a material function, for a game's own materials: its inputs are UV, Time and every noise
setting (an input left unconnected takes M_PrismNoise's default), its outputs Color, Opacity and Value (the noise
0..1). Its code is Plugins/PrismUI/Shaders/Private/PrismNoise.ush, included by one Custom node.

M_PrismNoise is a User Interface material built on MF_PrismNoise: put it, or an instance of it, in an Image fill of a
Prism shape. UV 0..1 is one tile, so with Image Fit Tile the noise repeats once per Image Size, and a texture baked
from it (Content Browser > Bake to Prism Texture) tiles without a seam. Offset and Pan Speed move the noise inside the
tile; it still tiles. The Image fill's Color, Opacity and Color Adjust tint the result.

Both are rebuilt on every run, so a change to the graphs below reaches them; the instances keep working because the
parameter names stay. An instance that already exists is left alone: delete it in the editor to make it again.
"""

import unreal

FOLDER = "/PrismUI/Materials"
FUNCTION = "MF_PrismNoise"
MATERIAL = "M_PrismNoise"
SHADER = "/Plugin/PrismUI/Private/PrismNoise.ush"

# (name, Custom node input, default, group, description, slider min, slider max, enum shown as a list)
# The name is both the function input's and the material parameter's.
SCALARS = [
    ("Type", "Type", 2.0, "Noise", "White, Value (tricubic), Perlin, Simplex, Worley or Spots.", 0, 5, "/Script/PrismUI.EPrismNoiseType"),
    ("Scale", "Scale", 4.0, "Noise", "Cells across one tile (White: grains). Rounded to a whole number, Simplex to an even one.", 1, 64, None),
    ("Octaves", "Octaves", 1.0, "Noise", "Layers of finer noise added on top, 1 to 8.", 1, 8, None),
    ("Lacunarity", "Lacunarity", 2.0, "Noise", "How much finer each octave is than the one before.", 1, 4, None),
    ("Gain", "Gain", 0.5, "Noise", "How much weaker each octave is than the one before.", 0, 1, None),
    ("Seed", "Seed", 0.0, "Noise", "Another whole number gives another pattern with the same settings.", 0, 1000, None),
    ("Jitter", "Jitter", 1.0, "Cells", "Worley and Spots: how far the points stray from the cell centres (0 is a regular grid).", 0, 1, None),
    ("Worley Output", "WorleyOutput", 0.0, "Cells", "Worley: Cells (dark at each point) or Edges (dark where cells meet).", 0, 1, "/Script/PrismUI.EPrismNoiseWorleyOutput"),
    ("Spot Size", "SpotSize", 0.6, "Cells", "Spots: the largest diameter, as a share of a cell.", 0, 1, None),
    ("Spot Variation", "SpotVariation", 0.5, "Cells", "Spots: how much smaller some spots are (0: all the same size).", 0, 1, None),
    ("Softness", "Softness", 0.2, "Cells", "Spots: the share of the radius that fades out.", 0, 1, None),
    ("Contrast", "Contrast", 1.0, "Look", "Above 1 pushes values away from the middle, below 1 towards it.", 0, 4, None),
    ("Invert", "Invert", 0.0, "Look", "1 swaps dark and light.", 0, 1, None),
    ("Color Mode", "Mode", 0.0, "Look", "Two Colors (Color A to Color B) or Grain (lightens and darkens what is below).", 0, 1, "/Script/PrismUI.EPrismNoiseColorMode"),
    ("Speed", "Speed", 0.0, "Motion", "Movement per second; 0 is still. A baked texture is always still.", 0, 4, None),
]

# (name, Custom node input, default, group, description)
VECTORS = [
    ("Color A", "ColorA", unreal.LinearColor(0.0, 0.0, 0.0, 1.0), "Look", "Two Colors: colour and opacity where the noise is 0."),
    ("Color B", "ColorB", unreal.LinearColor(1.0, 1.0, 1.0, 1.0), "Look", "Two Colors: colour and opacity where the noise is 1."),
]

# M_PrismNoise only: where the tile starts and how fast it slides. Whole tiles leave the pattern as it is.
# (parameter, Custom node input, default, description)
POSITION_GROUP = "Position"
POSITION = [
    ("Offset X", "OffsetX", 0.0, "Moves the noise right by this many tiles (0.5 is half a tile)."),
    ("Offset Y", "OffsetY", 0.0, "Moves the noise down by this many tiles."),
    ("Pan Speed X", "PanX", 0.0, "Tiles per second the noise slides right (negative: left). The noise keeps tiling."),
    ("Pan Speed Y", "PanY", 0.0, "Tiles per second the noise slides down (negative: up)."),
]

# The function's Custom node: its inputs, then the code. The colour comes back as float4, the noise in Value.
NOISE_INPUTS = ["UV", "Time"] + [entry[1] for entry in SCALARS] + [entry[1] for entry in VECTORS]
NOISE_CODE = (
    "Value = PrismNoiseValue01(UV, Time, Type, Scale, Octaves, Lacunarity, Gain, Seed, Jitter, SpotSize, "
    "SpotVariation, Softness, WorleyOutput, Contrast, Invert, Speed);\n"
    "return PrismNoiseColor(Value, Mode, ColorA.rgb, ColorA.a, ColorB.rgb, ColorB.a);"
)

# Ready-made instances: name -> parameter values that differ from the material's.
INSTANCES = {
    "MI_PrismNoise_Grain": {"Type": 0, "Scale": 128, "Color Mode": 1},
    "MI_PrismNoise_Value": {"Type": 1, "Scale": 4, "Octaves": 4, "Contrast": 1.5},
    "MI_PrismNoise_Perlin": {"Type": 2, "Scale": 4, "Octaves": 4, "Contrast": 1.5},
    "MI_PrismNoise_Simplex": {"Type": 3, "Scale": 4, "Octaves": 4, "Contrast": 1.5},
    "MI_PrismNoise_Worley": {"Type": 4, "Scale": 6},
    "MI_PrismNoise_WorleyEdges": {"Type": 4, "Scale": 6, "Worley Output": 1, "Contrast": 1.5},
    "MI_PrismNoise_Spots": {"Type": 5, "Scale": 6},
}

MEL = unreal.MaterialEditingLibrary


def material_node(material, cls, x, y):
    node = MEL.create_material_expression(material, cls, x, y)
    if node is None:
        raise RuntimeError(f"[PrismNoise] Could not add {cls.__name__} to {material.get_name()}")
    return node


def function_node(function, cls, x, y):
    node = MEL.create_material_expression_in_function(function, cls, x, y)
    if node is None:
        raise RuntimeError(f"[PrismNoise] Could not add {cls.__name__} to {function.get_name()}")
    return node


def connect(source, output, target, input_name):
    if not MEL.connect_material_expressions(source, output, target, input_name):
        raise RuntimeError(f"[PrismNoise] Could not connect {source.get_name()}.{output!r} to {target.get_name()}.{input_name!r}")


def custom_node(node, description, code, inputs, output_type, extra_outputs=()):
    node.set_editor_property("description", description)
    node.set_editor_property("output_type", output_type)
    node.set_editor_property("include_file_paths", [SHADER])
    node.set_editor_property("code", code)
    custom_inputs = []
    for name in inputs:
        custom_input = unreal.CustomInput()
        custom_input.set_editor_property("input_name", name)
        custom_inputs.append(custom_input)
    node.set_editor_property("inputs", custom_inputs)
    outputs = []
    for name, kind in extra_outputs:
        output = unreal.CustomOutput()
        output.set_editor_property("output_name", name)
        output.set_editor_property("output_type", kind)
        outputs.append(output)
    node.set_editor_property("additional_outputs", outputs)


def mask(owner_node, owner, x, y, channels):
    node = owner_node(owner, unreal.MaterialExpressionComponentMask, x, y)
    for channel in ("r", "g", "b", "a"):
        node.set_editor_property(channel, channel in channels)
    return node


def vector4f(x, y=0.0, z=0.0, w=0.0):
    """unreal.Vector4f takes no constructor arguments in 5.8: set its fields one by one."""
    value = unreal.Vector4f()
    for field, component in (("x", x), ("y", y), ("z", z), ("w", w)):
        value.set_editor_property(field, component)
    return value


def function_input(function, name, kind, x, y, sort, description, preview_value=None, preview_node=None):
    """An optional input: unconnected, it takes its preview (a node, or a constant value)."""
    node = function_node(function, unreal.MaterialExpressionFunctionInput, x, y)
    node.set_editor_property("input_name", name)
    node.set_editor_property("input_type", kind)
    node.set_editor_property("sort_priority", sort)
    node.set_editor_property("description", description)
    node.set_editor_property("use_preview_value_as_default", True)
    if preview_value is not None:
        node.set_editor_property("preview_value", preview_value)
    if preview_node is not None:
        connect(preview_node, "", node, "Preview")
    return node


def function_output(function, name, x, y, sort, description, source, source_output=""):
    node = function_node(function, unreal.MaterialExpressionFunctionOutput, x, y)
    node.set_editor_property("output_name", name)
    node.set_editor_property("sort_priority", sort)
    node.set_editor_property("description", description)
    connect(source, source_output, node, "")


def delete_all(count, delete, owner):
    """Empties a graph. The engine's delete-all removes only about half the nodes per call (5.8: it deletes from the
    list it walks), and a leftover parameter with the same name as a new one makes instances set the leftover."""
    while count() > 0:
        before = count()
        delete()
        if count() >= before:
            raise RuntimeError(f"{owner}: could not delete its old nodes")


def build_function(function):
    """Inputs -> one Custom node (PrismNoiseValue01, PrismNoiseColor) -> Color, Opacity and Value."""
    delete_all(lambda: MEL.get_num_material_expressions_in_function(function),
               lambda: MEL.delete_all_material_expressions_in_function(function), f"[PrismNoise] {function.get_name()}")
    function.set_editor_property("description",
        "Prism UI noise. UV 0..1 is one tile and every type tiles there. Unconnected inputs take M_PrismNoise's defaults.")
    function.set_editor_property("expose_to_library", True)
    function.set_editor_property("library_categories_text", [unreal.Text("Prism UI")])

    custom = function_node(function, unreal.MaterialExpressionCustom, -200, 0)
    custom_node(custom, "PrismNoise", NOISE_CODE, NOISE_INPUTS, unreal.CustomMaterialOutputType.CMOT_FLOAT4,
                [("Value", unreal.CustomMaterialOutputType.CMOT_FLOAT1)])

    uv_preview = function_node(function, unreal.MaterialExpressionTextureCoordinate, -900, -260)
    time_preview = function_node(function, unreal.MaterialExpressionTime, -900, -160)
    uv = function_input(function, "UV", unreal.FunctionInputType.FUNCTION_INPUT_VECTOR2, -600, -260, 0,
                        "Where to sample, in tiles: 0..1 is one tile. Unconnected: texture coordinate 0.", preview_node=uv_preview)
    time = function_input(function, "Time", unreal.FunctionInputType.FUNCTION_INPUT_SCALAR, -600, -160, 1,
                          "Seconds, for Speed. Unconnected: the material's time.", preview_node=time_preview)
    connect(uv, "", custom, "UV")
    connect(time, "", custom, "Time")

    sort = 2
    for name, input_name, default, _group, desc, _low, _high, _enum in SCALARS:
        node = function_input(function, name, unreal.FunctionInputType.FUNCTION_INPUT_SCALAR, -600, sort * 80 - 160,
                              sort, desc, preview_value=vector4f(default))
        connect(node, "", custom, input_name)
        sort += 1
    for name, input_name, default, _group, desc in VECTORS:
        node = function_input(function, name, unreal.FunctionInputType.FUNCTION_INPUT_VECTOR4, -600, sort * 80 - 160,
                              sort, desc + " RGB and alpha.",
                              preview_value=vector4f(default.r, default.g, default.b, default.a))
        connect(node, "", custom, input_name)
        sort += 1

    rgb = mask(function_node, function, 150, -80, "rgb")
    alpha = mask(function_node, function, 150, 40, "a")
    connect(custom, "", rgb, "")
    connect(custom, "", alpha, "")
    function_output(function, "Color", 400, -80, 0, "The noise in Color Mode's colours.", rgb)
    function_output(function, "Opacity", 400, 40, 1, "The noise colour's opacity.", alpha)
    function_output(function, "Value", 400, 160, 2, "The noise itself, 0..1, after Contrast and Invert.", custom, "Value")
    MEL.update_material_function(function)


def scalar_parameter(material, name, default, group, sort, desc, low, high, x, y, enum_path=None):
    node = material_node(material, unreal.MaterialExpressionScalarParameter, x, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", default)
    node.set_editor_property("group", group)
    node.set_editor_property("sort_priority", sort)
    node.set_editor_property("desc", desc)
    node.set_editor_property("slider_min", low)
    node.set_editor_property("slider_max", high)
    if enum_path:
        enum = unreal.load_object(None, enum_path)
        if enum is None:
            raise RuntimeError(f"[PrismNoise] Missing enum {enum_path}: build the PrismUI module first")
        node.set_editor_property("control_type", unreal.MaterialScalarParameterControlType.ENUMERATION)
        node.set_editor_property("enumeration", enum)
    return node


def build_material(material, function):
    """Parameters -> MF_PrismNoise (UV moved by Offset and Pan Speed) -> times the vertex colour (the fill's tint)."""
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    delete_all(lambda: MEL.get_num_material_expressions(material),
               lambda: MEL.delete_all_material_expressions(material), f"[PrismNoise] {material.get_name()}")

    call = material_node(material, unreal.MaterialExpressionMaterialFunctionCall, -250, 0)
    if not call.set_material_function(function):
        raise RuntimeError("[PrismNoise] Could not use MF_PrismNoise in M_PrismNoise")

    texcoord = material_node(material, unreal.MaterialExpressionTextureCoordinate, -1100, -400)
    time = material_node(material, unreal.MaterialExpressionTime, -1100, -320)
    uv = material_node(material, unreal.MaterialExpressionCustom, -600, -360)
    uv.set_editor_property("description", "PrismNoiseUV")
    uv.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    # Subtracted: what was drawn at UV is then drawn Offset further on, so a positive value moves the noise right or down.
    # The pan keeps only its part of a tile: the noise repeats every tile, and a small number keeps its precision after
    # hours of play, where Pan * Time alone would make the noise jump and shimmer.
    uv.set_editor_property("code", "return UV - float2(OffsetX, OffsetY) - frac(float2(PanX, PanY) * Time);")
    uv_inputs = []
    for name in ["UV", "Time"] + [entry[1] for entry in POSITION]:
        custom_input = unreal.CustomInput()
        custom_input.set_editor_property("input_name", name)
        uv_inputs.append(custom_input)
    uv.set_editor_property("inputs", uv_inputs)
    connect(texcoord, "", uv, "UV")
    connect(time, "", uv, "Time")
    connect(uv, "", call, "UV")
    connect(time, "", call, "Time")

    sort = 0
    row = 0
    for name, _input_name, default, group, desc, low, high, enum_path in SCALARS:
        node = scalar_parameter(material, name, default, group, sort, desc, low, high, -1100, row * 70, enum_path)
        connect(node, "", call, name)
        sort += 1
        row += 1

    for name, _input_name, default, group, desc in VECTORS:
        node = material_node(material, unreal.MaterialExpressionVectorParameter, -1100, row * 70)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", default)
        node.set_editor_property("group", group)
        node.set_editor_property("sort_priority", sort)
        node.set_editor_property("desc", desc)
        # The function takes RGB and alpha as one float4.
        rgba = material_node(material, unreal.MaterialExpressionAppendVector, -700, row * 70)
        connect(node, "", rgba, "A")
        connect(node, "A", rgba, "B")
        connect(rgba, "", call, name)
        sort += 1
        row += 2

    for name, input_name, default, desc in POSITION:
        node = scalar_parameter(material, name, default, POSITION_GROUP, sort, desc, -2, 2, -1100, row * 70)
        connect(node, "", uv, input_name)
        sort += 1
        row += 1

    tint = material_node(material, unreal.MaterialExpressionVertexColor, 0, 200)
    color = material_node(material, unreal.MaterialExpressionMultiply, 250, -60)
    opacity = material_node(material, unreal.MaterialExpressionMultiply, 250, 60)
    connect(call, "Color", color, "A")
    connect(tint, "", color, "B")
    connect(call, "Opacity", opacity, "A")
    connect(tint, "A", opacity, "B")
    if not MEL.connect_material_property(color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("[PrismNoise] Could not connect Final Color")
    if not MEL.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY):
        raise RuntimeError("[PrismNoise] Could not connect Opacity")


def load_or_create(asset_tools, name, asset_class, factory):
    path = f"{FOLDER}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        asset = unreal.EditorAssetLibrary.load_asset(path)
    else:
        asset = asset_tools.create_asset(name, FOLDER, asset_class, factory)
    if asset is None:
        raise RuntimeError(f"[PrismNoise] Could not create {path}")
    return asset


def save(path):
    if not unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False):
        raise RuntimeError(f"[PrismNoise] Could not save {path}")


def main():
    unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([FOLDER], True)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

    function = load_or_create(asset_tools, FUNCTION, unreal.MaterialFunction, unreal.MaterialFunctionFactoryNew())
    build_function(function)
    save(f"{FOLDER}/{FUNCTION}")
    unreal.log(f"[PrismNoise] Built {FOLDER}/{FUNCTION}")

    material = load_or_create(asset_tools, MATERIAL, unreal.Material, unreal.MaterialFactoryNew())
    build_material(material, function)
    errors = MEL.recompile_material(material)
    if errors:
        raise RuntimeError("[PrismNoise] M_PrismNoise does not compile:\n" + "\n".join(errors))
    save(f"{FOLDER}/{MATERIAL}")
    unreal.log(f"[PrismNoise] Built {FOLDER}/{MATERIAL}")

    created = 0
    for name, values in INSTANCES.items():
        instance_path = f"{FOLDER}/{name}"
        if unreal.EditorAssetLibrary.does_asset_exist(instance_path):
            unreal.log_warning(f"[PrismNoise] {instance_path} exists; left alone")
            continue
        instance = asset_tools.create_asset(name, FOLDER, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        if instance is None:
            raise RuntimeError(f"[PrismNoise] Could not create {instance_path}")
        MEL.set_material_instance_parent(instance, material)
        for parameter, value in values.items():
            # The engine's setter returns False even when it worked (5.8), so read the value back instead.
            MEL.set_material_instance_scalar_parameter_value(instance, parameter, float(value))
            if MEL.get_material_instance_scalar_parameter_value(instance, parameter) != float(value):
                raise RuntimeError(f"[PrismNoise] {name}: could not set {parameter}")
        MEL.update_material_instance(instance)
        save(instance_path)
        created += 1
    unreal.log(f"[PrismNoise] Done: {created} instance(s) created")


main()
