#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "vf_addon.hpp"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")

namespace {

using NvAPI_Status = int;
using NvPhysicalGpuHandle = void*;
constexpr NvAPI_Status NVAPI_OK = 0;
constexpr int NVAPI_MAX_PHYSICAL_GPUS = 64;

constexpr uint32_t ID_NvAPI_Initialize = 0x0150E828;
constexpr uint32_t ID_NvAPI_EnumPhysicalGPUs = 0xE5AC921F;
constexpr uint32_t ID_NvAPI_GPU_GetFullName = 0xCEEE8E9F;
constexpr uint32_t ID_NvAPI_GPU_GetCurrentVoltage = 0x465F9BCF;
constexpr uint32_t ID_NvAPI_GPU_GetAllClockFrequencies = 0xDCB616C3;

// Enderecos das funcoes VFP Boost 3.0 na NVAPI
constexpr uint32_t ID_NvAPI_GPU_ClkVfPointsGetInfo = 0x507B4B59;       // InfoV1 (0x182C)
constexpr uint32_t ID_NvAPI_GPU_ClkVfPointsGetStatus = 0x21537AD4;     // StatusV3 (0x15B0C) / StatusV1 (0x1C28)
constexpr uint32_t ID_NvAPI_GPU_ClkVfPointsGetControl = 0x23F1B133;    // ControlV1 (0x2420)
constexpr uint32_t ID_NvAPI_GPU_ClkVfPointsSetControl = 0x0733E009;    // ControlV1 (0x2420)

constexpr int NVAPI_MAX_VFP_POINTS = 255;

#pragma pack(push, 1)
struct NV_VFP_INFO_ENTRY {
    uint32_t type;          // 0 = Graphics/Core, 1 = Memory
    uint32_t voltage_based; // 1 = ponto editavel baseado em tensao
    uint32_t reserved[4];   // 24 bytes total
};
struct NV_GPU_CLK_VFP_INFO {
    uint32_t version;       // 0x0001182C
    uint32_t mask[8];       // +0x04: 256-bit mask (32 bytes)
    uint32_t reserved[8];   // +0x24..0x43 (32 bytes)
    NV_VFP_INFO_ENTRY entries[NVAPI_MAX_VFP_POINTS]; // +0x44
};

struct NV_VFP_STATUS_ENTRY_V3 {
    uint32_t type;            // +0x00 (0 = Graphics/Core)
    uint32_t freq_khz;        // +0x04 (nominal = base + offset)
    uint32_t voltage_uv;      // +0x08
    uint32_t base_freq_khz;   // +0x0C (frequencia base de fabrica)
    uint32_t base_voltage_uv; // +0x10
    uint32_t reserved[82];    // 87 * 4 = 348 bytes total
};
struct NV_GPU_CLK_VFP_STATUS_V3 {
    uint32_t version;      // 0x00035B0C
    uint32_t mask[8];      // +0x04: 32 bytes
    uint32_t reserved[17]; // +0x24..0x67 (68 bytes)
    NV_VFP_STATUS_ENTRY_V3 entries[NVAPI_MAX_VFP_POINTS]; // +0x68
};

// StatusV1 (0x1C28 = 7208 bytes): 128-point layout (entries at +0x48, 28 bytes stride)
struct NV_VFP_STATUS_ENTRY_V1_28 {
    uint32_t freq_khz;      // +0x00
    uint32_t voltage_uv;    // +0x04
    uint32_t reserved[5];   // 28 bytes total
};
struct NV_GPU_CLK_VFP_STATUS_V1_28 {
    uint32_t version;       // 0x00011C28
    uint8_t mask[16];       // +0x04 (128-bit mask)
    uint32_t numPoints;     // +0x14
    uint32_t reserved[12];  // +0x18..0x47 (48 bytes)
    NV_VFP_STATUS_ENTRY_V1_28 entries[128]; // +0x48
    uint8_t pad[3552];      // total = 7208 (0x1C28)
};

// ControlV1 (0x2420 = 9248 bytes):
// Layout A (255-point Boost 3.0/4.0 Ampere/Ada/Turing): 0x00 version, 0x04 mask[8], 0x24 reserved[8], 0x44 entries[255] x 36B (+0x00 type, +0x14 freq_delta_khz)
struct NV_VFP_CONTROL_ENTRY_255 {
    uint32_t type;           // +0x00 (deve preservar o valor retornado por GetControl)
    uint32_t reserved0[4];   // +0x04..0x13
    int32_t freq_delta_khz;  // +0x14 (+20 bytes)
    uint32_t reserved1[3];   // +0x18..0x23 -> 36 bytes total
};
struct NV_GPU_CLK_VFP_CONTROL_255 {
    uint32_t version;        // 0x00012420
    uint32_t mask[8];        // +0x04: 256-bit mask (32 bytes)
    uint32_t reserved[8];    // +0x24..0x43 (32 bytes)
    NV_VFP_CONTROL_ENTRY_255 entries[NVAPI_MAX_VFP_POINTS]; // +0x44
};

// Layout B (128-point Blackwell): 0x00 version, 0x04 mask[4], 0x14 reserved[3], 0x20 entries[128] x 72B (+0x00 freq_delta_khz)
struct NV_VFP_CONTROL_ENTRY_128 {
    int32_t freq_delta_khz;  // +0x00
    uint32_t reserved[17];   // +0x04..0x47 -> 72 bytes (0x48) total
};
struct NV_GPU_CLK_VFP_CONTROL_128 {
    uint32_t version;        // 0x00012420
    uint32_t mask[4];        // +0x04: 128-bit mask (16 bytes)
    uint32_t reserved[3];    // +0x14..0x1F (12 bytes)
    NV_VFP_CONTROL_ENTRY_128 entries[128]; // +0x20 (128 * 72 = 9216 -> total 9248 = 0x2420)
};
#pragma pack(pop)

static_assert(sizeof(NV_GPU_CLK_VFP_INFO) == 0x182C, "NV_GPU_CLK_VFP_INFO size mismatch");
static_assert(sizeof(NV_GPU_CLK_VFP_STATUS_V3) == 0x15B0C, "NV_GPU_CLK_VFP_STATUS_V3 size mismatch");
static_assert(sizeof(NV_GPU_CLK_VFP_STATUS_V1_28) == 0x1C28, "NV_GPU_CLK_VFP_STATUS_V1_28 size mismatch");
static_assert(sizeof(NV_GPU_CLK_VFP_CONTROL_255) == 0x2420, "NV_GPU_CLK_VFP_CONTROL_255 size mismatch");
static_assert(sizeof(NV_GPU_CLK_VFP_CONTROL_128) == 0x2420, "NV_GPU_CLK_VFP_CONTROL_128 size mismatch");

struct NV_GPU_CLOCK_FREQUENCIES {
    uint32_t version;
    uint32_t clockType : 4;
    uint32_t reserved : 28;
    struct {
        uint32_t bIsPresent : 1;
        uint32_t reserved : 31;
        uint32_t frequency;
    } domain[32];
};

struct NV_GPU_CURRENT_VOLTAGE {
    uint32_t version;
    uint32_t flags;
    uint32_t voltage_uv;
    uint32_t reserved[8];
};

inline bool isBitSet256(const uint32_t mask[8], int bit) {
    if (bit < 0 || bit >= 256) return false;
    return (mask[bit >> 5] & (1u << (bit & 31))) != 0;
}

inline void setBit256(uint32_t mask[8], int bit) {
    if (bit >= 0 && bit < 256) mask[bit >> 5] |= (1u << (bit & 31));
}

inline void setBit128(uint32_t mask[4], int bit) {
    if (bit >= 0 && bit < 128) mask[bit >> 5] |= (1u << (bit & 31));
}

inline bool isEditableCorePoint(const NV_GPU_CLK_VFP_INFO* info, int slot) {
    if (!info || slot < 0 || slot >= NVAPI_MAX_VFP_POINTS) return false;
    if (!isBitSet256(info->mask, slot)) return false;
    // No NVAPI InfoV1: type == 0 eh Graphics/Core e voltage_based == 1 indica ponto editavel
    return info->entries[slot].type == 0 && info->entries[slot].voltage_based == 1;
}

// Cache por UUID para manter estado de trava (L) e curvas em modo demonstracao
std::map<std::string, VfCurveData>& sessionCurveCache() {
    static std::map<std::string, VfCurveData> cache;
    return cache;
}

class NvApiVfBackend {
    HMODULE nvapi = nullptr;
    using PFN_QueryInterface = void* (__cdecl *)(uint32_t);
    PFN_QueryInterface query = nullptr;
    int lastNvStatus = 0;
    bool usingSynthesizedCurve = false;

