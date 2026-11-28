"""Creates /Game/Shelfwright/Maps/L_Empty, a blank level (no actors beyond engine defaults).

Run headless on the Windows PC (UE 5.8, PythonScriptPlugin enabled):
  UnrealEditor-Cmd.exe Librarian.uproject -run=pythonscript -script="Tools/create_empty_map.py" -unattended -nullrhi
Source of truth for the map is this script; the .umap is an `own` asset stored in Git LFS.
"""
import unreal

MAP_PATH = "/Game/Shelfwright/Maps/L_Empty"

if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
    unreal.log("L_Empty already exists; leaving it untouched.")
else:
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    ok = unreal.EditorLoadingAndSavingUtils.save_map(world, MAP_PATH)
    unreal.log("SHELFWRIGHT_EMPTY_MAP saved={} path={}".format(ok, MAP_PATH))
    if not ok:
        raise RuntimeError("save_map failed for " + MAP_PATH)
