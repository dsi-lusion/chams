#pragma once
#include "memory.h"

class rtti {
public:
    static bool rtti_verify(uintptr_t object_addr, const std::string& expected_name);
    static std::string rtti_name(uintptr_t object_addr);
private:
    struct RTTILocator {
        uint32_t signature;      // Always 1 on 64-bit Windows
        uint32_t offset;         // Unused here
        uint32_t cd_offset;      // Unused here
        uint32_t type_desc_rva;  // Offset from module base -> TypeDescriptor (has the name)
        uint32_t class_desc_rva; // Offset from module base -> base class list
        uint32_t self_rva;       // Offset from module base -> this RTTILocator itself
    };

    static std::string format_rtti_name(const std::string& raw);
    static std::string get_rtti_name(uintptr_t object_addr, bool format = true);
};



bool rtti::rtti_verify(uintptr_t object_addr, const std::string& expected_name) {
    std::string actual_name = get_rtti_name(object_addr);
    return actual_name == expected_name;
}

std::string rtti::rtti_name(uintptr_t object_addr) {
    return get_rtti_name(object_addr);
}


std::string rtti::format_rtti_name(const std::string& raw) { // returns demangled name
    // 1. Check for standard MSVC class/struct prefixes (".?AV" = class, ".?AU" = struct)
    if (raw.size() < 6 || raw.compare(0, 3, ".?A") != 0)
        return raw;

    // 2. Strip the 4-char prefix (".?AV") and the trailing "@@"
    size_t end = raw.rfind("@@");
    if (end == std::string::npos || end <= 4)
        return raw;

    std::string body = raw.substr(4, end - 4); // e.g., "FastClusterEntity@Graphics@RBX"

    // 3. Split by '@' into individual parts
    std::vector<std::string> parts;
    size_t start = 0;

    while (start < body.size()) {
        size_t at = body.find('@', start);
        if (at == std::string::npos) {
            parts.push_back(body.substr(start));
            break;
        }
        parts.push_back(body.substr(start, at - start));
        start = at + 1;
    }

    // 4. Rebuild in reverse order using "::"
    std::string result;
    for (auto it = parts.rbegin(); it != parts.rend(); ++it) {
        if (!result.empty())
            result += "::";
        result += *it;
    }

    return result;
}

std::string rtti::get_rtti_name(uintptr_t object_addr, bool format) {
    if (!object_addr)
        return "";

    uintptr_t vtable = mem->read<uintptr_t>(object_addr);
    if (!vtable)
        return "";

    uintptr_t locator_addr = mem->read<uintptr_t>(vtable - sizeof(uintptr_t));
    if (!locator_addr)
        return "";

    RTTILocator locator = mem->read<RTTILocator>(locator_addr);
    if (locator.signature != 1)
        return "";

    uintptr_t module_base = locator_addr - locator.self_rva;
    uintptr_t type_desc_addr = module_base + locator.type_desc_rva;

    uintptr_t name_addr = type_desc_addr + 0x10;

    std::string raw = ReadString(name_addr);
    if (raw.compare(0, 3, ".?A") != 0) // real MSVC RTTI always starts with ".?A"
        return "";
    return format ? format_rtti_name(raw) : raw;
}
// This is the only file that's all AI made