    template<typename Fn>
    Fn resolve(uint32_t id) {
        return query ? reinterpret_cast<Fn>(query(id)) : nullptr;
    }

    NvPhysicalGpuHandle findGpu(const char* targetName) {
        auto enumGpus = resolve<NvAPI_Status(__cdecl*)(NvPhysicalGpuHandle*, uint32_t*)>(ID_NvAPI_EnumPhysicalGPUs);
        auto getName = resolve<NvAPI_Status(__cdecl*)(NvPhysicalGpuHandle, char*)>(ID_NvAPI_GPU_GetFullName);
        if (!enumGpus || !getName) return nullptr;
        NvPhysicalGpuHandle handles[NVAPI_MAX_PHYSICAL_GPUS]{};
        uint32_t count = 0;
        if (enumGpus(handles, &count) != NVAPI_OK || count == 0) return nullptr;
        for (uint32_t i = 0; i < count; ++i) {
            char name[128]{};
            if (getName(handles[i], name) == NVAPI_OK && targetName && targetName[0] != '\0') {
                if (strstr(targetName, name) != nullptr || strstr(name, targetName) != nullptr) {
                    return handles[i];
                }
            }
        }
        return handles[0];
    }

    void buildFallbackCurveFromLive(const char* gpuName, bool demo, const NV_GPU_CLK_VFP_INFO* info, const NV_GPU_CLK_VFP_CONTROL_255* ctrl255, VfCurveData& out) {
        int liveUv = 0;
        int liveKhz = 0;
        pollLive(gpuName, demo, liveUv, liveKhz);
        if (liveKhz < 300000 || liveKhz > 3400000) liveKhz = 1650000;
        if (liveUv < 650000 || liveUv > 1250000) {
            double ratio = std::clamp((liveKhz / 1000.0 - 700.0) / 1350.0, 0.0, 1.0);
            int mv = int(std::lround(std::lround((725.0 + ratio * 325.0) / 6.25) * 6.25));
            liveUv = int(std::lround(mv * 1000.0));
        }

        std::vector<int> coreSlots;
        if (info) {
            for (int s = 0; s < NVAPI_MAX_VFP_POINTS; ++s) {
                if (isEditableCorePoint(info, s)) coreSlots.push_back(s);
            }
        }

        const int count = 23; // 700 a 1250 mV em passos de 25 mV
        out.point_count = count;
        double liveMhz = liveKhz / 1000.0;
        double liveMv = liveUv / 1000.0;
        double normV = std::clamp((liveMv - 700.0) / 350.0, 0.2, 1.0);
        int topMhz = std::clamp(int(std::lround((liveMhz / std::pow(normV, 0.55) + 120.0) / 15.0)) * 15, 1755, 2250);
        int botMhz = std::clamp(((topMhz - 1020) / 15) * 15, 660, 1050);

        for (int i = 0; i < count; ++i) {
            int uv = 700000 + i * 25000;
            double t = double(i) / double(count - 1);
            int baseMhz = int(std::lround((botMhz + (topMhz - botMhz) * std::pow(t, 0.72)) / 15.0)) * 15;
            int slot = i;
            if (!coreSlots.empty()) {
                size_t mapped = std::min(coreSlots.size() - 1, size_t(std::lround(t * double(coreSlots.size() - 1))));
                slot = coreSlots[mapped];
            }
            out.points[i].slot_index = slot;
            out.points[i].voltage_uv = uv;
            out.points[i].base_freq_khz = baseMhz * 1000;
            out.points[i].offset_khz = (ctrl255 && slot >= 0 && slot < NVAPI_MAX_VFP_POINTS) ? ctrl255->entries[slot].freq_delta_khz : 0;
            out.points[i].locked = false;
        }
        out.live_voltage_uv = liveUv;
        out.live_freq_khz = liveKhz;
        usingSynthesizedCurve = true;
    }

    void restoreLockAndSessionCache(const char* gpuUuid, VfCurveData& out) {
        if (!gpuUuid || gpuUuid[0] == '\0') return;
        auto it = sessionCurveCache().find(gpuUuid);
        if (it == sessionCurveCache().end()) return;
        const VfCurveData& cached = it->second;
        if (cached.locked_index >= 0 && cached.locked_index < out.point_count) {
            out.locked_index = cached.locked_index;
            for (int i = 0; i < out.point_count; ++i) {
                out.points[i].locked = (i == out.locked_index);
            }
        }
    }

public:
    int getLastStatus() const { return lastNvStatus; }
    bool isSynthesized() const { return usingSynthesizedCurve; }

    bool init() {
        if (nvapi) return true;
        nvapi = LoadLibraryW(L"nvapi64.dll");
        if (!nvapi) return false;
        query = reinterpret_cast<PFN_QueryInterface>(GetProcAddress(nvapi, "nvapi_QueryInterface"));
        auto initFn = resolve<NvAPI_Status(__cdecl*)()>(ID_NvAPI_Initialize);
        if (!initFn || initFn() != NVAPI_OK) {
            FreeLibrary(nvapi);
            nvapi = nullptr;
            return false;
        }
        return true;
    }

    ~NvApiVfBackend() {
        if (nvapi) FreeLibrary(nvapi);
    }

