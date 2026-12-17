#pragma once
#include "model.hpp"
#include <map>
#include <set>
#include <functional>

namespace oc {
// Only the worker thread accesses Engine and Backend.
class Engine {
    Backend& backend;
    std::function<void(const std::string&)> log;
    std::map<std::string,std::set<int>> touched;
    struct FanState { Profile profile; int last; bool forceFull=false; };
    std::map<std::string,FanState> fans;
    Result resetFields(const std::string& uuid, const std::set<int>& fields, bool skipUnsupported) {
        bool ok=true;
        // Release software fan control and offsets via NVML before nvidia-smi commands.
        for(int field:{FanInit,CoreOffset,MemoryOffset,CoreLock,MemoryLock,Power}) {
            if(!fields.count(field))continue;
            Result r;
            try {r=backend.reset(uuid,field);}catch(const std::exception& e){r=Result::fail(e.what());}
            bool required=touched.count(uuid) && touched.at(uuid).count(field);
            if(r.ok) {
                touched[uuid].erase(field);
                if(field==FanInit) fans.erase(uuid);
            } else {
                if(field==FanInit && fans.count(uuid))fans.at(uuid).forceFull=true;
                if(!r.unsupported || !skipUnsupported || required) ok=false;
            }
            log(uuid+" | Reset "+labels[field]+": "+(r.ok?"OK":r.message));
        }
        if(touched.count(uuid) && touched.at(uuid).empty()) touched.erase(uuid);
        return ok ? Result{} : Result::fail("Restauracao incompleta. Consulte o registro; os ajustes pendentes continuam rastreados.");
    }
public:
    Engine(Backend& b, std::function<void(const std::string&)> l):backend(b),log(std::move(l)){}
    bool modified() const { return !touched.empty(); }
    Result apply(const Profile& p) {
        try { validate(p); } catch(const std::exception& e) { return Result::fail(e.what()); }
        if(p.uuid.empty()) return Result::fail("Selecione uma GPU.");
        if(p.empty()) return Result::fail("Preencha pelo menos um parametro.");
        auto effective=driverProfile(p);
        auto pre=backend.preflight(effective);
        if(!pre.ok) return pre;
        if(p.fanMode==FanMode::Advanced) {
            auto m=backend.metrics(p.uuid);
            if(!m.temperature)return Result::fail("Nao foi possivel ler a temperatura para iniciar a curva avancada.");
            effective.values[FanInit]=fanTarget(p,*m.temperature);
        }
        // Power first; offsets before locks; fan control last.
        for(int field:{Power,CoreOffset,MemoryOffset,CoreLock,MemoryLock,FanInit}) if(effective.values[field]) {
            touched[p.uuid].insert(field); // A failed/timeout command may already have changed hardware.
            if(field==FanInit) fans[p.uuid]={p,*effective.values[FanInit],false};
            Result r;
            try {r=backend.set(p.uuid,field,*effective.values[field]);}catch(const std::exception& e){r=Result::fail(e.what());}
            auto conversion=field==MemoryOffset?" (digitado "+std::to_string(*p.values[field])+" / 2)":"";
            log(p.uuid+" | "+labels[field]+" = "+std::to_string(*effective.values[field])+conversion+": "+(r.ok?"OK":r.message));
            if(!r.ok) {
                if(field==FanInit)fans[p.uuid].forceFull=true;
                return Result::fail("Falha em "+std::string(labels[field])+": "+r.message+
                    "\nAplicacao interrompida. Os ajustes ja aceitos permanecem ativos. Use Reset GPU para restaurar o padrao.");
            }
        }
        return {};
    }
    Result resetGpu(const std::string& uuid) {
        return resetFields(uuid,{CoreOffset,CoreLock,MemoryOffset,MemoryLock,Power,FanInit},true);
    }
    Result shutdown() {
        // Ending this controller must never write to the GPU or issue resets.
        fans.clear();
        return {};
    }
    void tick() {
        for(auto& pair:fans) {
            auto& uuid=pair.first;auto& state=pair.second;
            Metrics m;
            try {m=backend.metrics(uuid);}catch(...){}
            if(!m.temperature && !state.forceFull) {
                log(uuid+" | Temperatura indisponivel: solicitando fan em 100%, sem reset de overclock.");
                state.forceFull=true;
            }
            int target=state.forceFull?100:fanTarget(state.profile,*m.temperature);
            if(!state.forceFull && std::abs(target-state.last)<2 && target!=100)continue;
            if(!state.forceFull && target==state.last)continue;
            Result r;
            try {r=backend.set(uuid,FanInit,target);}catch(const std::exception& e){r=Result::fail(e.what());}
            if(r.ok)state.last=target;
            else {state.forceFull=true;log(uuid+" | Falha na ventoinha: "+r.message+". Nova tentativa de 100% no proximo ciclo.");}
        }
    }

};
}
