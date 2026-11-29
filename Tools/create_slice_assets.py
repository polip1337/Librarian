"""Creates the M2 assets (procedural, license: own): M_Book_Basic, MI_Slice_Floor, MI_Slice_Wall, the map L_Slice,
the M3 hall map L_Books, and the M4a greybox map L_Library.

  UnrealEditor-Cmd.exe Librarian.uproject -run=pythonscript -script="Tools/create_slice_assets.py" -unattended -nullrhi

Idempotent for the material instances; the map is rebuilt every run (it is generated, not hand edited).
M_Book_Basic: vector parameter "Color" -> Base Color. Emissive = Color * saturate((max channel - 0.9) * 10) * 3, so only the
row marker and the gold hints (a channel at 1.0) glow; ordinary covers (max channel <= 0.8) do not.
"""
import random
import unreal

HALL_SUN_LUX = 8.0   # outdoor hall: sun and sky, fixed exposure tuned by eye
HALL_EV100 = 3.0
EXPOSURE_EV100 = 7.0  # fixed exposure; a 4000 cd lamp lights a room to about EV 7 to 8
MAT_PKG = "/Game/Shelfwright/Books"
MAP_PKG = "/Game/Shelfwright/Maps"
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary


def expr(mat, cls, x, y):
    return mel.create_material_expression(mat, cls, x, y)


def build_book_material():
    path = MAT_PKG + "/M_Book_Basic"
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    mat = tools.create_asset("M_Book_Basic", MAT_PKG, unreal.Material, unreal.MaterialFactoryNew())
    color = expr(mat, unreal.MaterialExpressionVectorParameter, -900, 0)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(0.2, 0.2, 0.22, 1.0))
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)

    chans = []
    for i, c in enumerate("rgb"):
        m = expr(mat, unreal.MaterialExpressionComponentMask, -700, 200 + i * 80)
        for k in "rgba":
            m.set_editor_property(k, k == c)
        mel.connect_material_expressions(color, "", m, "")
        chans.append(m)
    max1 = expr(mat, unreal.MaterialExpressionMax, -540, 220)
    mel.connect_material_expressions(chans[0], "", max1, "A")
    mel.connect_material_expressions(chans[1], "", max1, "B")
    max2 = expr(mat, unreal.MaterialExpressionMax, -400, 260)
    mel.connect_material_expressions(max1, "", max2, "A")
    mel.connect_material_expressions(chans[2], "", max2, "B")
    sub = expr(mat, unreal.MaterialExpressionSubtract, -280, 260)
    sub.set_editor_property("const_b", 0.9)
    mel.connect_material_expressions(max2, "", sub, "A")
    mul10 = expr(mat, unreal.MaterialExpressionMultiply, -160, 260)
    mul10.set_editor_property("const_b", 10.0)
    mel.connect_material_expressions(sub, "", mul10, "A")
    sat = expr(mat, unreal.MaterialExpressionSaturate, -40, 260)
    mel.connect_material_expressions(mul10, "", sat, "")
    mul3 = expr(mat, unreal.MaterialExpressionMultiply, 80, 260)
    mul3.set_editor_property("const_b", 3.0)
    mel.connect_material_expressions(sat, "", mul3, "A")
    final = expr(mat, unreal.MaterialExpressionMultiply, 200, 120)
    mel.connect_material_expressions(color, "", final, "A")
    mel.connect_material_expressions(mul3, "", final, "B")
    mel.connect_material_property(final, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    rough = expr(mat, unreal.MaterialExpressionConstant, -300, -150)
    rough.set_editor_property("r", 0.75)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mat)
    ok = eal.save_loaded_asset(mat)
    unreal.log("SHELFWRIGHT_SLICE_ASSETS material saved={}".format(ok))
    if not ok:
        raise RuntimeError("could not save M_Book_Basic")
    return mat


def build_ism_material():
    """M_Book_ISM: Base Color from per-instance custom data floats 0..2 (RGB). Used by the far-book instanced mesh (M3)."""
    path = MAT_PKG + "/M_Book_ISM"
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    mat = tools.create_asset("M_Book_ISM", MAT_PKG, unreal.Material, unreal.MaterialFactoryNew())
    cd = expr(mat, unreal.MaterialExpressionPerInstanceCustomData3Vector, -400, 0)
    cd.set_editor_property("data_index", 0)
    cd.set_editor_property("const_default_value", unreal.LinearColor(0.2, 0.2, 0.22, 1.0))
    mel.connect_material_property(cd, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = expr(mat, unreal.MaterialExpressionConstant, -300, -150)
    rough.set_editor_property("r", 0.75)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mat)
    ok = eal.save_loaded_asset(mat)
    unreal.log("SHELFWRIGHT_SLICE_ASSETS M_Book_ISM saved={}".format(ok))
    if not ok:
        raise RuntimeError("could not save M_Book_ISM")
    return mat