    bool readCurve(const char* gpuUuid, const char* gpuName, bool demo, VfCurveData& out) {
        memset(&out, 0, sizeof(out));
        strncpy_s(out.gpu_uuid, gpuUuid ? gpuUuid : "", _TRUNCATE);
        strncpy_s(out.gpu_name, gpuName ? gpuName : "NVIDIA GPU", _TRUNCATE);
        out.locked_index = -1;
        usingSynthesizedCurve = false;

        if (demo) {
            if (gpuUuid && gpuUuid[0] != '\0') {
                auto it = sessionCurveCache().find(gpuUuid);
                if (it != sessionCurveCache().end() && it->second.point_count > 0) {
                    out = it->second;
                    pollLive(gpuName, true, out.live_voltage_uv, out.live_freq_khz);
                    return true;
                }
            }
            const int count = 23; // 700 a 1250 mV em passos de 25 mV
            out.point_count = count;
            for (int i = 0; i < count; ++i) {
                int uv = 700000 + i * 25000;
                double t = double(i) / double(count - 1);
                int baseMhz = int(std::lround(900.0 + 1200.0 * std::pow(t, 0.72)));
                baseMhz = (baseMhz / 15) * 15;
                out.points[i].slot_index = i;
                out.points[i].voltage_uv = uv;
                out.points[i].base_freq_khz = baseMhz * 1000;
                out.points[i].offset_khz = 0;
                out.points[i].locked = false;
            }
            out.live_voltage_uv = 950000;
            out.live_freq_khz = 1800000;
            return true;
        }

        if (!init()) {
            lastNvStatus = -1;
            return false;
        }

        NvPhysicalGpuHandle gpu = findGpu(gpuName);
        if (!gpu) {
            lastNvStatus = -2;
            return false;
        }

        auto getInfo = resolve<NvAPI_Status(__cdecl*)(NvPhysicalGpuHandle, NV_GPU_CLK_VFP_INFO*)>(ID_NvAPI_GPU_ClkVfPointsGetInfo);
        auto getStatusV3 = resolve<NvAPI_Status(__cdecl*)(NvPhysicalGpuHandle, NV_GPU_CLK_VFP_STATUS_V3*)>(ID_NvAPI_GPU_ClkVfPointsGetStatus);
        auto getStatusV1 = resolve<NvAPI_Status(__cdecl*)(NvPhysicalGpuHandle, NV_GPU_CLK_VFP_STATUS_V1_28*)>(ID_NvAPI_GPU_ClkVfPointsGetStatus);
        auto getCtrl255 = resolve<NvAPI_Status(__cdecl*)(NvPhysicalGpuHandle, NV_GPU_CLK_VFP_CONTROL_255*)>(ID_NvAPI_GPU_ClkVfPointsGetControl);

        if (!getInfo || !getCtrl255) {
            lastNvStatus = -3;
            buildFallbackCurveFromLive(gpuName, false, nullptr, nullptr, out);
            restoreLockAndSessionCache(gpuUuid, out);
            return true;
        }

        std::vector<uint8_t> infoBuf(sizeof(NV_GPU_CLK_VFP_INFO), 0);
        auto* info = reinterpret_cast<NV_GPU_CLK_VFP_INFO*>(infoBuf.data());
        info->version = uint32_t(sizeof(NV_GPU_CLK_VFP_INFO)) | (1u << 16);

        lastNvStatus = getInfo(gpu, info);
        if (lastNvStatus != NVAPI_OK) {
            buildFallbackCurveFromLive(gpuName, false, nullptr, nullptr, out);
            restoreLockAndSessionCache(gpuUuid, out);
            return true;
        }

        std::vector<uint8_t> ctrlBuf(sizeof(NV_GPU_CLK_VFP_CONTROL_255), 0);
        auto* ctrl255 = reinterpret_cast<NV_GPU_CLK_VFP_CONTROL_255*>(ctrlBuf.data());
        ctrl255->version = uint32_t(sizeof(NV_GPU_CLK_VFP_CONTROL_255)) | (1u << 16);
        memcpy(ctrl255->mask, info->mask, sizeof(ctrl255->mask));

        lastNvStatus = getCtrl255(gpu, ctrl255);
        if (lastNvStatus != NVAPI_OK) {
            buildFallbackCurveFromLive(gpuName, false, info, nullptr, out);
            restoreLockAndSessionCache(gpuUuid, out);
            return true;
        }

        const auto* ctrl128 = reinterpret_cast<const NV_GPU_CLK_VFP_CONTROL_128*>(ctrlBuf.data());
        bool hasNonZero255 = false;
        bool hasNonZero128 = false;
        for (int s = 0; s < NVAPI_MAX_VFP_POINTS; ++s) {
            if (!isEditableCorePoint(info, s)) continue;
            int d255 = ctrl255->entries[s].freq_delta_khz;
            if (d255 != 0 && std::abs(d255) <= 1500000) hasNonZero255 = true;
            if (s < 128) {
                int d128 = ctrl128->entries[s].freq_delta_khz;
                if (d128 != 0 && std::abs(d128) <= 1500000) hasNonZero128 = true;
            }
        }
        bool use128Offsets = (!hasNonZero255 && hasNonZero128);

        auto readDeltaForSlot = [&](int slot) -> int {
            if (slot < 0 || slot >= NVAPI_MAX_VFP_POINTS) return 0;
            if (use128Offsets && slot < 128) return ctrl128->entries[slot].freq_delta_khz;
            return ctrl255->entries[slot].freq_delta_khz;
        };

        // 1. Tenta StatusV3 (0x15B0C - 255 pts x 348B at +0x68)
        if (getStatusV3) {
            std::vector<uint8_t> statusV3Buf(sizeof(NV_GPU_CLK_VFP_STATUS_V3), 0);
            auto* statusV3 = reinterpret_cast<NV_GPU_CLK_VFP_STATUS_V3*>(statusV3Buf.data());
            statusV3->version = uint32_t(sizeof(NV_GPU_CLK_VFP_STATUS_V3)) | (3u << 16);
            memcpy(statusV3->mask, info->mask, sizeof(info->mask));

            NvAPI_Status stS3 = getStatusV3(gpu, statusV3);
            if (stS3 == NVAPI_OK) {
                int idx = 0;
                int prevUv = 0;
                for (int s = 0; s < NVAPI_MAX_VFP_POINTS && idx < VF_MAX_POINTS; ++s) {
                    if (!isEditableCorePoint(info, s)) continue;
                    int uv = int(statusV3->entries[s].voltage_uv);
                    int curFreq = int(statusV3->entries[s].freq_khz);
                    if (uv < 650000 || uv > 1350000) continue; // ignora pontos de idle (<650 mV)
                    if (curFreq < 200000 || curFreq > 3600000) continue;
                    if (idx > 0 && uv < prevUv) break; // ignora ponto final low-power apos boost maximo

                    int offset = readDeltaForSlot(s);
                    int baseFreq = statusV3->entries[s].base_freq_khz > 0
                        ? int(statusV3->entries[s].base_freq_khz)
                        : (curFreq - offset);
                    if (baseFreq < 200000 || baseFreq > 3600000) baseFreq = curFreq - offset;

                    out.points[idx].slot_index = s;
                    out.points[idx].voltage_uv = uv;
                    out.points[idx].offset_khz = offset;
                    out.points[idx].base_freq_khz = baseFreq;
                    out.points[idx].locked = false;
                    prevUv = uv;
                    ++idx;
                }
                if (idx >= 4) {
                    out.point_count = idx;
                    pollLive(gpuName, demo, out.live_voltage_uv, out.live_freq_khz);
                    restoreLockAndSessionCache(gpuUuid, out);
                    return true;
                }
            }
            lastNvStatus = stS3;
        }

        // 2. Fallback StatusV1 (0x1C28 - 128 entradas de 28 bytes em +0x48)
        if (getStatusV1) {
            std::vector<uint8_t> statusV1Buf(sizeof(NV_GPU_CLK_VFP_STATUS_V1_28), 0);
            auto* statusV1 = reinterpret_cast<NV_GPU_CLK_VFP_STATUS_V1_28*>(statusV1Buf.data());
            statusV1->version = uint32_t(sizeof(NV_GPU_CLK_VFP_STATUS_V1_28)) | (1u << 16);
            memcpy(statusV1->mask, info->mask, 16);
            statusV1->numPoints = 15;

            NvAPI_Status stS1 = getStatusV1(gpu, statusV1);
            if (stS1 == NVAPI_OK) {
                int idx = 0;
                int prevUv = 0;
                for (int s = 0; s < 128 && idx < VF_MAX_POINTS; ++s) {
                    if (!isEditableCorePoint(info, s)) continue;
                    int uv = int(statusV1->entries[s].voltage_uv);
                    int curFreq = int(statusV1->entries[s].freq_khz);
                    if (uv < 650000 || uv > 1350000) continue;
                    if (curFreq < 200000 || curFreq > 3600000) continue;
                    if (idx > 0 && uv < prevUv) break;

                    int offset = readDeltaForSlot(s);
                    int baseFreq = curFreq - offset;
                    if (baseFreq < 200000 || baseFreq > 3600000) baseFreq = curFreq;

                    out.points[idx].slot_index = s;
                    out.points[idx].voltage_uv = uv;
                    out.points[idx].offset_khz = offset;
                    out.points[idx].base_freq_khz = baseFreq;
                    out.points[idx].locked = false;
                    prevUv = uv;
                    ++idx;
                }
                if (idx >= 4) {
                    out.point_count = idx;
                    pollLive(gpuName, demo, out.live_voltage_uv, out.live_freq_khz);
                    restoreLockAndSessionCache(gpuUuid, out);
                    return true;
                }
            }
            lastNvStatus = stS1;
        }

        // 3. Fallback sintetizado vinculado aos slots editaveis reais do hardware
        buildFallbackCurveFromLive(gpuName, false, info, ctrl255, out);
        restoreLockAndSessionCache(gpuUuid, out);
        return true;
    }

