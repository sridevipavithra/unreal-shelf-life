"""Playtest: there is no sprint in Shelf Life. Strip every Sprint mapping (Shift, stick click) from the sample's
input mapping context so Shift is free for sneaking. Run inside the editor (UnrealEditor -ExecutePythonScript)."""
import unreal

PATH = "/Game/Input/IMC_Sandbox"
imc = unreal.load_asset(PATH)
removed = []
def all_mappings():
    try:
        return list(imc.get_editor_property("default_key_mappings").get_editor_property("mappings"))
    except Exception:
        return list(imc.get_editor_property("mappings"))
unreal.log(f"[ShelfLife] remove_sprint: props {[p for p in dir(imc) if 'map' in p.lower()]}")
for m in all_mappings():
    action = m.get_editor_property("action")
    key = m.get_editor_property("key")
    name = action.get_name().lower() if action else ""
    kname = str(key.get_editor_property("key_name"))
    # no sprint at all; Space is Pip's sneak (playtest) - so the sample's Space jump goes too
    if action and ("sprint" in name or ("jump" in name and kname == "SpaceBar")):
        imc.unmap_key(action, key)
        removed.append(f"{action.get_name()}:{key.get_editor_property('key_name')}")
unreal.EditorAssetLibrary.save_loaded_asset(imc, False)
unreal.log(f"[ShelfLife] remove_sprint: removed {removed}")
unreal.SystemLibrary.quit_editor()