def ensure_instanced_usage(mat):
    """Materials drawn by instanced static meshes need this usage flag saved in the asset (a cooked build cannot compile it)."""
    if not mat.get_editor_property("used_with_instanced_static_meshes"):
        mat.set_editor_property("used_with_instanced_static_meshes", True)
        mel.recompile_material(mat)
        ok = eal.save_loaded_asset(mat)
        unreal.log("SHELFWRIGHT_SLICE_ASSETS {} usage flag saved={}".format(mat.get_name(), ok))
        if not ok:
            raise RuntimeError("could not save " + mat.get_name())

def build_instance(name, parent, rgb):
    path = MAT_PKG + "/" + name
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    mi = tools.create_asset(name, MAT_PKG, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", parent)
    mel.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    ok = eal.save_loaded_asset(mi)
    unreal.log("SHELFWRIGHT_SLICE_ASSETS {} saved={}".format(name, ok))
    return mi


def spawn_cube(label, loc, scale, mat):
    a = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*loc))
    a.set_actor_label(label)
    comp = a.static_mesh_component
    comp.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Cube.Cube"))
    a.set_actor_scale3d(unreal.Vector(*scale))
    comp.set_material(0, mat)
    return a


def build_map(floor_mat, wall_mat, wood_mat):
    unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    # Room: 1000 x 800 cm inside, 300 cm tall.
    spawn_cube("Floor", (0, 0, -5), (11.0, 9.0, 0.1), floor_mat)
    spawn_cube("Ceiling", (0, 0, 305), (11.0, 9.0, 0.1), wall_mat)
    spawn_cube("WallN", (0, 410, 150), (11.0, 0.2, 3.0), wall_mat)
    spawn_cube("WallS", (0, -410, 150), (11.0, 0.2, 3.0), wall_mat)
    spawn_cube("WallE", (510, 0, 150), (0.2, 9.0, 3.0), wall_mat)
    spawn_cube("WallW", (-510, 0, 150), (0.2, 9.0, 3.0), wall_mat)
    # Table under the starter row. Its top is at z = 90.
    spawn_cube("RowTable", (-460, 0, 45), (0.5, 0.9, 0.9), wood_mat)

    row = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.ShelfRow, unreal.Vector(-450, 25, 90))
    row.set_actor_label("Row_Z1-1A-B01-R1")
    row.set_editor_property("row_id", "Z1-1A-B01-R1")

    rnd = random.Random(2026)
    spots = []
    for i in range(10):
        while True:
            x, y = rnd.uniform(-150, 380), rnd.uniform(-320, 320)
            if all((x - sx) ** 2 + (y - sy) ** 2 > 60 ** 2 for sx, sy in spots):
                spots.append((x, y))
                break
    order = list(range(1, 11))
    rnd.shuffle(order)
    for (x, y), vol in zip(spots, order):
        b = unreal.EditorLevelLibrary.spawn_actor_from_class(
            unreal.Book, unreal.Vector(x, y, 16), unreal.Rotator(0, 0, rnd.uniform(0, 360)))
        b.set_actor_label("Book_S001_V{:02d}".format(vol))
        bid = unreal.BookId()
        bid.set_editor_property("series_id", "S001")
        bid.set_editor_property("volume", vol)
        b.set_editor_property("book_id", bid)

    ps = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(380, 0, 100), unreal.Rotator(0, 0, 180))
    ps.set_actor_label("PlayerStart")

    for i, (lx, ly) in enumerate([(-200, -200), (-200, 200), (150, 0), (350, -250), (350, 250)]):
        pl = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.PointLight, unreal.Vector(lx, ly, 270))
        pl.set_actor_label("Light{}".format(i))
        pl.point_light_component.set_editor_property("intensity", 4000.0)
        pl.point_light_component.set_editor_property("light_color", unreal.Color(255, 214, 160, 255))
        pl.point_light_component.set_editor_property("attenuation_radius", 900.0)
    ppv = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 150))
    ppv.set_actor_label("Exposure")
    ppv.set_editor_property("unbound", True)
    s = ppv.get_editor_property("settings")
    s.set_editor_property("override_auto_exposure_min_brightness", True)
    s.set_editor_property("override_auto_exposure_max_brightness", True)
    s.set_editor_property("auto_exposure_min_brightness", EXPOSURE_EV100)
    s.set_editor_property("auto_exposure_max_brightness", EXPOSURE_EV100)
    ppv.set_editor_property("settings", s)

    world = unreal.EditorLevelLibrary.get_editor_world()
    ws = world.get_world_settings()
    ws.set_editor_property("default_game_mode", unreal.ShelfwrightGameMode)

    path = MAP_PKG + "/L_Slice"
    ok = unreal.EditorLoadingAndSavingUtils.save_map(world, path)
    unreal.log("SHELFWRIGHT_SLICE_ASSETS map saved={} path={}".format(ok, path))
    if not ok:
        raise RuntimeError("could not save map")