    bool resetCurve(const char* gpuUuid, bool demo, std::wstring& error) {
        if (gpuUuid && gpuUuid[0] != '\0') {
            sessionCurveCache().erase(gpuUuid);
        }
        if (demo) return true;
        if (!init()) {
            error = L"NVAPI64 não disponível neste sistema.";
            return false;
        }
        NvPhysicalGpuHandle gpu = findGpu("");
        if (!gpu) {
            error = L"GPU NVIDIA não encontrada via NVAPI.";
            return false;
        }
        auto getInfo = resolve<NvAPI_Status(__cdecl*)(NvPhysicalGpuHandle, NV_GPU_CLK_VFP_INFO*)>(ID_NvAPI_GPU_ClkVfPointsGetInfo);
        auto getCtrl = resolve<NvAPI_Status(__cdecl*)(NvPhysicalGpuHandle, NV_GPU_CLK_VFP_CONTROL_255*)>(ID_NvAPI_GPU_ClkVfPointsGetControl);
        auto setCtrl = resolve<NvAPI_Status(__cdecl*)(NvPhysicalGpuHandle, NV_GPU_CLK_VFP_CONTROL_255*)>(ID_NvAPI_GPU_ClkVfPointsSetControl);
        if (!getInfo || !getCtrl || !setCtrl) {
            return true;
        }

        std::vector<uint8_t> infoBuf(sizeof(NV_GPU_CLK_VFP_INFO), 0);
        auto* info = reinterpret_cast<NV_GPU_CLK_VFP_INFO*>(infoBuf.data());
        info->version = uint32_t(sizeof(NV_GPU_CLK_VFP_INFO)) | (1u << 16);
        if (getInfo(gpu, info) != NVAPI_OK) return true;

        std::vector<uint8_t> curCtrlBuf(sizeof(NV_GPU_CLK_VFP_CONTROL_255), 0);
        auto* curCtrl = reinterpret_cast<NV_GPU_CLK_VFP_CONTROL_255*>(curCtrlBuf.data());
        curCtrl->version = uint32_t(sizeof(NV_GPU_CLK_VFP_CONTROL_255)) | (1u << 16);
        memcpy(curCtrl->mask, info->mask, sizeof(curCtrl->mask));
        if (getCtrl(gpu, curCtrl) != NVAPI_OK) return true;

        std::vector<int> nonZeroSlots;
        for (int s = 0; s < NVAPI_MAX_VFP_POINTS; ++s) {
            if (!isEditableCorePoint(info, s)) continue;
            if (curCtrl->entries[s].freq_delta_khz != 0) {
                nonZeroSlots.push_back(s);
            }
        }
        if (nonZeroSlots.empty()) {
            return true;
        }

        std::vector<uint8_t> batchBuf = curCtrlBuf;
        auto* batch = reinterpret_cast<NV_GPU_CLK_VFP_CONTROL_255*>(batchBuf.data());
        batch->version = uint32_t(sizeof(NV_GPU_CLK_VFP_CONTROL_255)) | (1u << 16);
        memset(batch->mask, 0, sizeof(batch->mask));
        for (int slot : nonZeroSlots) {
            setBit256(batch->mask, slot);
            batch->entries[slot].freq_delta_khz = 0;
        }
        if (setCtrl(gpu, batch) == NVAPI_OK) {
            return true;
        }

        for (int slot : nonZeroSlots) {
            std::vector<uint8_t> singleBuf = curCtrlBuf;
            auto* single = reinterpret_cast<NV_GPU_CLK_VFP_CONTROL_255*>(singleBuf.data());
            single->version = uint32_t(sizeof(NV_GPU_CLK_VFP_CONTROL_255)) | (1u << 16);
            memset(single->mask, 0, sizeof(single->mask));
            setBit256(single->mask, slot);
            single->entries[slot].freq_delta_khz = 0;
            NvAPI_Status st = setCtrl(gpu, single);
            if (st != NVAPI_OK) {
                wchar_t buf[200]{};
                swprintf_s(buf, L"NVAPI retornou erro (%d) ao redefinir curva V/F.", st);
                error = buf;
                return false;
            }
        }
        return true;
    }

    void pollLive(const char* gpuName, bool demo, int& outUv, int& outKhz) {
        if (demo || !init()) {
            static int tick = 0;
            tick = (tick + 1) % 4;
            outUv = 950000 + tick * 6250;
            outKhz = 1800000 + tick * 15000;
            return;
        }
        NvPhysicalGpuHandle gpu = findGpu(gpuName);
        if (!gpu) return;
        auto getVolt = resolve<NvAPI_Status(__cdecl*)(NvPhysicalGpuHandle, NV_GPU_CURRENT_VOLTAGE*)>(ID_NvAPI_GPU_GetCurrentVoltage);
        auto getClocks = resolve<NvAPI_Status(__cdecl*)(NvPhysicalGpuHandle, NV_GPU_CLOCK_FREQUENCIES*)>(ID_NvAPI_GPU_GetAllClockFrequencies);
        if (getVolt) {
            for (uint32_t ver : { uint32_t(sizeof(NV_GPU_CURRENT_VOLTAGE) | (1u << 16)), uint32_t(sizeof(NV_GPU_CURRENT_VOLTAGE) | (2u << 16)) }) {
                NV_GPU_CURRENT_VOLTAGE v{};
                v.version = ver;
                if (getVolt(gpu, &v) == NVAPI_OK && v.voltage_uv >= 500000 && v.voltage_uv <= 1350000) {
                    outUv = int(v.voltage_uv);
                    break;
                }
            }
        }
        if (getClocks) {
            for (uint32_t ver : { uint32_t(sizeof(NV_GPU_CLOCK_FREQUENCIES) | (2u << 16)), uint32_t(sizeof(NV_GPU_CLOCK_FREQUENCIES) | (1u << 16)) }) {
                NV_GPU_CLOCK_FREQUENCIES c{};
                c.version = ver;
                c.clockType = 0;
                if (getClocks(gpu, &c) == NVAPI_OK && c.domain[0].bIsPresent && c.domain[0].frequency > 0) {
                    outKhz = int(c.domain[0].frequency);
                    break;
                }
            }
        }
        if (outKhz <= 0) outKhz = 1650000;
        if (outUv <= 0) {
            double ratio = std::clamp((outKhz / 1000.0 - 700.0) / 1350.0, 0.0, 1.0);
            outUv = int(std::lround((725.0 + ratio * 325.0) / 6.25)) * 6250;
        }
    }

