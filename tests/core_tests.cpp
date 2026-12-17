#include "../src/engine.hpp"
#include "../src/settings.hpp"
#include "../src/i18n.hpp"
#include <iostream>
#include <tuple>
using namespace oc;
int checks=0;
void require(bool b,const char* what){++checks;if(!b)throw std::runtime_error(what);}
template<class F> void rejects(F f,const char* what){bool threw=false;try{f();}catch(const std::exception&){threw=true;}require(threw,what);}
struct Fake:Backend {
    std::vector<std::tuple<std::string,int,int>> writes;
    std::vector<std::pair<std::string,int>> resets;
    int failField=-1,resetFail=-1;bool unsupported=false,preflightFail=false,throwOnWrite=false;
    Metrics m;Profile checked;
    Fake(){m.temperature=55;}
    std::vector<Device> discover()override{return {};}
    Metrics metrics(const std::string&)override{return m;}
    Result preflight(const Profile& p)override{checked=p;return preflightFail?Result::fail("preflight"):Result{};}
    Result set(const std::string& u,int f,int v)override{writes.emplace_back(u,f,v);if(throwOnWrite)throw std::runtime_error("driver exception");return f==failField?Result::fail("injected failure"):Result{};}
    Result reset(const std::string& u,int f)override{resets.emplace_back(u,f);return f==resetFail?Result::fail("reset failure",unsupported):Result{};}
};
Engine engine(Fake& f){return Engine(f,[](auto&){});}
Profile fanProfile(std::string uuid="GPU-a") {Profile p;p.uuid=std::move(uuid);p.values[FanInit]=50;p.values[FanMin]=30;p.values[FanMax]=80;return p;}
int main(){try{
    Profile p;p.uuid="GPU-abc";p.values[CoreOffset]=-100;p.values[MemoryOffset]=0;p.values[Power]=125;p.rememberValues=true;
    auto j=toJson(p);auto round=fromJson(Json::parse(j.dump()));
    require(round.uuid==p.uuid && round.values==p.values && round.rememberValues,"JSON round trip preserves offsets, nulls, zero and setting");
    require(j["values"]["core_lock_mhz"].is_null(),"blank remains null");
    rejects([&]{auto x=j;x["values"]["power_limit_w"]="125";fromJson(x);},"reject numeric string");
    rejects([&]{auto x=j;x["values"]["power_limit_w"]=125.5;fromJson(x);},"reject fractional number");
    rejects([&]{auto x=j;x["values"]["power_limit_w"]=1e30;fromJson(x);},"reject overflow");
    rejects([&]{auto x=j;x["values"]["power_limit_w"]=true;fromJson(x);},"reject bool as numeric");
    rejects([&]{auto x=j;x["schema_version"]=3;fromJson(x);},"reject future schema");
    rejects([&]{auto x=j;x["values"]["execute"]="cmd.exe";fromJson(x);},"reject unknown parameter");
    rejects([&]{auto x=j;x["fan_curve"]["high_c"]=95;fromJson(x);},"reject silently ignored fan curve");
    rejects([&]{auto x=p;x.values[CoreLock]=0;validate(x);},"zero lock is invalid");
    rejects([&]{auto x=p;x.values[Power]=-50;validate(x);},"negative power is invalid");
    auto fp=fanProfile();validate(fp);
    rejects([&]{auto x=fp;x.values[FanMin].reset();validate(x);},"partial fan tuple is invalid");
    rejects([&]{auto x=fp;x.values[FanInit]=20;validate(x);},"init outside bounds is invalid");
    rejects([&]{auto x=fp;x.values[FanMax]=101;validate(x);},"percent above 100 is invalid");
    require(fanTarget(fp,20)==30 && fanTarget(fp,40)==30,"low temperature uses minimum");
    require(fanTarget(fp,60)==55,"fan interpolation midpoint");
    require(fanTarget(fp,80)==80 && fanTarget(fp,84)==80,"maximum normal fan");
    require(fanTarget(fp,85)==100,"thermal override exceeds requested maximum");
    {Fake f;auto e=engine(f);require(e.apply(p).ok,"valid apply");require(f.writes.size()==3,"blank controls are not written");require(std::get<1>(f.writes[0])==Power,"power applied before clocks");for(auto& op:f.writes)require(std::get<0>(op)==p.uuid,"selected UUID used on every write");require(e.modified(),"changes tracked");auto count=f.writes.size();require(e.shutdown().ok && f.resets.empty() && f.writes.size()==count,"shutdown performs no GPU writes or resets");}
    {Fake f;auto e=engine(f);Profile blank;blank.uuid="GPU-a";require(!e.apply(blank).ok && f.writes.empty(),"empty apply never writes");}
    {Fake f;f.preflightFail=true;auto e=engine(f);require(!e.apply(p).ok && f.writes.empty() && !e.modified(),"preflight blocks all writes");}
    {Fake f;f.failField=CoreOffset;auto e=engine(f);require(!e.apply(p).ok,"write failure reported");require(f.writes.size()==2,"stop at first failure");require(f.resets.empty(),"apply failure does not reset accepted settings");require(e.modified(),"partial changes remain tracked for explicit reset");}
    {Fake f;f.throwOnWrite=true;auto e=engine(f);require(!e.apply(p).ok && f.resets.empty(),"exception does not trigger automatic reset");}
    {Fake f;auto e=engine(f);auto a=p;a.uuid="GPU-a";auto b=p;b.uuid="GPU-b";e.apply(a);e.apply(b);require(e.shutdown().ok,"close with multiple GPUs");require(f.resets.empty(),"closing preserves every GPU");}
    {Fake f;auto e=engine(f);e.apply(p);f.resetFail=Power;require(!e.resetGpu(p.uuid).ok && e.modified(),"failed explicit reset remains tracked");f.resetFail=-1;require(e.resetGpu(p.uuid).ok && !e.modified(),"explicit retry clears outstanding change");}
    {Fake f;f.resetFail=MemoryLock;f.unsupported=true;auto e=engine(f);require(e.resetGpu("GPU-a").ok,"unsupported untouched reset skipped");}
    {Fake f;auto e=engine(f);auto a=p;a.values[MemoryLock]=7000;e.apply(a);f.resetFail=MemoryLock;f.unsupported=true;require(!e.resetGpu(p.uuid).ok && e.modified(),"unsupported changed reset is failure");}
    {Fake f;auto e=engine(f);e.apply(fp);require(std::get<2>(f.writes.back())==50,"initial fan applied immediately");f.m.temperature=85;e.tick();require(std::get<2>(f.writes.back())==100,"emergency sets 100");f.m.temperature.reset();e.tick();require(f.resets.empty(),"sensor loss does not reset fan");require(std::get<2>(f.writes.back())==100,"sensor loss requests full fan speed");}
    {Fake f;auto e=engine(f);e.apply(fp);f.failField=FanInit;f.resetFail=FanInit;f.m.temperature=85;e.tick();require(e.modified(),"failed fan command stays tracked");auto before=f.writes.size();f.m.temperature=50;e.tick();require(f.writes.size()>before && f.resets.empty(),"retry full cooling without resets");f.failField=-1;e.tick();require(std::get<2>(f.writes.back())==100 && f.resets.empty(),"full cooling succeeds without resetting");}
    {Fake f;auto e=engine(f);auto a=fp;auto b=fanProfile("GPU-b");e.apply(a);e.apply(b);f.writes.clear();f.m.temperature=85;e.tick();require(f.writes.size()==2,"fans controlled on every GPU, independent of selection");}
    // Persistence is independent of hardware state and keeps raw fields per GPU.
    {Settings s;s.remember=true;s.selected="GPU-b";s.drafts["GPU-a"].text[MemoryOffset]="2000";s.drafts["GPU-a"].text[CoreOffset]="-";s.drafts["GPU-b"].text[Power]="0";s.drafts["GPU-b"].fanMode=FanMode::Advanced;s.drafts["GPU-b"].fanPoints[1].temperature=46;
     auto restored=parseSettings(Json::parse(settingsJson(s).dump()));
     require(restored.remember && restored.selected=="GPU-b","remember preference and selected GPU survive restart");
     require(restored.drafts["GPU-a"].text[MemoryOffset]=="2000" && restored.drafts["GPU-a"].text[CoreOffset]=="-","preserve raw entered values including unfinished edits");
     require(restored.drafts["GPU-b"].text[Power]=="0" && restored.drafts["GPU-b"].text[CoreLock].empty(),"preserve zero and blank distinctly on another GPU");
     require(restored.drafts["GPU-b"].fanMode==FanMode::Advanced && restored.drafts["GPU-b"].fanPoints[1].temperature==46,"persist fan mode and custom curve per GPU");
     s.remember=false;auto cleared=settingsJson(s);require(cleared["drafts"].empty() && cleared["selected_gpu"]=="","unchecked removes saved values");
     require(parseSettings(cleared).drafts.empty(),"unchecked opens empty next time");
     require(parseSettings(Json{{"schema_version",1},{"keep_on_close",true}}).remember,"old checkbox migrates to remember values only");}
    // Start with Windows is independent of remembering field values.
    {Settings s;s.startWithWindows=true;s.remember=false;
     auto restored=parseSettings(Json::parse(settingsJson(s).dump()));
     require(restored.startWithWindows && restored.drafts.empty(),"start with Windows persists with remember values disabled");
     require(settingsJson(s)["start_with_windows"]==true,"start with Windows is written to settings");
     Settings off;auto cleared=parseSettings(Json::parse(settingsJson(off).dump()));
     require(!cleared.startWithWindows,"start with Windows defaults to off");
     auto legacy=settingsJson(off);legacy.erase("start_with_windows");
     require(!parseSettings(legacy).startWithWindows,"settings without the key default to off");
     require(i18n::translate("Iniciar com o Windows",i18n::Language::English)=="Start with Windows","startup checkbox translates to English");}
    {Fake f;auto e=engine(f);Profile q;q.uuid="GPU-a";q.values[MemoryOffset]=2000;q.rememberValues=true;
     require(e.apply(q).ok && *f.checked.values[MemoryOffset]==1000,"memory value divided before driver limit validation");
     require(std::get<2>(f.writes.back())==1000 && *q.values[MemoryOffset]==2000,"2000 displayed/profile, 1000 sent");
     require(*fromJson(toJson(q)).values[MemoryOffset]==2000,"JSON does not halve entered memory offset");
     require(e.shutdown().ok && f.resets.empty(),"remember values is independent of hardware persistence");
     q.values[MemoryOffset]=-2000;e.apply(q);require(std::get<2>(f.writes.back())==-1000,"negative offset is halved once");
     require(memoryOffsetForDriver(2001)==1000 && memoryOffsetForDriver(-2001)==-1000,"odd offset truncates half MHz towards zero");}
    {auto old=toJson(p);old["schema_version"]=1;old["keep_on_close"]=true;old["values"]["memory_offset_mhz"]=2000;old.erase("remember_values");old.erase("fan_mode");old.erase("fan_points");auto q=fromJson(old);
     require(q.rememberValues && q.fanMode==FanMode::Simple && *q.values[MemoryOffset]==2000,"legacy profile preserves entered fields");}
    {Profile q;q.uuid="GPU-advanced";q.fanMode=FanMode::Advanced;validate(q);
     require(q.hasFan() && !q.empty(),"advanced curve can apply with empty simple fan fields");
     require(fanTarget(q,20)==30 && fanTarget(q,30)==30,"advanced below/at first target");
     require(fanTarget(q,45)==40 && fanTarget(q,60)==55 && fanTarget(q,70)==75 && fanTarget(q,80)==100,"exact advanced point temperatures");
     require(fanTarget(q,65)==65,"advanced interpolates between adjacent points");
     require(fanTarget(q,85)==100,"advanced emergency override");
     auto saved=fromJson(toJson(q));require(saved.fanMode==FanMode::Advanced && curveJson(saved.fanPoints)==curveJson(q.fanPoints),"advanced profile round trip");
     Fake f;f.m.temperature=65;auto e=engine(f);require(e.apply(q).ok && std::get<2>(f.writes.back())==65,"advanced initial fan uses actual temperature");
     f.m.temperature=75;e.tick();require(std::get<2>(f.writes.back())==88,"advanced controller follows interpolated target");
     f.m.temperature.reset();e.tick();require(f.resets.empty() && std::get<2>(f.writes.back())==100,"advanced requests full fan on sensor loss without reset");
     Fake missing;missing.m.temperature.reset();auto e2=engine(missing);require(!e2.apply(q).ok && missing.writes.empty(),"advanced initial missing sensor never writes");
     rejects([&]{auto points=q.fanPoints;points[2].temperature=points[1].temperature;validateCurve(points);},"reject duplicate temperatures");
     rejects([&]{auto points=q.fanPoints;points[3].percent=10;validateCurve(points);},"reject descending fan curve");
     rejects([&]{auto x=toJson(q);x["fan_points"].erase(0);fromJson(x);},"reject curve with four points");
     rejects([&]{auto x=toJson(q);x["fan_points"][0]["fan_pct"]=20.5;fromJson(x);},"reject fractional point");
     rejects([&]{auto x=toJson(q);x["fan_mode"]="unknown";fromJson(x);},"reject unknown fan mode");
     q.fanMode=FanMode::Simple;q.values[FanInit]=50;q.values[FanMin]=30;q.values[FanMax]=80;require(fanTarget(q,60)==55,"simple mode still uses original min-max curve");}
    for(bool remember:{false,true}) {
        Fake f;auto e=engine(f);auto q=fanProfile();q.rememberValues=remember;q.values[CoreOffset]=100;q.values[CoreLock]=1500;q.values[MemoryOffset]=2000;q.values[MemoryLock]=6000;q.values[Power]=125;
        require(e.apply(q).ok,"apply all settings before close");auto writes=f.writes.size();
        require(e.shutdown().ok,"close independent of remember checkbox");e.tick();
        require(f.writes.size()==writes && f.resets.empty(),"close and later tick preserve fan, power, offsets and locks");
        {auto reopened=engine(f);require(reopened.resetGpu(q.uuid).ok,"Reset GPU works after reopening without session history");}
        require(f.resets.size()==6,"explicit button resets all six control groups");
    }
    {Fake f;{auto e=engine(f);e.apply(p);}require(f.resets.empty(),"engine destruction never resets hardware");}
    // Locale persistence is independent of drafts and hardware operations.
    {
        Settings settings;settings.language="en";settings.remember=false;
        settings.selected="GPU-a";settings.drafts["GPU-a"].text[MemoryOffset]="2000";
        auto saved=settingsJson(settings);auto restored=parseSettings(saved);
        require(restored.language=="en" && restored.drafts.empty(),"English persists with remember values disabled");
        saved.erase("language");require(parseSettings(saved).language=="pt-BR","old settings default to Portuguese");
        saved["language"]="de";require(parseSettings(saved).language=="pt-BR","unknown locale falls back to Portuguese");
        saved["language"]=123;require(parseSettings(saved).language=="pt-BR","malformed locale does not discard settings");
        settings.remember=true;settings.drafts["GPU-a"].fanMode=FanMode::Advanced;
        settings.drafts["GPU-a"].fanPoints[2]={62,58};
        auto original=settingsJson(settings);settings.language="pt-BR";
        auto switched=settingsJson(settings);original.erase("language");switched.erase("language");
        require(original==switched,"changing language leaves all draft values and curves unchanged");
        auto profileJson=toJson(p);i18n::current=i18n::Language::English;
        require(toJson(p)==profileJson,"language does not change profile format or units");
        require(i18n::translate("Perfil carregado. Revise os valores e clique em Apply.")=="Profile loaded. Review the values and click Apply.","longest phrase wins over nested button label");
        require(i18n::translate("GPU-abc | Memory Clock Offset = 1000 (digitado 2000 / 2): OK")=="GPU-abc | Memory Clock Offset = 1000 (entered 2000 / 2): OK","composite logs preserve UUID and converted values");
        require(i18n::translate("123 / N/D W")=="123 / N/A W","unavailable metrics switch immediately");
        require(i18n::translate("NVIDIA GeForce RTX 3070 / NVML_ERROR_NOT_SUPPORTED")=="NVIDIA GeForce RTX 3070 / NVML_ERROR_NOT_SUPPORTED","unrecognized driver details preserved");
        require(i18n::translate("Perfil salvo: "+i18n::literal("Salvar-Apply.json"))=="Profile saved: Salvar-Apply.json","user filenames remain literal in translated logs");
        require(i18n::plain("Perfil salvo: "+i18n::literal("Salvar-Apply.json"))=="Perfil salvo: Salvar-Apply.json","disk log strips literal markers");
        require(i18n::translate("Apply",i18n::Language::Portuguese)=="Aplicar","main button uses Portuguese caption");
        require(i18n::translate("Configuração avançada de fan",i18n::Language::English)=="Advanced fan settings","advanced dialog uses selected language");
        i18n::current=i18n::Language::Portuguese;
    }
    std::cout<<"PASS: "<<checks<<" checks\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<"\n";return 1;}}
