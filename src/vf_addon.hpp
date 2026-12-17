#pragma once
#include <windows.h>
#include <cstdint>

constexpr uint32_t VF_ADDON_ABI_VERSION = 3;
constexpr int VF_MAX_POINTS = 255;

struct VfPoint {
    int slot_index;      // Hardware VFP slot index (0..127)
    int voltage_uv;      // Voltage in microvolts (e.g. 950000 = 950.0 mV)
    int base_freq_khz;   // Stock frequency in kHz
    int offset_khz;      // User delta offset in kHz
    bool locked;         // True if frequency/voltage cap ('L' key) is active at this node
};

struct VfCurveData {
    char gpu_uuid[96];
    char gpu_name[128];
    int point_count;
    int locked_index;    // -1 if unlocked, otherwise index of locked V/F point
    int live_voltage_uv; // Current live GPU voltage in uV (0 if unavailable)
    int live_freq_khz;   // Current live GPU core clock in kHz (0 if unavailable)
    VfPoint points[VF_MAX_POINTS];
};

extern "C" {
    using PFN_VfGetAbiVersion = uint32_t (__cdecl *)();
    using PFN_VfOpenEditor = BOOL (__cdecl *)(HWND parent, const char* gpu_uuid, const char* gpu_name, BOOL demo, BOOL dark_theme, int language_code);
    using PFN_VfResetCurve = BOOL (__cdecl *)(const char* gpu_uuid, BOOL demo, char* err_buf, int err_buf_len);
}

struct VfAddon {
    HMODULE module = nullptr;
    PFN_VfGetAbiVersion getAbiVersion = nullptr;
    PFN_VfOpenEditor openEditor = nullptr;
    PFN_VfResetCurve resetCurve = nullptr;

    bool load() {
        if (module) return true;
        wchar_t exePath[MAX_PATH]{};
        GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        wchar_t* slash = wcsrchr(exePath, L'\\');
        if (slash) *(slash + 1) = L'\0';
        lstrcatW(exePath, L"vf_curve.dll");
        module = LoadLibraryW(exePath);
        if (!module) return false;
        getAbiVersion = reinterpret_cast<PFN_VfGetAbiVersion>(GetProcAddress(module, "VfGetAbiVersion"));
        openEditor = reinterpret_cast<PFN_VfOpenEditor>(GetProcAddress(module, "VfOpenEditor"));
        resetCurve = reinterpret_cast<PFN_VfResetCurve>(GetProcAddress(module, "VfResetCurve"));
        if (!getAbiVersion || !openEditor || !resetCurve || getAbiVersion() != VF_ADDON_ABI_VERSION) {
            unload();
            return false;
        }
        return true;
    }

    void unload() {
        if (module) {
            FreeLibrary(module);
            module = nullptr;
        }
        getAbiVersion = nullptr;
        openEditor = nullptr;
        resetCurve = nullptr;
    }

    ~VfAddon() { unload(); }
};