    bool applyCurve(const VfCurveData& data, bool demo, std::wstring& error) {
        if (demo) {
            if (data.gpu_uuid[0] != '\0') {
                sessionCurveCache()[data.gpu_uuid] = data;
            }
            return true;
        }
        if (!init()) {
            error = L"NVAPI64 n\u00e3o dispon\u00edvel neste sistema.";
            return false;
        }
        NvPhysicalGpuHandle gpu = findGpu(data.gpu_name);
        if (!gpu) {
            error = L"GPU NVIDIA n\u00e3o encontrada via NVAPI.";
            return false;
        }

        auto getInfo = resolve<NvAPI_Status(__cdecl*)(NvPhysicalGpuHandle, NV_GPU_CLK_VFP_INFO*)>(ID_NvAPI_GPU_ClkVfPointsGetInfo);
        auto getCtrl = resolve<NvAPI_Status(__cdecl*)(NvPhysicalGpuHandle, NV_GPU_CLK_VFP_CONTROL_255*)>(ID_NvAPI_GPU_ClkVfPointsGetControl);
        auto setCtrl = resolve<NvAPI_Status(__cdecl*)(NvPhysicalGpuHandle, NV_GPU_CLK_VFP_CONTROL_255*)>(ID_NvAPI_GPU_ClkVfPointsSetControl);
        if (!getInfo || !getCtrl || !setCtrl) {
            error = L"Driver NVIDIA n\u00e3o exp\u00f5e controle V/F Boost 3.0.";
            return false;
        }

        std::vector<uint8_t> infoBuf(sizeof(NV_GPU_CLK_VFP_INFO), 0);
        auto* info = reinterpret_cast<NV_GPU_CLK_VFP_INFO*>(infoBuf.data());
        info->version = uint32_t(sizeof(NV_GPU_CLK_VFP_INFO)) | (1u << 16);

        NvAPI_Status stInfo = getInfo(gpu, info);
        if (stInfo != NVAPI_OK) {
            wchar_t buf[240]{};
            swprintf_s(buf, L"O driver NVIDIA rejeitou a tabela VFP (status: %d).", stInfo);
            error = buf;
            return false;
        }

        // Read-modify-write: le buffer completo de GetControl para preservar type e campos internos
        std::vector<uint8_t> curCtrlBuf(sizeof(NV_GPU_CLK_VFP_CONTROL_255), 0);
        auto* curCtrl = reinterpret_cast<NV_GPU_CLK_VFP_CONTROL_255*>(curCtrlBuf.data());
        curCtrl->version = uint32_t(sizeof(NV_GPU_CLK_VFP_CONTROL_255)) | (1u << 16);
        memcpy(curCtrl->mask, info->mask, sizeof(curCtrl->mask));
        NvAPI_Status stCtrl = getCtrl(gpu, curCtrl);
        if (stCtrl != NVAPI_OK) {
            wchar_t buf[220]{};
            swprintf_s(buf, L"Falha ao ler offsets atuais da curva V/F (status: %d).", stCtrl);
            error = buf;
            return false;
        }

        // Mapeia apenas pontos editaveis (type == 0 && voltage_based == 1)
        std::vector<std::pair<int, int>> updates;
        updates.reserve(data.point_count);
        for (int i = 0; i < data.point_count; ++i) {
            int slot = data.points[i].slot_index;
            if (!isEditableCorePoint(info, slot)) {
                int ordinal = 0;
                slot = -1;
                for (int s = 0; s < NVAPI_MAX_VFP_POINTS; ++s) {
                    if (!isEditableCorePoint(info, s)) continue;
                    if (ordinal == i) { slot = s; break; }
                    ++ordinal;
                }
            }
            if (isEditableCorePoint(info, slot)) {
                updates.emplace_back(slot, data.points[i].offset_khz);
            }
        }

        if (updates.empty()) {
            error = L"Nenhum ponto V/F edit\u00e1vel encontrado na tabela da GPU.";
            return false;
        }

        // Metodo 1 (Padrao Ampere/Turing/Ada): 255 pts x 36B at +0x44, offset at +0x14, preservando entries[slot].type de GetControl
        NvAPI_Status lastErr = NVAPI_OK;
        for (const auto& [slot, desiredDelta] : updates) {
            if (curCtrl->entries[slot].freq_delta_khz == desiredDelta) continue;

            std::vector<uint8_t> singleBuf = curCtrlBuf;
            auto* single = reinterpret_cast<NV_GPU_CLK_VFP_CONTROL_255*>(singleBuf.data());
            single->version = uint32_t(sizeof(NV_GPU_CLK_VFP_CONTROL_255)) | (1u << 16);
            memset(single->mask, 0, sizeof(single->mask));
            setBit256(single->mask, slot);
            single->entries[slot].freq_delta_khz = desiredDelta;

            NvAPI_Status st = setCtrl(gpu, single);
            if (st != NVAPI_OK) {
                lastErr = st;
                break;
            }
        }

        if (lastErr != NVAPI_OK) {
            wchar_t buf[200]{};
            swprintf_s(buf, L"NVAPI retornou erro (%d) ao aplicar curva V/F. Execute o NVIDIA OC como Administrador.", lastErr);
            error = buf;
            return false;
        }

        // Verifica readback real do driver
        std::vector<uint8_t> verifyBuf(sizeof(NV_GPU_CLK_VFP_CONTROL_255), 0);
        auto* verifyCtrl = reinterpret_cast<NV_GPU_CLK_VFP_CONTROL_255*>(verifyBuf.data());
        verifyCtrl->version = uint32_t(sizeof(NV_GPU_CLK_VFP_CONTROL_255)) | (1u << 16);
        memcpy(verifyCtrl->mask, info->mask, sizeof(verifyCtrl->mask));

        bool verified = false;
        if (getCtrl(gpu, verifyCtrl) == NVAPI_OK) {
            verified = true;
            for (const auto& [slot, desiredDelta] : updates) {
                int actual = verifyCtrl->entries[slot].freq_delta_khz;
                // O driver NVIDIA arredonda em passos de 15 MHz (15000 kHz)
                if (std::abs(actual - desiredDelta) > 15000) {
                    verified = false;
                    break;
                }
            }
        }

        // Metodo 2 (Fallback Blackwell 128x72B at +0x20, offset at +0x00)
        if (!verified) {
            for (const auto& [slot, desiredDelta] : updates) {
                if (slot >= 128) continue;
                std::vector<uint8_t> singleBuf = curCtrlBuf;
                auto* single128 = reinterpret_cast<NV_GPU_CLK_VFP_CONTROL_128*>(singleBuf.data());
                single128->version = uint32_t(sizeof(NV_GPU_CLK_VFP_CONTROL_128)) | (1u << 16);
                memset(single128->mask, 0, sizeof(single128->mask));
                setBit128(single128->mask, slot);
                single128->entries[slot].freq_delta_khz = desiredDelta;

                NvAPI_Status st = setCtrl(gpu, reinterpret_cast<NV_GPU_CLK_VFP_CONTROL_255*>(single128));
                if (st != NVAPI_OK) {
                    lastErr = st;
                    break;
                }
            }

            if (lastErr == NVAPI_OK && getCtrl(gpu, verifyCtrl) == NVAPI_OK) {
                const auto* verify128 = reinterpret_cast<const NV_GPU_CLK_VFP_CONTROL_128*>(verifyBuf.data());
                verified = true;
                for (const auto& [slot, desiredDelta] : updates) {
                    if (slot >= 128) continue;
                    int actual = verify128->entries[slot].freq_delta_khz;
                    if (std::abs(actual - desiredDelta) > 15000) {
                        verified = false;
                        break;
                    }
                }
            }
        }

        if (!verified) {
            error = L"O driver NVIDIA aceitou a chamada mas n\u00e3o aplicou os offsets na tabela V/F desta GPU.";
            return false;
        }

        if (data.gpu_uuid[0] != '\0') {
            sessionCurveCache()[data.gpu_uuid] = data;
        }
        return true;
    }
};

struct EditorState {
    NvApiVfBackend backend;
    VfCurveData curve{};
    bool demo = false;
    bool dark = true;
    bool english = false;
    bool applied = false;
    int selectedIndex = -1;
    int hoverIndex = -1;
    bool dragging = false;
    int dragStartY = 0;
    int dragStartFreqKhz[VF_MAX_POINTS]{};
    std::wstring statusText;
    HFONT uiFont = nullptr;
    HFONT boldFont = nullptr;
    HWND toolTips = nullptr;

    static constexpr int MIN_MV = 700;
    static constexpr int MAX_MV = 1250;
    static constexpr int MIN_MHZ = 600;
    static constexpr int MAX_MHZ = 3400;

    RECT graphRect(HWND hwnd) const {
        RECT rc{};
        GetClientRect(hwnd, &rc);
        return RECT{ 58, 54, rc.right - 46, rc.bottom - 92 };
    }

    POINT pointToScreen(const RECT& g, int voltageUv, int freqKhz) const {
        double mv = voltageUv / 1000.0;
        double mhz = freqKhz / 1000.0;
        double nx = std::clamp((mv - MIN_MV) / double(MAX_MV - MIN_MV), 0.0, 1.0);
        double ny = std::clamp((mhz - MIN_MHZ) / double(MAX_MHZ - MIN_MHZ), 0.0, 1.0);
        int x = g.left + int(std::lround(nx * (g.right - g.left)));
        int y = g.bottom - int(std::lround(ny * (g.bottom - g.top)));
        return POINT{ x, y };
    }

    int screenYToFreqKhz(const RECT& g, int y) const {
        double ny = std::clamp(double(g.bottom - y) / double(std::max<long>(1, g.bottom - g.top)), 0.0, 1.0);
        double mhz = MIN_MHZ + ny * (MAX_MHZ - MIN_MHZ);
        int stepMhz = (GetKeyState(VK_CONTROL) & 0x8000) ? 15 : 1;
        int snappedMhz = int(std::lround(mhz / stepMhz)) * stepMhz;
        return std::clamp(snappedMhz, MIN_MHZ, MAX_MHZ) * 1000;
    }

    void enforceLockConstraint() {
        if (curve.locked_index < 0 || curve.locked_index >= curve.point_count) return;
        int lockIdx = curve.locked_index;
        int lockFreq = curve.points[lockIdx].base_freq_khz + curve.points[lockIdx].offset_khz;
        for (int i = 0; i < curve.point_count; ++i) {
            curve.points[i].locked = (i == lockIdx);
            if (i > lockIdx) {
                curve.points[i].offset_khz = lockFreq - curve.points[i].base_freq_khz;
            }
        }
    }

    void toggleLockSelected() {
        if (selectedIndex < 0 || selectedIndex >= curve.point_count) return;
        if (curve.locked_index == selectedIndex) {
            curve.points[selectedIndex].locked = false;
            curve.locked_index = -1;
            updateStatus();
        } else {
            curve.locked_index = selectedIndex;
            enforceLockConstraint();
            updateStatus();
        }
    }

