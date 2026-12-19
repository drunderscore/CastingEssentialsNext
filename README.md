# CastingEssentialsNext

A fork of CastingEssentialsRed.

CastingEssentialsNext is the follow-up of CastingEssentialsRed that supports 64-bit TF2, with all it's original functionality.

CastingEssentials by Pazer, based on StatusSpec by tsc.
CastingEssentialsRed by Phoenix Red.
CastingEssentialsNext by resin (James Puleo)

CastingEssentials is a Team Fortress 2 client plugin that enhances the experience of both casters and viewers. Reimplementation/fork of [StatusSpec](https://github.com/fwdcp/StatusSpec) by [tsc](https://github.com/thesupremecommander).

## Signature file

CastingEssentials finds the game functions and variables it needs in `client.dll` and `engine.dll` by their byte signatures, which are kept in `addons/castingessentials.signatures.txt` (SourceMod's gamedata format) rather than in the plugin itself. It ships in the plugin folder's `addons` folder and must stay there: without it, the plugin finds none of them and most features are disabled. When a game update breaks a signature, replacing this file is enough to fix it.

`ce_signatures_status` lists every lookup and whether it was found.
