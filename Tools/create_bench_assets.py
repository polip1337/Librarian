"""Creates /Game/Shelfwright/Bench/M_Bench_Emissive (procedural, license: own) for the M0c lighting spike.

  UnrealEditor-Cmd.exe Librarian.uproject -run=pythonscript -script="Tools/create_bench_assets.py" -unattended -nullrhi
The material has one vector parameter "Color" wired to Emissive Color. The bench scene reads it by path.
"""
import unreal

PACKAGE = "/Game/Shelfwright/Bench"
NAME = "M_Bench_Emissive"
PATH = PACKAGE + "/" + NAME

if unreal.EditorAssetLibrary.does_asset_exist(PATH):
    unreal.log("{} already exists; leaving it untouched.".format(PATH))
else:
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset(NAME, PACKAGE, unreal.Material, unreal.MaterialFactoryNew())
    mel = unreal.MaterialEditingLibrary
    color = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -300, 0)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(8.0, 4.0, 1.2, 1.0))
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    ok = unreal.EditorAssetLibrary.save_loaded_asset(mat)
    unreal.log("SHELFWRIGHT_BENCH_ASSETS saved={} path={}".format(ok, PATH))
    if not ok:
        raise RuntimeError("could not save " + PATH)
