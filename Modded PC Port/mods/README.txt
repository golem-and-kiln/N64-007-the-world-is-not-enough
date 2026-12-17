007 The World Is Not Enough - Siloed Mods Directory (A -> Z Load Order)
=======================================================================

Each mod lives in its own folder under mods/<folder_name>/.
The game and Golem discover every folder strictly in alphabetical (A -> Z) order.

To force a mod to load AFTER another mod (last loaded wins for overrides / hooks):
  Prefix its folder name with Z_ (for example: Z_my_custom_mod).

Files inside <folder>/overrides/ shadow earlier mods and base resources in A -> Z order.
Each <folder>/mod.json declares id, name, category, source, default_enabled,
vanilla_behavior, modded_behavior, apply_mode, and optional entry_dll / hooks.