    void updateStatus() {
        int idx = hoverIndex >= 0 ? hoverIndex : selectedIndex;
        wchar_t buf[256]{};
        if (idx >= 0 && idx < curve.point_count) {
            const auto& pt = curve.points[idx];
            double mv = pt.voltage_uv / 1000.0;
            int targetMhz = (pt.base_freq_khz + pt.offset_khz) / 1000;
            int deltaMhz = pt.offset_khz / 1000;
            const wchar_t* lockTag = (curve.locked_index == idx)
                ? (english ? L" [LOCKED - Press L to unlock]" : L" [TRAVADO - Pressione L para destravar]")
                : (english ? L" [L: Lock | Shift+Drag: Move all | Ctrl+Drag: Linear]" : L" [L: Travar | Shift+Arrastar: Mover curva | Ctrl+Arrastar: Linear]");
            swprintf_s(buf, english
                ? L"Node #%d: %.1f mV  |  Target: %d MHz (%+d MHz)%s"
                : L"N\u00f3 #%d: %.1f mV  |  Alvo: %d MHz (%+d MHz)%s",
                idx + 1, mv, targetMhz, deltaMhz, lockTag);
        } else if (backend.isSynthesized()) {
            swprintf_s(buf, english
                ? L"NVAPI VFP table status %d (compatibility view) — live telemetry active"
                : L"Tabela NVAPI VFP status %d (modo compatibilidade) — telemetria ao vivo ativa",
                backend.getLastStatus());
        } else {
            swprintf_s(buf, english
                ? L"Drag nodes to edit V/F curve | Shift+Drag: shift all | Ctrl+Drag: linear slope | L: lock voltage/clock"
                : L"Arraste os n\u00f3s para editar | Shift+Arrastar: mover toda curva | Ctrl+Arrastar: inclina\u00e7\u00e3o linear | L: travar ponto");
        }
        statusText = buf;
    }

    void paint(HWND hwnd) {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);

        HDC mem = CreateCompatibleDC(hdc);
        HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
        HGDIOBJ oldBmp = SelectObject(mem, bmp);

        COLORREF colBg = dark ? RGB(26, 29, 33) : RGB(242, 244, 247);
        COLORREF colPlot = dark ? RGB(18, 20, 23) : RGB(255, 255, 255);
        COLORREF colGrid = dark ? RGB(44, 49, 56) : RGB(222, 226, 232);
        COLORREF colAxisText = dark ? RGB(175, 182, 192) : RGB(75, 82, 92);
        COLORREF colTitle = dark ? RGB(238, 241, 245) : RGB(24, 28, 34);
        COLORREF colBaseLine = dark ? RGB(95, 105, 118) : RGB(155, 165, 178);
        COLORREF colCurve = RGB(0, 174, 255);
        COLORREF colNode = RGB(255, 196, 0);
        COLORREF colNodeSel = RGB(255, 72, 72);
        COLORREF colLock = RGB(235, 64, 52);
        COLORREF colLive = RGB(76, 217, 100);

        HBRUSH bg = CreateSolidBrush(colBg);
        FillRect(mem, &rc, bg);
        DeleteObject(bg);

        SetBkMode(mem, TRANSPARENT);
        HGDIOBJ oldFont = SelectObject(mem, boldFont);
        SetTextColor(mem, colTitle);
        wchar_t header[256]{};
        swprintf_s(header, english
            ? L"Voltage / Frequency Curve Editor (MSI Afterburner Mode) \u2014 %S%s"
            : L"Editor de Curva Tens\u00e3o / Frequ\u00eancia (Modo MSI Afterburner) \u2014 %S%s",
            curve.gpu_name, demo ? (english ? L" [DEMO]" : L" [DEMONSTRA\u00c7\u00c3O]") : L"");
        RECT rHeader{ 16, 10, rc.right - 16, 34 };
        DrawTextW(mem, header, -1, &rHeader, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        RECT g = graphRect(hwnd);
        HBRUSH plotBg = CreateSolidBrush(colPlot);
        FillRect(mem, &g, plotBg);
        DeleteObject(plotBg);

        HPEN borderPen = CreatePen(PS_SOLID, 1, dark ? RGB(70, 77, 86) : RGB(170, 178, 188));
        HGDIOBJ oldPen = SelectObject(mem, borderPen);
        HGDIOBJ oldBrush = SelectObject(mem, GetStockObject(NULL_BRUSH));
        Rectangle(mem, g.left, g.top, g.right, g.bottom);

        SelectObject(mem, uiFont);
        SetTextColor(mem, colAxisText);

        HPEN gridPen = CreatePen(PS_DOT, 1, colGrid);
        SelectObject(mem, gridPen);
        for (int mhz = 600; mhz <= 3400; mhz += 200) {
            POINT p = pointToScreen(g, MIN_MV * 1000, mhz * 1000);
            MoveToEx(mem, g.left + 1, p.y, nullptr);
            LineTo(mem, g.right - 1, p.y);
            wchar_t lbl[24]{};
            swprintf_s(lbl, L"%d", mhz);
            RECT rLbl{ 4, p.y - 8, g.left - 6, p.y + 8 };
            DrawTextW(mem, lbl, -1, &rLbl, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        }

        for (int mv = 700; mv <= 1250; mv += 25) {
            POINT p = pointToScreen(g, mv * 1000, MIN_MHZ * 1000);
            MoveToEx(mem, p.x, g.top + 1, nullptr);
            LineTo(mem, p.x, g.bottom - 1);
            wchar_t lbl[24]{};
            swprintf_s(lbl, L"%d", mv);
            RECT rLbl{ p.x - 16, g.bottom + 6, p.x + 16, g.bottom + 22 };
            DrawTextW(mem, lbl, -1, &rLbl, DT_CENTER | DT_TOP | DT_SINGLELINE);
        }
        DeleteObject(gridPen);

        RECT rYUnit{ 4, g.top - 22, g.left - 6, g.top - 9 };
        DrawTextW(mem, L"MHz", -1, &rYUnit, DT_RIGHT | DT_BOTTOM | DT_SINGLELINE);
        RECT rXUnit{ g.right + 20, g.bottom + 6, rc.right - 4, g.bottom + 22 };
        DrawTextW(mem, L"mV", -1, &rXUnit, DT_LEFT | DT_TOP | DT_SINGLELINE);

        if (curve.point_count > 1) {
            HPEN basePen = CreatePen(PS_DASH, 1, colBaseLine);
            SelectObject(mem, basePen);
            for (int i = 0; i < curve.point_count; ++i) {
                POINT p = pointToScreen(g, curve.points[i].voltage_uv, curve.points[i].base_freq_khz);
                if (i == 0) MoveToEx(mem, p.x, p.y, nullptr);
                else LineTo(mem, p.x, p.y);
            }
            DeleteObject(basePen);

            HPEN curvePen = CreatePen(PS_SOLID, 2, colCurve);
            SelectObject(mem, curvePen);
            for (int i = 0; i < curve.point_count; ++i) {
                int targetFreq = curve.points[i].base_freq_khz + curve.points[i].offset_khz;
                POINT p = pointToScreen(g, curve.points[i].voltage_uv, targetFreq);
                if (i == 0) MoveToEx(mem, p.x, p.y, nullptr);
                else LineTo(mem, p.x, p.y);
            }
            DeleteObject(curvePen);
        }

        if (curve.locked_index >= 0 && curve.locked_index < curve.point_count) {
            const auto& lp = curve.points[curve.locked_index];
            POINT p = pointToScreen(g, lp.voltage_uv, lp.base_freq_khz + lp.offset_khz);
            HPEN lockPen = CreatePen(PS_DASHDOT, 1, colLock);
            SelectObject(mem, lockPen);
            MoveToEx(mem, p.x, g.top + 1, nullptr);
            LineTo(mem, p.x, g.bottom - 1);
            MoveToEx(mem, g.left + 1, p.y, nullptr);
            LineTo(mem, g.right - 1, p.y);
            DeleteObject(lockPen);
        }

        if (curve.live_voltage_uv > 0 && curve.live_freq_khz > 0) {
            POINT livePt = pointToScreen(g, curve.live_voltage_uv, curve.live_freq_khz);
            HPEN livePen = CreatePen(PS_DOT, 1, colLive);
            SelectObject(mem, livePen);
            MoveToEx(mem, livePt.x, g.top + 1, nullptr);
            LineTo(mem, livePt.x, g.bottom - 1);
            MoveToEx(mem, g.left + 1, livePt.y, nullptr);
            LineTo(mem, g.right - 1, livePt.y);
            DeleteObject(livePen);

            HBRUSH liveBrush = CreateSolidBrush(colLive);
            SelectObject(mem, liveBrush);
            Ellipse(mem, livePt.x - 5, livePt.y - 5, livePt.x + 5, livePt.y + 5);
            DeleteObject(liveBrush);
        }

        for (int i = 0; i < curve.point_count; ++i) {
            int targetFreq = curve.points[i].base_freq_khz + curve.points[i].offset_khz;
            POINT p = pointToScreen(g, curve.points[i].voltage_uv, targetFreq);
            bool isSel = (i == selectedIndex || i == hoverIndex);
            bool isLock = (i == curve.locked_index);
            int r = isSel ? 5 : 3;
            COLORREF c = isLock ? colLock : (isSel ? colNodeSel : colNode);
            HBRUSH br = CreateSolidBrush(c);
            HPEN pn = CreatePen(PS_SOLID, 1, dark ? RGB(15, 17, 20) : RGB(40, 44, 50));
            SelectObject(mem, br);
            SelectObject(mem, pn);
            Rectangle(mem, p.x - r, p.y - r, p.x + r + 1, p.y + r + 1);
            DeleteObject(br);
            DeleteObject(pn);
        }

        SetTextColor(mem, colTitle);
        RECT rStatus{ 16, rc.bottom - 64, rc.right - 230, rc.bottom - 44 };
        DrawTextW(mem, statusText.c_str(), -1, &rStatus, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        wchar_t liveText[96]{};
        swprintf_s(liveText, english
            ? L"Live: %d mV | %d MHz"
            : L"Atual: %d mV | %d MHz",
            curve.live_voltage_uv / 1000, curve.live_freq_khz / 1000);
        SetTextColor(mem, colLive);
        RECT rLive{ rc.right - 224, rc.bottom - 64, rc.right - 16, rc.bottom - 44 };
        DrawTextW(mem, liveText, -1, &rLive, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

        SelectObject(mem, oldFont);
        SelectObject(mem, oldPen);
        SelectObject(mem, oldBrush);
        DeleteObject(borderPen);

        BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldBmp);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(hwnd, &ps);
    }

    int hitTestNode(HWND hwnd, int mx, int my) const {
        RECT g = graphRect(hwnd);
        int bestIdx = -1;
        int bestDistSq = 11 * 11;
        for (int i = 0; i < curve.point_count; ++i) {
            int targetFreq = curve.points[i].base_freq_khz + curve.points[i].offset_khz;
            POINT p = pointToScreen(g, curve.points[i].voltage_uv, targetFreq);
            int dx = mx - p.x;
            int dy = my - p.y;
            int d2 = dx * dx + dy * dy;
            if (d2 <= bestDistSq) {
                bestDistSq = d2;
                bestIdx = i;
            }
        }
        return bestIdx;
    }
};

constexpr int ID_BTN_APPLY = 2001;
constexpr int ID_BTN_RESET = 2002;
constexpr int ID_BTN_LOCK  = 2003;
constexpr int ID_BTN_CLOSE = 2004;
constexpr UINT_PTR TIMER_LIVE_POLL = 1;

void applyDarkThemeToWindow(HWND hwnd, bool dark) {
    BOOL useDark = dark ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, 20, &useDark, sizeof(useDark));
    HMODULE ux = GetModuleHandleW(L"uxtheme.dll");
    if (ux) {
        using fnAllowDark = bool(WINAPI*)(HWND, bool);
        auto allow = reinterpret_cast<fnAllowDark>(GetProcAddress(ux, MAKEINTRESOURCEA(133)));
        if (allow) allow(hwnd, dark);
    }
}

LRESULT CALLBACK VfEditorWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<EditorState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            st = reinterpret_cast<EditorState*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            auto smallIcon = reinterpret_cast<HICON>(LoadImageW(cs->hInstance, MAKEINTRESOURCEW(101), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR | LR_SHARED));
            auto bigIcon = reinterpret_cast<HICON>(LoadImageW(cs->hInstance, MAKEINTRESOURCEW(101), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR | LR_SHARED));
            if (smallIcon) SendMessageW(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(smallIcon));
            if (bigIcon) SendMessageW(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(bigIcon));
            applyDarkThemeToWindow(hwnd, st->dark);

