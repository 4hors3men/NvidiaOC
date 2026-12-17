#pragma once
#include <array>
#include <optional>
#include <string>
#include <vector>
#include <stdexcept>
#include <cmath>
#include <algorithm>
#include "../third_party/json.hpp"

namespace oc {
using Json = nlohmann::json;
enum Field { CoreOffset, CoreLock, MemoryOffset, MemoryLock, Power, FanInit, FanMin, FanMax, FieldCount };
inline constexpr const char* keys[] = {"core_offset_mhz", "core_lock_mhz", "memory_offset_mhz", "memory_lock_mhz", "power_limit_w", "fan_init_pct", "fan_min_pct", "fan_max_pct"};
inline constexpr const char* labels[] = {"Core Clock Offset", "Lock Core Clock", "Memory Clock Offset", "Lock Memory Clock", "Power Limit", "Init Fan %", "Min Fan %", "Max Fan %"};
enum class FanMode { Simple, Advanced };
struct FanPoint { int temperature=0, percent=0; };
using FanCurve = std::array<FanPoint,5>;
inline FanCurve defaultCurve() { return {{{30,30},{45,40},{60,55},{70,75},{80,100}}}; }
inline void validateCurve(const FanCurve& points) {
    for(size_t i=0;i<points.size();++i) {
        auto point=points[i];
        if(point.temperature<20 || point.temperature>85 || point.percent<0 || point.percent>100)
            throw std::runtime_error("Curva de fan: temperatura de 20 a 85 C e percentual de 0 a 100%.");
        if(i && (point.temperature<=points[i-1].temperature || point.percent<points[i-1].percent))
            throw std::runtime_error("As temperaturas devem ser crescentes, sem repeticao, e os percentuais nao podem diminuir.");
    }
}
inline Json curveJson(const FanCurve& points) {
    Json j=Json::array();for(auto p:points)j.push_back({{"temperature_c",p.temperature},{"fan_pct",p.percent}});return j;
}
inline FanCurve parseCurve(const Json& j) {
    if(!j.is_array() || j.size()!=5)throw std::runtime_error("A curva avancada deve conter exatamente cinco pontos.");
    FanCurve points{};
    for(size_t i=0;i<5;++i) {
        const auto& t=j[i].at("temperature_c");const auto& f=j[i].at("fan_pct");
        if(!t.is_number_integer() || !f.is_number_integer() || t<20 || t>85 || f<0 || f>100)
            throw std::runtime_error("Ponto de fan invalido.");
        points[i]={t.get<int>(),f.get<int>()};
    }
    validateCurve(points);return points;
}
inline FanMode parseFanMode(const std::string& mode) {
    if(mode=="simple")return FanMode::Simple;
    if(mode=="advanced")return FanMode::Advanced;
    throw std::runtime_error("Modo de fan invalido.");
}
struct Profile {
    std::string uuid;
    std::array<std::optional<int>, FieldCount> values{};
    bool rememberValues = false;
    FanMode fanMode=FanMode::Simple;
    FanCurve fanPoints=defaultCurve();
    bool hasFan() const { return fanMode==FanMode::Advanced || values[FanInit].has_value(); }
    bool empty() const { return !hasFan() && std::none_of(values.begin(), values.end(), [](auto v){return v.has_value();}); }
};
// The UI/profile retain the entered value. Only the driver boundary uses half.
// NVML accepts integral MHz: odd inputs truncate the half MHz towards zero.
inline int memoryOffsetForDriver(int entered) { return entered/2; }
inline Profile driverProfile(Profile p) {
    if(p.values[MemoryOffset])p.values[MemoryOffset]=memoryOffsetForDriver(*p.values[MemoryOffset]);
    return p;
}
inline void validate(const Profile& p) {
    for (int i=0; i<FieldCount; ++i) if (p.values[i]) {
        if(i>=FanInit && p.fanMode==FanMode::Advanced)continue;
        int v=*p.values[i];
        int lo=(i==CoreOffset || i==MemoryOffset) ? -10000 : (i>=FanInit ? 0 : 1);
        int hi=i>=FanInit ? 100 : (i==Power ? 2000 : 50000);
        if (v<lo || v>hi) throw std::runtime_error(std::string(labels[i])+": valor fora do intervalo de entrada.");
    }
    validateCurve(p.fanPoints);
    if(p.fanMode==FanMode::Advanced)return;
    int fans=int(p.values[FanInit].has_value())+int(p.values[FanMin].has_value())+int(p.values[FanMax].has_value());
    if (fans!=0 && fans!=3) throw std::runtime_error("Preencha Init, Min e Max Fan juntos, ou deixe os tres vazios.");
    if (fans && !(*p.values[FanMin]<=*p.values[FanInit] && *p.values[FanInit]<=*p.values[FanMax]))
        throw std::runtime_error("Use Min Fan <= Init Fan <= Max Fan.");
}
inline Json toJson(const Profile& p) {
    validate(p);
    Json j={{"schema_version",2},{"gpu_uuid",p.uuid},{"remember_values",p.rememberValues},
            {"fan_mode",p.fanMode==FanMode::Advanced?"advanced":"simple"},{"fan_points",curveJson(p.fanPoints)},
            {"fan_curve",{{"low_c",40},{"high_c",80},{"emergency_c",85}}}};
    for (int i=0;i<FieldCount;++i) j["values"][keys[i]]=p.values[i] ? Json(*p.values[i]) : Json(nullptr);
    return j;
}
inline Profile fromJson(const Json& j) {
    if (!j.is_object() || !j.contains("schema_version") || !j["schema_version"].is_number_integer() || (j["schema_version"]!=1 && j["schema_version"]!=2))
        throw std::runtime_error("Versao de perfil JSON invalida.");
    Profile p;
    p.uuid=j.at("gpu_uuid").get<std::string>();
    if (p.uuid.size()>128) throw std::runtime_error("UUID invalido.");
    if(j["schema_version"]==1)p.rememberValues=j.value("keep_on_close",false);
    else {
        p.rememberValues=j.at("remember_values").get<bool>();
        p.fanMode=parseFanMode(j.at("fan_mode").get<std::string>());
        p.fanPoints=parseCurve(j.at("fan_points"));
    }
    auto& values=j.at("values");
    if (!values.is_object()) throw std::runtime_error("O campo values deve ser um objeto.");
    for(auto it=values.begin();it!=values.end();++it) {
        bool known=false;
        for(auto key:keys) if(it.key()==key) known=true;
        if(!known) throw std::runtime_error("Parametro desconhecido: "+it.key());
    }
    for(int i=0;i<FieldCount;++i) if(values.contains(keys[i]) && !values[keys[i]].is_null()) {
        const auto& v=values[keys[i]];
        if(!v.is_number_integer() || v < -10000 || v > 50000) throw std::runtime_error(std::string(keys[i])+": informe um numero inteiro valido.");
        p.values[i]=v.get<int>();
    }
    if(j.contains("fan_curve") && j["fan_curve"]!=toJson(Profile{})["fan_curve"])
        throw std::runtime_error("A curva simples usa 40-80 C, com protecao a 85 C.");
    validate(p); return p;
}
inline int fanTarget(const Profile& p, int temperature) {
    if(temperature>=85) return 100;
    if(p.fanMode==FanMode::Advanced) {
        if(temperature<=p.fanPoints.front().temperature)return p.fanPoints.front().percent;
        for(size_t i=1;i<p.fanPoints.size();++i) {
            auto a=p.fanPoints[i-1],b=p.fanPoints[i];
            if(temperature<=b.temperature) {
                double t=double(temperature-a.temperature)/(b.temperature-a.temperature);
                return int(std::lround(a.percent+t*(b.percent-a.percent)));
            }
        }
        return p.fanPoints.back().percent;
    }
    double t=std::clamp((temperature-40)/40.0,0.0,1.0);
    return int(std::lround(*p.values[FanMin]+t*(*p.values[FanMax]-*p.values[FanMin])));
}
struct Device { std::string uuid, name, index; };
struct Metrics {
    std::optional<int> core, memory, temperature, hotspot, vram, fan, coreOffset, memoryOffset;
    std::optional<double> power, powerLimit;
    std::string error;
};
struct Result {
    bool ok=true, unsupported=false;
    std::string message;
    static Result fail(std::string s, bool unsupported=false) { return {false,unsupported,std::move(s)}; }
};
struct Backend {
    virtual ~Backend()=default;
    virtual std::vector<Device> discover()=0;
    virtual Metrics metrics(const std::string& uuid)=0;
    virtual Result preflight(const Profile& profile)=0;
    virtual Result set(const std::string& uuid, int field, int value)=0;
    virtual Result reset(const std::string& uuid, int field)=0;
};
}
