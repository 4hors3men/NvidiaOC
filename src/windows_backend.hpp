#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <filesystem>
#include <sstream>
#include <chrono>
#include <map>
#include <cstring>
#include "model.hpp"
#include "../third_party/nvml.h"

namespace oc {
inline std::wstring wide(const std::string& s) {
    if(s.empty()) return {};
    int n=MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),nullptr,0);
    std::wstring r(n,L'\0'); MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),r.data(),n); return r;
}
inline std::string utf8(const std::wstring& s) {
    if(s.empty()) return {};
    int n=WideCharToMultiByte(CP_UTF8,0,s.data(),int(s.size()),nullptr,0,nullptr,nullptr);
    std::string r(n,'\0'); WideCharToMultiByte(CP_UTF8,0,s.data(),int(s.size()),r.data(),n,nullptr,nullptr); return r;
}
inline std::string trim(std::string s) {
    const auto b=s.find_first_not_of(" \r\n\t"); if(b==s.npos) return {};
    return s.substr(b,s.find_last_not_of(" \r\n\t")-b+1);
}
inline std::vector<std::string> csv(const std::string& line) {
    std::vector<std::string> out; std::string current; bool quoted=false;
    for(size_t i=0;i<line.size();++i) {
        char c=line[i];
        if(c=='"') {if(quoted && i+1<line.size() && line[i+1]=='"'){current+='"';++i;} else quoted=!quoted;}
        else if(c==',' && !quoted){out.push_back(trim(current));current.clear();} else current+=c;
    }
    out.push_back(trim(current)); return out;
}
inline std::optional<double> numeric(const std::string& s) {
    try {size_t used=0;auto value=std::stod(trim(s),&used);if(used!=trim(s).size() || !std::isfinite(value))return {};return value;} catch(...){return {};}
}
inline std::wstring systemFolder() {wchar_t b[32768]{};GetSystemDirectoryW(b,32768);return b;}
inline std::wstring nvFolder() {wchar_t b[32768]{};GetEnvironmentVariableW(L"ProgramW6432",b,32768);return std::wstring(b)+L"\\NVIDIA Corporation\\NVSMI";}
inline bool validUuid(const std::string& s) {
    return s.size()>4 && s.size()<100 && s.rfind("GPU-",0)==0 &&
        std::all_of(s.begin()+4,s.end(),[](unsigned char c){return (c>='0'&&c<='9') || (c>='a'&&c<='f') || (c>='A'&&c<='F') || c=='-';});
}
struct ProcessResult {bool ok=false; DWORD code=0; std::string output;};
inline std::wstring quoteArg(const std::wstring& value) {
    std::wstring result=L"\""; size_t slashes=0;
    for(wchar_t c:value) {
        if(c==L'\\'){++slashes;continue;}
        if(c==L'"') result.append(slashes*2+1,L'\\'); else result.append(slashes,L'\\');
        slashes=0;result+=c;
    }
    result.append(slashes*2,L'\\'); result+=L'"';return result;
}
inline ProcessResult runProcess(const std::wstring& exe,const std::vector<std::wstring>& args) {
    if(exe.empty()) return {false,0,"nvidia-smi.exe nao encontrado nas pastas oficiais do driver."};
    SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE}; HANDLE readPipe=nullptr,writePipe=nullptr;
    if(!CreatePipe(&readPipe,&writePipe,&sa,0)) return {false,GetLastError(),"Falha ao criar canal de comunicacao."};
    SetHandleInformation(readPipe,HANDLE_FLAG_INHERIT,0);
    HANDLE nullInput=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,nullptr);
    STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;
    si.wShowWindow=SW_HIDE;si.hStdOutput=writePipe;si.hStdError=writePipe;si.hStdInput=nullInput;
    std::wstring command=quoteArg(exe);for(auto& a:args) command+=L" "+quoteArg(a);
    PROCESS_INFORMATION pi{};
    BOOL launched=CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi);
    DWORD launchError=GetLastError();CloseHandle(writePipe);if(nullInput!=INVALID_HANDLE_VALUE)CloseHandle(nullInput);
    if(!launched){CloseHandle(readPipe);return {false,launchError,"Nao foi possivel executar nvidia-smi (Win32 "+std::to_string(launchError)+")."};}
    ProcessResult r;auto started=GetTickCount64();bool done=false,timedOut=false;
    while(true) {
        DWORD available=0;
        if(PeekNamedPipe(readPipe,nullptr,0,nullptr,&available,nullptr) && available) {
            char buffer[4096];DWORD count=0;
            if(ReadFile(readPipe,buffer,std::min<DWORD>(available,sizeof(buffer)),&count,nullptr) && count) {
                if(r.output.size()<1024*1024) r.output.append(buffer,count);
                continue;
            }
        }
        if(done)break;
        if(GetTickCount64()-started>10000) {TerminateProcess(pi.hProcess,1460);timedOut=true;WaitForSingleObject(pi.hProcess,1000);done=true;}
        else done=WaitForSingleObject(pi.hProcess,20)==WAIT_OBJECT_0;
    }
    GetExitCodeProcess(pi.hProcess,&r.code);
    CloseHandle(pi.hThread);CloseHandle(pi.hProcess);CloseHandle(readPipe);
    r.ok=!timedOut && r.code==0;
    if(timedOut) r.output+="\nTempo limite de 10 segundos excedido; o comando pode ter alterado a GPU.";
    r.output=trim(r.output);return r;
}

