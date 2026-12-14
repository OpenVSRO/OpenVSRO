# Devil spirit skill requirements

The avatar window has five visual slots, but its storage positions depend on equip order.
The old `reqi` kind 14 checks assumed the devil spirit was always in storage slot 4.
A valid spirit stored in slots 0–3 therefore failed with skill error `0x300D`.

`CGObjChar::FindEquippedDevilSpirit` resolves the equipped item by its devil-spirit type.
The cast check, item-buff revalidation and kind-3 tick check share this lookup. The existing
expiry check still rejects an expired spirit. Nothing grants skills without an equipped item.

The native gameplay self-test exercises all five storage positions and the production
`Skill_CheckWeapon` path, including absent and expired spirits. Run it using the built
`SR_GameServer.exe --gameplay-self-test` after the root GameServer build.

This check validates server skill eligibility. The rendered transformation still needs an
in-game check using the corresponding visual-change rule and client resources.

Devil Spirit removal supports dragging the item to inventory and Alt-clicking its avatar slot.
Both actions send the item's avatar storage index. Moving the item causes the GameServer to
recheck the active skill's equipment requirement and end the buff when its item is gone.

An accepted Devil Spirit cast queues a category 0 `_TimedJob` with the equipped item ID and an
absolute expiration time. The keeper starts the buff after the database assigns its record ID.
On entry, it verifies that the same unexpired item is equipped before restoring the buff. When
the buff ends, the keeper removes the record. Visual changes from `charactervisualchange.txt`
can apply to an active buff even when it has no skill effect definition.

## Adding a spirit or skill

Use an enabled `_RefObjCommon` item of type 3-1-14-1 and give each configured option tier its
own enabled row in `_RefAbilityByItemOptLevel`. The ability ID is the link used by
`_RefSkillByItemOptLevel` and `_RefMagicOptByItemOptLevel`. Both sides resolve the highest
configured tier at or below the item's option level. An empty configured tier intentionally
grants no skills or magic options for that tier.

Linked skills must be enabled in `_RefSkill`. A transformation uses a duration-bearing
kind-3 buff with `reqi 14 1`, or a self-only buff of that kind, and a matching
`Basic_Code` entry in the client's `charactervisualchange.txt`. Give the rule valid model
paths in the client's Data folder. The skill's cast restrictions, including town restrictions,
come from `_RefSkill`.

Run `project\sync_devil_media.ps1` to validate the database links and stage the client data.
Run it with `-Apply` while the client is closed to install the three option tables and linked
skill definitions with a backup. The script reports active skill codes that lack a visual
rule. The GameServer reloads the database references at startup.
