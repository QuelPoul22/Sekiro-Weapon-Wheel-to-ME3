#pragma once
#include <string>
#include <Windows.h>

// DLL-relative path helpers for the ModEngine3 native port.
//
// The mod expects `WeaponWheelResources` (and its diagnostic log) to live in the
// same directory as the DLL, instead of being relative to the game's working
// directory. Res() builds an absolute path from the DLL directory plus a
// relative fragment.
namespace ResPathUtil {

// Directory containing this DLL (with trailing backslash), computed once.
inline const std::string& DllDir() {
    static const std::string dir = []() -> std::string {
        char buf[MAX_PATH] = { 0 };
        HMODULE h = nullptr;
        if (GetModuleHandleExA(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                (LPCSTR)&DllDir, &h) && h) {
            DWORD n = GetModuleFileNameA(h, buf, MAX_PATH);
            std::string p(buf, n > 0 ? n : 0);
            size_t pos = p.find_last_of("\\/");
            if (pos != std::string::npos)
                p.resize(pos + 1);
            return p;
        }
        return std::string();
    }();
    return dir;
}

// Returns "<dll dir>/<rel>".
inline std::string Res(const char* rel) {
    return DllDir() + rel;
}

}