class NvidiaBackend:public Backend {
    HMODULE library=nullptr;
    bool initialized=false;
    std::wstring smi;
    std::string initError;
    std::map<std::pair<std::string,int>,bool> modernOffsets;
    std::map<std::string,double> defaultPowerCache;
    template<class F> F symbol(const char* name) {
        FARPROC address=library?GetProcAddress(library,name):nullptr;
        F fn=nullptr;static_assert(sizeof(fn)==sizeof(address));
        std::memcpy(&fn,&address,sizeof(fn));return fn;
    }
    template<class F,class... A> nvmlReturn_t invoke(const char* name,A... args) {
        if(!library)return NVML_ERROR_LIBRARY_NOT_FOUND;
        auto fn=symbol<F>(name);
        return fn ? fn(args...) : NVML_ERROR_FUNCTION_NOT_FOUND;
    }
#define NV_CALL(name, ...) invoke<decltype(&name)>(#name, __VA_ARGS__)
    bool has(const char* name)const{return library && GetProcAddress(library,name);}
    Result result(nvmlReturn_t r) {
        if(r==NVML_SUCCESS)return {};
        auto fn=symbol<decltype(&nvmlErrorString)>("nvmlErrorString");
        return Result::fail(fn?fn(r):"NVML indisponivel",r==NVML_ERROR_NOT_SUPPORTED || r==NVML_ERROR_FUNCTION_NOT_FOUND || r==NVML_ERROR_LIBRARY_NOT_FOUND);
    }
    nvmlDevice_t device(const std::string& uuid) {
        nvmlDevice_t d=nullptr;
        if(initialized) NV_CALL(nvmlDeviceGetHandleByUUID,uuid.c_str(),&d);
        return d;
    }
    ProcessResult command(const std::string& uuid,const std::vector<std::wstring>& args) {
        if(!validUuid(uuid))return {false,0,"UUID de GPU invalido."};
        auto a=std::vector<std::wstring>{L"-i",wide(uuid)};a.insert(a.end(),args.begin(),args.end());return runProcess(smi,a);
    }
    Result smiChange(const std::string& uuid,const std::vector<std::wstring>& args) {
        auto r=command(uuid,args);
        // Exit status, never an English success substring, decides success.
        return r.ok ? Result{} : Result::fail("nvidia-smi ["+std::to_string(r.code)+"] "+r.output,r.code==3 || r.code==13);
    }
    Result offsetInfo(const std::string& uuid,int field,int& current,int& low,int& high) {
        auto d=device(uuid);if(!d)return Result::fail("NVML indisponivel para esta GPU: "+initError,true);
        nvmlClockOffset_t info{};info.version=nvmlClockOffset_v1;info.type=field==CoreOffset?NVML_CLOCK_GRAPHICS:NVML_CLOCK_MEM;info.pstate=NVML_PSTATE_0;
        auto r=NV_CALL(nvmlDeviceGetClockOffsets,d,&info);
        if(r==NVML_SUCCESS && has("nvmlDeviceSetClockOffsets")) {
            modernOffsets[{uuid,field}]=true;current=info.clockOffsetMHz;low=info.minClockOffsetMHz;high=info.maxClockOffsetMHz;return {};
        }
        modernOffsets[{uuid,field}]=false;
        if(field==CoreOffset) {
            r=NV_CALL(nvmlDeviceGetGpcClkVfOffset,d,&current);
            if(r==NVML_SUCCESS)r=NV_CALL(nvmlDeviceGetGpcClkMinMaxVfOffset,d,&low,&high);
            if(!has("nvmlDeviceSetGpcClkVfOffset"))r=NVML_ERROR_FUNCTION_NOT_FOUND;
        } else {
            r=NV_CALL(nvmlDeviceGetMemClkVfOffset,d,&current);
            if(r==NVML_SUCCESS)r=NV_CALL(nvmlDeviceGetMemClkMinMaxVfOffset,d,&low,&high);
            if(!has("nvmlDeviceSetMemClkVfOffset"))r=NVML_ERROR_FUNCTION_NOT_FOUND;
        }
        return result(r);
    }
    std::optional<double> powerQuery(const std::string& uuid,const std::string& field) {
        if(field=="power.default_limit") {
            auto it=defaultPowerCache.find(uuid);
            if(it!=defaultPowerCache.end()) return it->second;
            auto d=device(uuid);
            unsigned int defMw=0;
            if(d && NV_CALL(nvmlDeviceGetPowerManagementDefaultLimit,d,&defMw)==NVML_SUCCESS && defMw>0) {
                double val=defMw/1000.0;
                defaultPowerCache[uuid]=val;
                return val;
            }
        }
        auto r=command(uuid,{L"--query-gpu="+wide(field),L"--format=csv,noheader,nounits"});
        auto val=r.ok?numeric(r.output):std::nullopt;
        if(val && field=="power.default_limit") defaultPowerCache[uuid]=*val;
        return val;
    }
    Result fansSet(const std::string& uuid,std::optional<int> percent) {
        auto d=device(uuid);if(!d)return Result::fail("NVML indisponivel para controle de ventoinhas.",true);
        unsigned int count=0;auto r=NV_CALL(nvmlDeviceGetNumFans,d,&count);
        if(r!=NVML_SUCCESS)return result(r);
        if(!count)return Result::fail("GPU sem ventoinhas controlaveis.",true);
        Result failure;
        for(unsigned int i=0;i<count;++i) {
            r=percent ? NV_CALL(nvmlDeviceSetFanSpeed_v2,d,i,static_cast<unsigned int>(*percent)) : NV_CALL(nvmlDeviceSetDefaultFanSpeed_v2,d,i);
            if(r!=NVML_SUCCESS) {auto detail=result(r);failure=Result::fail("Fan "+std::to_string(i)+": "+detail.message,detail.unsupported);}
        }
        return failure;
    }
public:
    NvidiaBackend() {
        for(auto& dir:{systemFolder(),nvFolder()}) {
            if(smi.empty() && std::filesystem::is_regular_file(dir+L"\\nvidia-smi.exe"))smi=dir+L"\\nvidia-smi.exe";
            if(!library)library=LoadLibraryExW((dir+L"\\nvml.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        }
        auto r=invoke<decltype(&nvmlInit_v2)>("nvmlInit_v2");initialized=r==NVML_SUCCESS;
        if(!initialized)initError=result(r).message;
    }
    ~NvidiaBackend() override {if(initialized)invoke<decltype(&nvmlShutdown)>("nvmlShutdown");if(library)FreeLibrary(library);}
    std::vector<Device> discover() override {
        auto r=runProcess(smi,{L"--query-gpu=index,uuid,name",L"--format=csv,noheader,nounits"});
        std::vector<Device> devices;
        if(r.ok) {
            std::istringstream in(r.output);std::string line;
            while(std::getline(in,line)) {auto row=csv(line);if(row.size()==3 && validUuid(row[1]))devices.push_back({row[1],row[2],row[0]});}
        }
        // Always enumerate NVML too: a partial nvidia-smi result must not
        // prevent discovery of additional accessible adapters. UUID is identity.
        if(initialized) {
            unsigned int n=0;auto nr=NV_CALL(nvmlDeviceGetCount_v2,&n);
            if(nr!=NVML_SUCCESS && devices.empty())throw std::runtime_error(result(nr).message);
            if(nr==NVML_SUCCESS)for(unsigned int i=0;i<n;++i) {
                nvmlDevice_t d=nullptr;char uuid[128]{},name[128]{};
                if(NV_CALL(nvmlDeviceGetHandleByIndex_v2,i,&d)!=NVML_SUCCESS)continue;
                if(NV_CALL(nvmlDeviceGetUUID,d,uuid,128u)!=NVML_SUCCESS || !validUuid(uuid))continue;
                if(std::any_of(devices.begin(),devices.end(),[&](const Device& item){return item.uuid==uuid;}))continue;
                if(NV_CALL(nvmlDeviceGetName,d,name,128u)!=NVML_SUCCESS)lstrcpyA(name,"NVIDIA GPU");
                devices.push_back({uuid,name,std::to_string(i)});
            }
        }
        if(devices.empty())throw std::runtime_error("Nenhuma GPU NVIDIA encontrada. "+r.output+" "+initError);
        return devices;
    }
    Metrics metrics(const std::string& uuid) override {
        Metrics m;auto d=device(uuid);
        if(d) {
            unsigned int v=0;
            if(NV_CALL(nvmlDeviceGetClockInfo,d,NVML_CLOCK_GRAPHICS,&v)==NVML_SUCCESS)m.core=int(v);
            if(NV_CALL(nvmlDeviceGetClockInfo,d,NVML_CLOCK_MEM,&v)==NVML_SUCCESS)m.memory=int(v);
            if(NV_CALL(nvmlDeviceGetTemperature,d,NVML_TEMPERATURE_GPU,&v)==NVML_SUCCESS)m.temperature=int(v);
            if(NV_CALL(nvmlDeviceGetFanSpeed,d,&v)==NVML_SUCCESS)m.fan=int(v);
            if(NV_CALL(nvmlDeviceGetPowerUsage,d,&v)==NVML_SUCCESS)m.power=v/1000.0;
            if(NV_CALL(nvmlDeviceGetPowerManagementLimit,d,&v)==NVML_SUCCESS)m.powerLimit=v/1000.0;
            nvmlFieldValue_t value{};value.fieldId=NVML_FI_DEV_MEMORY_TEMP;
            if(NV_CALL(nvmlDeviceGetFieldValues,d,1,&value)==NVML_SUCCESS && value.nvmlReturn==NVML_SUCCESS) {
                std::optional<int> temp;
                if(value.valueType==NVML_VALUE_TYPE_UNSIGNED_INT)temp=int(value.value.uiVal);
                if(value.valueType==NVML_VALUE_TYPE_SIGNED_LONG_LONG)temp=int(value.value.sllVal);
                if(value.valueType==NVML_VALUE_TYPE_UNSIGNED_LONG_LONG)temp=int(value.value.ullVal);
                if(value.valueType==NVML_VALUE_TYPE_DOUBLE)temp=int(value.value.dVal);
                if(temp && *temp>0 && *temp<150)m.vram=temp;
            }
            int current=0,low=0,high=0;
            if(offsetInfo(uuid,CoreOffset,current,low,high).ok)m.coreOffset=current;
            if(offsetInfo(uuid,MemoryOffset,current,low,high).ok)m.memoryOffset=current;
        } else {
            auto r=command(uuid,{L"--query-gpu=clocks.gr,clocks.mem,temperature.gpu,fan.speed,power.draw,power.limit",L"--format=csv,noheader,nounits"});
            auto row=csv(r.output);
            if(r.ok && row.size()==6) {
                std::optional<int>* dest[]={&m.core,&m.memory,&m.temperature,&m.fan};
                for(int i=0;i<4;++i)if(auto n=numeric(row[i]))*dest[i]=int(*n);
                m.power=numeric(row[4]);m.powerLimit=numeric(row[5]);
            }else m.error=r.output;
        }
        if(!m.temperature && m.error.empty())m.error="Temperatura da GPU indisponivel; dados sem suporte aparecem como N/D.";
        // NVML/nvidia-smi do not expose a documented hotspot sensor on common GeForce cards.
        // Never substitute core temperature, maximum temperature, or thermal thresholds.
        return m;
    }
    Result preflight(const Profile& p) override {
        if(!validUuid(p.uuid))return Result::fail("UUID invalido.");
        if((p.values[CoreLock] || p.values[MemoryLock] || p.values[Power]) && smi.empty())return Result::fail("nvidia-smi.exe nao encontrado. Reinstale o driver NVIDIA.");
        for(int field:{CoreOffset,MemoryOffset})if(p.values[field]) {
            int current=0,low=0,high=0;auto r=offsetInfo(p.uuid,field,current,low,high);
            if(!r.ok)return Result::fail(std::string(labels[field])+": "+r.message,r.unsupported);
            if(*p.values[field]<low || *p.values[field]>high)return Result::fail(std::string(labels[field])+": o driver permite "+std::to_string(low)+" - "+std::to_string(high)+" MHz.");
        }
        if(p.values[Power]) {
            auto lo=powerQuery(p.uuid,"power.min_limit"),hi=powerQuery(p.uuid,"power.max_limit"),def=powerQuery(p.uuid,"power.default_limit");
            if(!lo || !hi || !def)return Result::fail("Nao foi possivel consultar os limites e o padrao de potencia desta GPU.");
            if(*p.values[Power]<*lo || *p.values[Power]>*hi)return Result::fail("Power Limit fora da faixa permitida: "+std::to_string(*lo)+" - "+std::to_string(*hi)+" W.");
        }
        if(p.hasFan()) {
            auto d=device(p.uuid);if(!d)return Result::fail("NVML indisponivel para as ventoinhas.",true);
            unsigned int count=0,lo=0,hi=0;
            auto r=NV_CALL(nvmlDeviceGetNumFans,d,&count);if(r!=NVML_SUCCESS)return result(r);
            if(!count || !has("nvmlDeviceSetFanSpeed_v2") || !has("nvmlDeviceSetDefaultFanSpeed_v2"))return Result::fail("Controle manual/automatico de ventoinhas nao disponivel.",true);
            r=NV_CALL(nvmlDeviceGetMinMaxFanSpeed,d,&lo,&hi);if(r!=NVML_SUCCESS)return result(r);
            int requestedMin=p.fanMode==FanMode::Advanced?p.fanPoints.front().percent:*p.values[FanMin];
            int requestedMax=p.fanMode==FanMode::Advanced?p.fanPoints.back().percent:*p.values[FanMax];
            if(requestedMin<int(lo) || requestedMax>int(hi))return Result::fail("Fan: o driver permite "+std::to_string(lo)+" - "+std::to_string(hi)+"%.");
            if(!metrics(p.uuid).temperature)return Result::fail("Controle de fan requer leitura de temperatura funcionando.");
        }
        return {};
    }
    Result set(const std::string& uuid,int field,int value) override {
        if(field==CoreLock || field==MemoryLock)return smiChange(uuid,{field==CoreLock?L"-lgc":L"-lmc",std::to_wstring(value)+L","+std::to_wstring(value)});
        if(field==Power)return smiChange(uuid,{L"-pl",std::to_wstring(value)});
        if(field==FanInit)return fansSet(uuid,value);
        if(field==CoreOffset || field==MemoryOffset) {
            auto d=device(uuid);if(!d)return Result::fail("GPU inacessivel via NVML.");
            if(!modernOffsets.count({uuid,field})) {int c=0,l=0,h=0;auto r=offsetInfo(uuid,field,c,l,h);if(!r.ok)return r;}
            if(modernOffsets[{uuid,field}]) {
                nvmlClockOffset_t info{};info.version=nvmlClockOffset_v1;info.type=field==CoreOffset?NVML_CLOCK_GRAPHICS:NVML_CLOCK_MEM;info.pstate=NVML_PSTATE_0;info.clockOffsetMHz=value;
                return result(NV_CALL(nvmlDeviceSetClockOffsets,d,&info));
            }
            return result(field==CoreOffset ? NV_CALL(nvmlDeviceSetGpcClkVfOffset,d,value) : NV_CALL(nvmlDeviceSetMemClkVfOffset,d,value));
        }
        return Result::fail("Parametro desconhecido.");
    }
    Result reset(const std::string& uuid,int field) override {
        if(field==CoreLock || field==MemoryLock)return smiChange(uuid,{field==CoreLock?L"-rgc":L"-rmc"});
        if(field==Power) {
            auto def=powerQuery(uuid,"power.default_limit");
            if(!def)return Result::fail("Potencia padrao indisponivel.",true);
            auto d=device(uuid);
            unsigned int curMw=0;
            if(d && NV_CALL(nvmlDeviceGetPowerManagementLimit,d,&curMw)==NVML_SUCCESS && std::abs((curMw/1000.0)-*def)<0.5) {
                return {};
            }
            std::wostringstream s;s.imbue(std::locale::classic());s<<*def;return smiChange(uuid,{L"-pl",s.str()});
        }
        if(field==FanInit)return fansSet(uuid,{});
        if(field==CoreOffset || field==MemoryOffset) {
            int cur=0,lo=0,hi=0;
            if(offsetInfo(uuid,field,cur,lo,hi).ok && cur==0) return {};
        }
        return set(uuid,field,0);
    }
#undef NV_CALL
};

class DemoBackend:public Backend {
    std::map<std::string,Profile> profiles;
    int step=0;
public:
    std::vector<Device> discover() override{return {{"GPU-DEMO-0001","NVIDIA GeForce - Demo 1","0"},{"GPU-DEMO-0002","NVIDIA GeForce - Demo 2","1"}};}
    Metrics metrics(const std::string& uuid) override {
        auto& p=profiles[uuid];Metrics m;
        m.core=p.values[CoreLock].value_or(1800)+p.values[CoreOffset].value_or(0);
        m.memory=p.values[MemoryLock].value_or(7000)+p.values[MemoryOffset].value_or(0);
        m.temperature=52+(++step%7);m.vram=64;m.fan=p.values[FanInit].value_or(40);
        m.powerLimit=p.values[Power].value_or(220);m.power=std::min(115.0,*m.powerLimit);
        m.coreOffset=p.values[CoreOffset].value_or(0);m.memoryOffset=p.values[MemoryOffset].value_or(0);return m;
    }
    Result preflight(const Profile&) override{return {};}
    Result set(const std::string& uuid,int field,int value) override{profiles[uuid].values[field]=value;return {};}
    Result reset(const std::string& uuid,int field) override{profiles[uuid].values[field].reset();return {};}
};
}
