"""Builds the M7b MetaSound bed and Niagara systems (license: own).

  UnrealEditor-Cmd.exe Librarian.uproject -run=pythonscript -script="Tools/create_atmosphere_assets.py" -unattended -nullrhi

The MetaSound graph reads Completion, Reverb, Music, Ambience, ZonePitch and Chime.
Niagara systems are empty systems generated with NiagaraSystemFactoryNew. No engine template is copied.
"""
import unreal

AUDIO = "/Game/Shelfwright/Audio"
FX = "/Game/Shelfwright/FX"
eal = unreal.EditorAssetLibrary


def log(message):
    unreal.log("SHELFWRIGHT_ATMOSPHERE " + message)


def succeeded(result):
    return result == unreal.MetaSoundBuilderResult.SUCCEEDED


def call(func, *args):
    """Blueprint calls with an exec result pin return (value, result) or just result."""
    out = func(*args)
    if isinstance(out, tuple):
        return out
    return (out,)


def build_bed():
    path = AUDIO + "/MS_LibraryBed"
    if eal.does_asset_exist(path):
        log("bed exists")
        return eal.load_asset(path)
    eal.make_directory(AUDIO)
    subsystem = unreal.get_engine_subsystem(unreal.MetaSoundBuilderSubsystem)
    editor = unreal.get_editor_subsystem(unreal.MetaSoundEditorSubsystem)
    built = call(
        subsystem.create_source_builder,
        "SWLibraryBed",
        unreal.MetaSoundOutputAudioFormat.MONO,
        False)
    builder = built[0]
    audio_outs = built[3] if len(built) > 3 else []
    result = built[-1]
    if not succeeded(result) or builder is None:
        raise RuntimeError("create_source_builder failed: {}".format(built))
    log("audio outs {}".format(len(audio_outs) if audio_outs else 0))

    def lit(value):
        return call(subsystem.create_float_meta_sound_literal, float(value))[0]

    def add_input(name, default):
        handle, pin = call(builder.add_graph_input_node, name, "Float", lit(default), False)[:2]
        if not succeeded(pin):
            raise RuntimeError("input {} failed: {}".format(name, pin))
        return handle

    completion = add_input("Completion", 0.0)
    reverb = add_input("Reverb", 0.15)
    music = add_input("Music", 0.25)
    ambience = add_input("Ambience", 0.45)
    pitch = add_input("ZonePitch", 1.0)
    chime = add_input("Chime", 0.0)

    def node(namespace, name, variant="Audio"):
        class_name = unreal.MetasoundFrontendClassName()
        class_name.set_editor_property("namespace", namespace)
        class_name.set_editor_property("name", name)
        class_name.set_editor_property("variant", variant)
        handle, pin = call(builder.add_node_by_class_name, class_name, 1)[:2]
        if not succeeded(pin):
            raise RuntimeError("node {}::{}::{} failed: {}".format(namespace, name, variant, pin))
        return handle

    def pin_names(handle, finder, reader):
        found = call(finder, handle)
        handles = found[0] if found else []
        names = []
        for item in handles:
            data = call(reader, item)
            names.append(str(data[0]) if data else "?")
        return names

    def in_pin(handle, name):
        pin_handle, pin = call(builder.find_node_input_by_name, handle, name)[:2]
        if not succeeded(pin):
            known = pin_names(handle, builder.find_node_inputs, builder.get_node_input_data)
            raise RuntimeError("input pin {} failed, have {}".format(name, known))
        return pin_handle

    def out_pin(handle, name):
        pin_handle, pin = call(builder.find_node_output_by_name, handle, name)[:2]
        if not succeeded(pin):
            known = pin_names(handle, builder.find_node_outputs, builder.get_node_output_data)
            raise RuntimeError("output pin {} failed, have {}".format(name, known))
        return pin_handle

    def connect(src, dst):
        pin = call(builder.connect_nodes, src, dst)[-1]
        if not succeeded(pin):
            raise RuntimeError("connect failed: {}".format(pin))

    def mul_float():
        return node("UE", "Multiply", "Float")

    # Music tone: 110 Hz * zone pitch, plus a chime jump, gained by Music.
    freq_mul = mul_float()
    connect(pitch, in_pin(freq_mul, "PrimaryOperand"))
    call(builder.set_node_input_default, in_pin(freq_mul, "AdditionalOperands"), lit(110.0))
    chime_add = node("UE", "Add", "Float")
    connect(chime, in_pin(chime_add, "PrimaryOperand"))
    call(builder.set_node_input_default, in_pin(chime_add, "AdditionalOperands"), lit(1.0))
    freq = mul_float()
    connect(out_pin(freq_mul, "Out"), in_pin(freq, "PrimaryOperand"))
    connect(out_pin(chime_add, "Out"), in_pin(freq, "AdditionalOperands"))
    tone = node("UE", "Sine", "Audio")
    connect(out_pin(freq, "Out"), in_pin(tone, "Frequency"))
    tone_gain = node("UE", "Multiply", "Audio by Float")
    connect(out_pin(tone, "Audio"), in_pin(tone_gain, "PrimaryOperand"))
    connect(music, in_pin(tone_gain, "AdditionalOperands"))

    amb_freq = mul_float()
    connect(pitch, in_pin(amb_freq, "PrimaryOperand"))
    call(builder.set_node_input_default, in_pin(amb_freq, "AdditionalOperands"), lit(55.0))
    air = node("UE", "Sine", "Audio")
    connect(out_pin(amb_freq, "Out"), in_pin(air, "Frequency"))
    air_gain = node("UE", "Multiply", "Audio by Float")
    connect(out_pin(air, "Audio"), in_pin(air_gain, "PrimaryOperand"))
    connect(ambience, in_pin(air_gain, "AdditionalOperands"))
    dark = node("UE", "One-Pole Low Pass Filter", "Audio")
    connect(out_pin(air_gain, "Out"), in_pin(dark, "In"))
    rev_sub = node("UE", "Subtract", "Float")
    call(builder.set_node_input_default, in_pin(rev_sub, "PrimaryOperand"), lit(1.15))
    connect(reverb, in_pin(rev_sub, "AdditionalOperands"))
    cutoff = mul_float()
    connect(out_pin(rev_sub, "Out"), in_pin(cutoff, "PrimaryOperand"))
    call(builder.set_node_input_default, in_pin(cutoff, "AdditionalOperands"), lit(4000.0))
    connect(out_pin(cutoff, "Out"), in_pin(dark, "Cutoff Frequency"))

    mix = node("UE", "Add", "Audio")
    connect(out_pin(tone_gain, "Out"), in_pin(mix, "PrimaryOperand"))
    connect(out_pin(dark, "Out"), in_pin(mix, "AdditionalOperands"))
    trim = node("UE", "Multiply", "Audio by Float")
    connect(out_pin(mix, "Out"), in_pin(trim, "PrimaryOperand"))
    comp_floor = node("UE", "Add", "Float")
    connect(completion, in_pin(comp_floor, "PrimaryOperand"))
    call(builder.set_node_input_default, in_pin(comp_floor, "AdditionalOperands"), lit(0.35))
    connect(out_pin(comp_floor, "Out"), in_pin(trim, "AdditionalOperands"))

    if not audio_outs:
        raise RuntimeError("the source builder did not expose an audio output")
    connect(out_pin(trim, "Out"), audio_outs[0])

    asset, pin = call(editor.build_to_asset, builder, "Shelfwright", "MS_LibraryBed", AUDIO, None)[:2]
    if not succeeded(pin):
        raise RuntimeError("build_to_asset failed: {}".format(pin))
    eal.save_loaded_asset(asset)
    log("bed saved")
    return asset


def build_system(name):
    dest = FX + "/" + name
    if eal.does_asset_exist(dest):
        log(name + " exists")
        return eal.load_asset(dest)
    eal.make_directory(FX)
    factory = unreal.NiagaraSystemFactoryNew()
    factory.set_editor_property("edit_after_new", False)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    asset = tools.create_asset(name, FX, unreal.NiagaraSystem, factory)
    if asset is None:
        raise RuntimeError("could not create " + name)
    eal.save_loaded_asset(asset)
    log("created " + name)
    return asset


def build_effects():
    for name in ("NS_RowGlow", "NS_Dust", "NS_FloorReveal", "NS_ZoneRestore"):
        build_system(name)


def main():
    build_bed()
    build_effects()
    log("done")


if __name__ == "__main__":
    main()
