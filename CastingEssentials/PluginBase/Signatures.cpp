#include "Signatures.h"
#include "PluginBase/HookManager.h"
#include "PluginBase/Interfaces.h"
#include "PluginBase/SignatureTable.h"

#include <KeyValues.h>
#include <filesystem.h>

// The file uses SourceMod's gamedata layout:
//     "Games" { "tf" { "Signatures" { "<name>" { "library" "client"  "windows64" "\x48\x8B\x2A..." } }
//                      "Addresses" { "<name>" { "signature" "<name>"  "windows64" { "offset" "8" } } } } }
// KeyValues reads quoted strings without processing escapes unless asked, so the \xNN text arrives as written.
static SignatureTable ReadSignatureFile()
{
    KeyValuesAD file("Games");
    if (!Interfaces::GetFileSystem() || !file->LoadFromFile(Interfaces::GetFileSystem(), SIGNATURE_FILE, "GAME"))
    {
        PluginWarning("Unable to read %s. It belongs in the plugin folder's addons folder; without it, no game function "
                      "or variable can be found and most features will not work.\n",
                      SIGNATURE_FILE);
        return {};
    }

    KeyValues* const game = file->FindKey("tf");
    if (!game)
    {
        PluginWarning("%s has no \"tf\" section, so no game function or variable can be found.\n", SIGNATURE_FILE);
        return {};
    }

    std::vector<SignatureEntry> signatures;
    if (KeyValues* const section = game->FindKey("Signatures"))
    {
        for (KeyValues* entry = section->GetFirstSubKey(); entry; entry = entry->GetNextKey())
            signatures.push_back({entry->GetName(), entry->GetString("library", ""), entry->GetString("windows64", "")});
    }

    std::vector<AddressEntry> addresses;
    if (KeyValues* const section = game->FindKey("Addresses"))
    {
        for (KeyValues* entry = section->GetFirstSubKey(); entry; entry = entry->GetNextKey())
        {
            KeyValues* const windows64 = entry->FindKey("windows64");
            addresses.push_back({entry->GetName(), entry->GetString("signature", ""),
                                 windows64 ? windows64->GetString("offset", "") : ""});
        }
    }

    auto table = BuildSignatureTable(signatures, addresses);
    for (const auto& problem : table.m_Problems)
        PluginWarning("%s: %s. Features relying on it will not work.\n", SIGNATURE_FILE, problem.c_str());

    return table;
}

static const SignatureTable& GetSignatureTable()
{
    static const SignatureTable s_Table = ReadSignatureFile();
    return s_Table;
}

std::byte* FindSignature(const char* name)
{
    const auto& lookups = GetSignatureTable().m_Lookups;
    const auto found = lookups.find(name);
    if (found == lookups.end())
    {
        PluginWarning("%s has no entry for %s. Features relying on it will not work.\n", SIGNATURE_FILE, name);
        RecordSignatureStatus(name, "", 0);
        return nullptr;
    }

    const SignatureLookup& lookup = found->second;
    return SignatureScan(lookup.m_Library.c_str(), lookup.m_Pattern.m_Bytes.c_str(), lookup.m_Pattern.m_Mask.c_str(),
                         lookup.m_Offset, name);
}
