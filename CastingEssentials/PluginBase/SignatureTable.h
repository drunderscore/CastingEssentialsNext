#pragma once

// The game-independent part of reading the signature file: turns its entries, as read, into the lookups the plugin
// scans for. Kept free of SDK headers so it can be checked on its own.

#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

// A byte pattern as SignatureScan takes it: m_Mask has 'x' where the byte must match and '?' where any byte does.
struct BytePattern
{
    std::string m_Bytes;
    std::string m_Mask;
};

// Where to find one game function or variable: the place m_Offset bytes after where m_Pattern matches in m_Library.
struct SignatureLookup
{
    std::string m_Library;
    BytePattern m_Pattern;
    int m_Offset = 0;
};

// An entry of the file's "Signatures" section, as read.
struct SignatureEntry
{
    std::string m_Name;
    std::string m_Library;
    std::string m_Text; // The "windows64" value
};

// An entry of the file's "Addresses" section, as read.
struct AddressEntry
{
    std::string m_Name;
    std::string m_Signature;
    std::string m_Offset; // The "offset" of its "windows64" section
};

struct SignatureTable
{
    std::unordered_map<std::string, SignatureLookup> m_Lookups;
    // One message per problem with an entry, naming the entry and saying what is wrong with it
    std::vector<std::string> m_Problems;
};

// Parses SourceMod's signature text, such as "\x48\x8B\x2A", where \x2A stands for any byte. Returns the pattern, or a
// message saying what is wrong with the text.
std::variant<BytePattern, std::string> ParseSignatureText(std::string_view text);

// A lookup named N is the signature N, unless an address entry N exists: then it is the signature that entry names,
// plus its offset. A signature an address entry names is not a lookup of its own. Malformed entries are left out.
SignatureTable BuildSignatureTable(const std::vector<SignatureEntry>& signatures,
                                   const std::vector<AddressEntry>& addresses);