def build_hall_map(floor_mat):
    """L_Books (M3): an open floor, sun and sky, one ABookHall that spawns 400 rows and 3,072 loose books at run time."""
    unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    spawn_cube("Floor", (-2700, 2700, -5), (66.0, 66.0, 0.1), floor_mat)
    hall = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.BookHall, unreal.Vector(0, 0, 0))
    hall.set_actor_label("BookHall")
    ps = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(900, 2700, 100), unreal.Rotator(0, 0, 180))
    ps.set_actor_label("PlayerStart")
    sun = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1000), unreal.Rotator(0, -50, 30))
    sun.set_actor_label("Sun")
    sun.light_component.set_editor_property("intensity", HALL_SUN_LUX)
    sun.light_component.set_editor_property("atmosphere_sun_light", True)
    unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0)).set_actor_label("SkyAtmosphere")
    sky = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 500))
    sky.set_actor_label("SkyLight")
    sky.light_component.set_editor_property("real_time_capture", True)
    ppv = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 150))
    ppv.set_actor_label("Exposure")
    ppv.set_editor_property("unbound", True)
    s = ppv.get_editor_property("settings")
    s.set_editor_property("override_auto_exposure_min_brightness", True)
    s.set_editor_property("override_auto_exposure_max_brightness", True)
    s.set_editor_property("auto_exposure_min_brightness", HALL_EV100)
    s.set_editor_property("auto_exposure_max_brightness", HALL_EV100)
    ppv.set_editor_property("settings", s)
    world = unreal.EditorLevelLibrary.get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.ShelfwrightGameMode)
    path = MAP_PKG + "/L_Books"
    ok = unreal.EditorLoadingAndSavingUtils.save_map(world, path)
    unreal.log("SHELFWRIGHT_SLICE_ASSETS map saved={} path={}".format(ok, path))
    if not ok:
        raise RuntimeError("could not save L_Books")


def build_library_map():
    """L_Library (M4a): one ALibraryLayout at the origin. Floors, rows and gates spawn from placement at play."""
    unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    layout = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.LibraryLayout, unreal.Vector(0, 0, 0))
    layout.set_actor_label("LibraryLayout")
    # Yaw 0 faces world +X.
    ps = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.PlayerStart, unreal.Vector(200, 0, 120), unreal.Rotator(0, 0, 0))
    ps.set_actor_label("PlayerStart")
    sun = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.DirectionalLight, unreal.Vector(0, 0, 1000), unreal.Rotator(0, -50, 30))
    sun.set_actor_label("Sun")
    sun.light_component.set_editor_property("intensity", HALL_SUN_LUX)
    sun.light_component.set_editor_property("atmosphere_sun_light", True)
    unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0)).set_actor_label("SkyAtmosphere")
    sky = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 500))
    sky.set_actor_label("SkyLight")
    sky.light_component.set_editor_property("real_time_capture", True)
    ppv = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 150))
    ppv.set_actor_label("Exposure")
    ppv.set_editor_property("unbound", True)
    s = ppv.get_editor_property("settings")
    s.set_editor_property("override_auto_exposure_min_brightness", True)
    s.set_editor_property("override_auto_exposure_max_brightness", True)
    s.set_editor_property("auto_exposure_min_brightness", HALL_EV100)
    s.set_editor_property("auto_exposure_max_brightness", HALL_EV100)
    ppv.set_editor_property("settings", s)
    world = unreal.EditorLevelLibrary.get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.ShelfwrightGameMode)
    path = MAP_PKG + "/L_Library"
    ok = unreal.EditorLoadingAndSavingUtils.save_map(world, path)
    unreal.log("SHELFWRIGHT_SLICE_ASSETS map saved={} path={}".format(ok, path))
    if not ok:
        raise RuntimeError("could not save L_Library")

base = build_book_material()
ensure_instanced_usage(base)
ensure_instanced_usage(build_ism_material())
floor_mi = build_instance("MI_Slice_Floor", base, (0.13, 0.08, 0.05))
wall_mi = build_instance("MI_Slice_Wall", base, (0.30, 0.26, 0.22))
wood_mi = build_instance("MI_Slice_Wood", base, (0.20, 0.10, 0.04))
build_map(floor_mi, wall_mi, wood_mi)
build_hall_map(floor_mi)
build_library_map()
