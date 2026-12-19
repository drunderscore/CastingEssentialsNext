#pragma once

#include <cstddef>

// The file the game functions and variables CastingEssentials looks up are described in, relative to the game's search
// paths. It ships in the plugin folder, so a game update can be fixed by replacing it.
static constexpr const char* SIGNATURE_FILE = "addons/castingessentials.signatures.txt";

// Finds the game function or variable the signature file names this way, or returns nullptr. The file is read at the
// first call. Like SignatureScan with a name, this logs failures and lists the result in ce_signatures_status; a name
// the file has no usable entry for counts as not found.
extern std::byte* FindSignature(const char* name);
