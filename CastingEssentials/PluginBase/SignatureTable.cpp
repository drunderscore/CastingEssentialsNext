#include "SignatureTable.h"

#include <algorithm>
#include <charconv>
#include <iterator>
#include <unordered_set>

// SourceMod's convention: this byte in a signature matches any byte
static constexpr char WILDCARD_BYTE = 0x2A;

static constexpr std::string_view KNOWN_LIBRARIES[] = {"client", "engine"};

static int HexDigitValue(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;

    return -1;
}

std::variant<BytePattern, std::string> ParseSignatureText(std::string_view text)
{
    static constexpr size_t ESCAPE_LENGTH = 4; // \xNN

    if (text.empty())
        return std::string("the signature is empty");

    BytePattern pattern;
    for (size_t i = 0; i < text.size(); i += ESCAPE_LENGTH)
    {
        const auto escape = text.substr(i, ESCAPE_LENGTH);
        const bool isEscape = escape.size() == ESCAPE_LENGTH && escape[0] == '\\' && escape[1] == 'x' &&
                              HexDigitValue(escape[2]) >= 0 && HexDigitValue(escape[3]) >= 0;
        if (!isEscape)
            return "the signature is not a sequence of \\xNN escapes (at character " + std::to_string(i + 1) + ")";

        const auto byte = char(HexDigitValue(escape[2]) * 16 + HexDigitValue(escape[3]));
        pattern.m_Bytes.push_back(byte);
        pattern.m_Mask.push_back(byte == WILDCARD_BYTE ? '?' : 'x');
    }

    if (pattern.m_Mask.find('x') == std::string::npos)
        return std::string("the signature has no fixed bytes");

    return pattern;
}

static std::variant<SignatureLookup, std::string> ParseSignatureEntry(const SignatureEntry& entry)
{
    if (entry.m_Library.empty())
        return std::string("has no library");

    if (std::find(std::begin(KNOWN_LIBRARIES), std::end(KNOWN_LIBRARIES), entry.m_Library) == std::end(KNOWN_LIBRARIES))
        return "has the library \"" + entry.m_Library + "\", which is neither client nor engine";

    if (entry.m_Text.empty())
        return std::string("has no windows64 signature");

    auto pattern = ParseSignatureText(entry.m_Text);
    if (const auto error = std::get_if<std::string>(&pattern))
        return "has a malformed windows64 signature: " + *error;

    return SignatureLookup{entry.m_Library, std::get<BytePattern>(std::move(pattern)), 0};
}

static std::variant<int, std::string> ParseOffset(const std::string& text)
{
    if (text.empty())
        return std::string("has no windows64 offset");

    int offset = 0;
    const auto end = text.data() + text.size();
    const auto [parsedUntil, error] = std::from_chars(text.data(), end, offset);
    if (error != std::errc() || parsedUntil != end)
        return "has the offset \"" + text + "\", which is not a whole number";

    return offset;
}

SignatureTable BuildSignatureTable(const std::vector<SignatureEntry>& signatures,
                                   const std::vector<AddressEntry>& addresses)
{
    SignatureTable table;
    const auto report = [&table](const std::string& section, const std::string& name, const std::string& problem) {
        table.m_Problems.push_back(section + " entry \"" + name + "\" " + problem);
    };

    std::unordered_map<std::string, SignatureLookup> parsedSignatures;
    for (const auto& entry : signatures)
    {
        auto parsed = ParseSignatureEntry(entry);
        if (const auto error = std::get_if<std::string>(&parsed))
        {
            report("Signatures", entry.m_Name, *error);
            continue;
        }

        if (!parsedSignatures.emplace(entry.m_Name, std::get<SignatureLookup>(std::move(parsed))).second)
            report("Signatures", entry.m_Name, "is there twice; the first one is used");
    }

    std::unordered_set<std::string> signaturesOfAddresses;
    for (const auto& entry : addresses)
    {
        signaturesOfAddresses.insert(entry.m_Signature);

        if (entry.m_Signature.empty())
        {
            report("Addresses", entry.m_Name, "names no signature");
            continue;
        }

        const auto signature = parsedSignatures.find(entry.m_Signature);
        if (signature == parsedSignatures.end())
        {
            report("Addresses", entry.m_Name,
                   "names the signature \"" + entry.m_Signature + "\", which is missing or malformed");
            continue;
        }

        const auto offset = ParseOffset(entry.m_Offset);
        if (const auto error = std::get_if<std::string>(&offset))
        {
            report("Addresses", entry.m_Name, *error);
            continue;
        }

        auto lookup = signature->second;
        lookup.m_Offset = std::get<int>(offset);
        if (!table.m_Lookups.emplace(entry.m_Name, std::move(lookup)).second)
            report("Addresses", entry.m_Name, "is there twice; the first one is used");
    }

    // An address entry takes precedence over a signature of the same name, which emplace leaves in place
    for (const auto& [name, lookup] : parsedSignatures)
    {
        if (!signaturesOfAddresses.contains(name))
            table.m_Lookups.emplace(name, lookup);
    }

    return table;
}