            st->uiFont = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
            st->boldFont = CreateFontW(-14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

            RECT rc{};
            GetClientRect(hwnd, &rc);
            int btnY = rc.bottom - 38;
            int btnH = 26;

            HWND bLock = CreateWindowExW(0, L"BUTTON", st->english ? L"&Lock Point (L)" : L"&Travar Ponto (L)",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 16, btnY, 128, btnH, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_LOCK)), cs->hInstance, nullptr);
            HWND bReset = CreateWindowExW(0, L"BUTTON", st->english ? L"&Reset Curve" : L"&Redefinir Curva",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 152, btnY, 120, btnH, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_RESET)), cs->hInstance, nullptr);
            HWND bApply = CreateWindowExW(0, L"BUTTON", st->english ? L"&Apply Curve" : L"&Aplicar Curva",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, rc.right - 228, btnY, 108, btnH, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_APPLY)), cs->hInstance, nullptr);
            HWND bClose = CreateWindowExW(0, L"BUTTON", st->english ? L"&Close" : L"&Fechar",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, rc.right - 112, btnY, 96, btnH, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_CLOSE)), cs->hInstance, nullptr);

            for (HWND b : { bLock, bReset, bApply, bClose }) {
                SendMessageW(b, WM_SETFONT, (WPARAM)st->uiFont, TRUE);
                if (st->dark) SetWindowTheme(b, L"DarkMode_Explorer", nullptr);
            }

            st->toolTips = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
                WS_POPUP | TTS_ALWAYSTIP, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                hwnd, nullptr, cs->hInstance, nullptr);
            if (st->toolTips) {
                struct Hint { HWND target; const wchar_t* text; };
                Hint hints[] = {
                    { bLock,  st->english ? L"L / Alt+L"   : L"L / Alt+T" },
                    { bReset, L"Alt+R" },
                    { bApply, L"Alt+A" },
                    { bClose, st->english ? L"Esc / Alt+C" : L"Esc / Alt+F" },
                };
                for (const auto& h : hints) {
                    TOOLINFOW ti{};
                    ti.cbSize = sizeof(ti);
                    ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
                    ti.hwnd = hwnd;
                    ti.uId = reinterpret_cast<UINT_PTR>(h.target);
                    ti.lpszText = const_cast<wchar_t*>(h.text);
                    SendMessageW(st->toolTips, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
                }
            }

            st->updateStatus();
            SetTimer(hwnd, TIMER_LIVE_POLL, 1000, nullptr);
            return 0;
        }
        case WM_TIMER: {
            if (wParam == TIMER_LIVE_POLL && st) {
                st->backend.pollLive(st->curve.gpu_name, st->demo, st->curve.live_voltage_uv, st->curve.live_freq_khz);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            if (st) st->paint(hwnd);
            return 0;
        }
        case WM_MOUSEMOVE: {
            if (!st) break;
            int mx = LOWORD(lParam);
            int my = HIWORD(lParam);
            if (st->dragging && st->selectedIndex >= 0) {
                RECT g = st->graphRect(hwnd);
                int newFreq = st->screenYToFreqKhz(g, my);
                int anchorOrig = st->dragStartFreqKhz[st->selectedIndex];
                int deltaFromDragStart = newFreq - anchorOrig;

                bool shiftHeld = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
                bool ctrlHeld = (GetKeyState(VK_CONTROL) & 0x8000) != 0;

                if (shiftHeld) {
                    for (int i = 0; i < st->curve.point_count; ++i) {
                        int target = st->dragStartFreqKhz[i] + deltaFromDragStart;
                        st->curve.points[i].offset_khz = target - st->curve.points[i].base_freq_khz;
                    }
                } else if (ctrlHeld && st->curve.point_count > 1) {
                    int n = st->curve.point_count;
                    for (int i = 0; i < n; ++i) {
                        double weight = (st->selectedIndex > 0 && i <= st->selectedIndex)
                            ? double(i) / double(st->selectedIndex)
                            : (n - 1 > st->selectedIndex ? double(n - 1 - i) / double(n - 1 - st->selectedIndex) : 1.0);
                        int target = st->dragStartFreqKhz[i] + int(std::lround(deltaFromDragStart * weight));
                        st->curve.points[i].offset_khz = target - st->curve.points[i].base_freq_khz;
                    }
                } else {
                    st->curve.points[st->selectedIndex].offset_khz = newFreq - st->curve.points[st->selectedIndex].base_freq_khz;
                }

                st->enforceLockConstraint();
                st->updateStatus();
                InvalidateRect(hwnd, nullptr, FALSE);
            } else {
                int hit = st->hitTestNode(hwnd, mx, my);
                if (hit != st->hoverIndex) {
                    st->hoverIndex = hit;
                    st->updateStatus();
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;
        }
        case WM_LBUTTONDOWN: {
            if (!st) break;
            int mx = LOWORD(lParam);
            int my = HIWORD(lParam);
            int hit = st->hitTestNode(hwnd, mx, my);
            st->selectedIndex = hit;
            if (hit >= 0) {
                st->dragging = true;
                st->dragStartY = my;
                for (int i = 0; i < st->curve.point_count; ++i) {
                    st->dragStartFreqKhz[i] = st->curve.points[i].base_freq_khz + st->curve.points[i].offset_khz;
                }
                SetCapture(hwnd);
            }
            SetFocus(hwnd);
            st->updateStatus();
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_LBUTTONUP: {
            if (st && st->dragging) {
                st->dragging = false;
                ReleaseCapture();
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_KEYDOWN: {
            if (!st) break;
            if (wParam == 'L' || wParam == 'l') {
                st->toggleLockSelected();
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (wParam == VK_ESCAPE) {
                DestroyWindow(hwnd);
                return 0;
            }
            if ((wParam == VK_LEFT || wParam == VK_RIGHT) && st->curve.point_count > 0) {
                if (st->selectedIndex < 0) {
                    st->selectedIndex = st->curve.point_count / 2;
                } else if (wParam == VK_LEFT && st->selectedIndex > 0) {
                    st->selectedIndex--;
                } else if (wParam == VK_RIGHT && st->selectedIndex < st->curve.point_count - 1) {
                    st->selectedIndex++;
                }
                st->updateStatus();
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if ((wParam == VK_UP || wParam == VK_DOWN) && st->curve.point_count > 0) {
                if (st->selectedIndex < 0) {
                    st->selectedIndex = st->curve.point_count / 2;
                }
                int step = (GetKeyState(VK_SHIFT) & 0x8000) ? 15000 : 1000;
                int delta = (wParam == VK_UP ? step : -step);
                if (GetKeyState(VK_CONTROL) & 0x8000) {
                    for (int i = 0; i < st->curve.point_count; ++i) {
                        st->curve.points[i].offset_khz += delta;
                    }
                } else {
                    st->curve.points[st->selectedIndex].offset_khz += delta;
                }
                st->enforceLockConstraint();
                st->updateStatus();
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            break;
        }
        case WM_COMMAND: {
            if (!st) break;
            int id = LOWORD(wParam);
            if (id == ID_BTN_CLOSE) {
                DestroyWindow(hwnd);
                return 0;
            }
            if (id == ID_BTN_LOCK) {
                st->toggleLockSelected();
                SetFocus(hwnd);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (id == ID_BTN_RESET) {
                for (int i = 0; i < st->curve.point_count; ++i) {
                    st->curve.points[i].offset_khz = 0;
                    st->curve.points[i].locked = false;
                }
                st->curve.locked_index = -1;
                if (st->curve.gpu_uuid[0] != '\0') {
                    sessionCurveCache().erase(st->curve.gpu_uuid);
                }
                SetFocus(hwnd);
                st->updateStatus();
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (id == ID_BTN_APPLY) {
                std::wstring err;
                if (st->backend.applyCurve(st->curve, st->demo, err)) {
                    st->applied = true;
                    DestroyWindow(hwnd);
                } else {
                    MessageBoxW(hwnd, err.c_str(), L"NVIDIA OC - V/F Curve", MB_OK | MB_ICONWARNING);
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
                return 0;
            }
            break;
        }
        case WM_DESTROY: {
            KillTimer(hwnd, TIMER_LIVE_POLL);
            if (GetCapture() == hwnd) ReleaseCapture();
            if (st) {
                if (st->uiFont) DeleteObject(st->uiFont);
                if (st->boldFont) DeleteObject(st->boldFont);
            }
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

extern "C" __declspec(dllexport) uint32_t __cdecl VfGetAbiVersion() {
    return VF_ADDON_ABI_VERSION;
}

extern "C" __declspec(dllexport) BOOL __cdecl VfResetCurve(const char* gpu_uuid, BOOL demo, char* err_buf, int err_buf_len) {
    NvApiVfBackend backend;
    std::wstring err;
    if (!backend.resetCurve(gpu_uuid, demo != FALSE, err)) {
        if (err_buf && err_buf_len > 0) strncpy_s(err_buf, err_buf_len, "Falha ao redefinir curva V/F.", _TRUNCATE);
        return FALSE;
    }
    return TRUE;
}

extern "C" __declspec(dllexport) BOOL __cdecl VfOpenEditor(HWND parent, const char* gpu_uuid, const char* gpu_name, BOOL demo, BOOL dark_theme, int language_code) {
    EditorState state;
    state.demo = (demo != FALSE);
    state.dark = (dark_theme != FALSE);
    state.english = (language_code == 1);

    if (!state.backend.readCurve(gpu_uuid, gpu_name, state.demo, state.curve)) {
        wchar_t msg[256]{};
        swprintf_s(msg, state.english
            ? L"Unable to read GPU Voltage/Frequency table via NVAPI (status: %d)."
            : L"N\u00e3o foi poss\u00edvel ler a tabela Tens\u00e3o/Frequ\u00eancia da GPU via NVAPI (status: %d).",
            state.backend.getLastStatus());
        MessageBoxW(parent, msg, L"NVIDIA OC - V/F Curve", MB_OK | MB_ICONWARNING);
        return FALSE;
    }

    HINSTANCE hInst = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{ sizeof(wc) };
    wc.lpfnWndProc = VfEditorWndProc;
    wc.hInstance = hInst;
    wc.hIcon = reinterpret_cast<HICON>(LoadImageW(hInst, MAKEINTRESOURCEW(101), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR | LR_SHARED));
    wc.hIconSm = reinterpret_cast<HICON>(LoadImageW(hInst, MAKEINTRESOURCEW(101), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR | LR_SHARED));
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"NvidiaOC_VfCurveEditorWindow";
    RegisterClassExW(&wc);

    int width = 980, height = 580;
    RECT prc{};
    GetWindowRect(parent, &prc);
    int x = prc.left + ((prc.right - prc.left) - width) / 2;
    int y = prc.top + ((prc.bottom - prc.top) - height) / 2;

    EnableWindow(parent, FALSE);
    HWND hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME, wc.lpszClassName,
        state.english ? L"Voltage / Frequency Curve Editor" : L"Editor de Curva Tens\u00e3o / Frequ\u00eancia",
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        x, y, width, height, parent, nullptr, hInst, &state);

    if (!hwnd) {
        EnableWindow(parent, TRUE);
        return FALSE;
    }

    ACCEL accelKeys[] = {
        { FVIRTKEY, VK_ESCAPE, ID_BTN_CLOSE },
        { FVIRTKEY, 'L', ID_BTN_LOCK },
        { FVIRTKEY | FALT, WORD(state.english ? 'L' : 'T'), ID_BTN_LOCK },
        { FVIRTKEY | FALT, 'R', ID_BTN_RESET },
        { FVIRTKEY | FALT, 'A', ID_BTN_APPLY },
        { FVIRTKEY | FALT, WORD(state.english ? 'C' : 'F'), ID_BTN_CLOSE },
    };
    HACCEL accelerators = CreateAcceleratorTableW(accelKeys, sizeof(accelKeys) / sizeof(accelKeys[0]));

    SetFocus(hwnd);
    MSG msg{};
    while (IsWindow(hwnd) && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && (msg.hwnd == hwnd || IsChild(hwnd, msg.hwnd))) {
            if (msg.wParam == VK_UP || msg.wParam == VK_DOWN || msg.wParam == VK_LEFT || msg.wParam == VK_RIGHT) {
                SendMessageW(hwnd, WM_KEYDOWN, msg.wParam, msg.lParam);
                continue;
            }
        }
        if (!TranslateAcceleratorW(hwnd, accelerators, &msg) && !IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (accelerators) DestroyAcceleratorTable(accelerators);

    EnableWindow(parent, TRUE);
    SetForegroundWindow(parent);
    return state.applied ? TRUE : FALSE;
}
