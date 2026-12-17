#pragma once
#include "model.hpp"
#include <map>
namespace oc {
// Raw text preserves blank, negative, zero and unfinished edits without applying them.
struct Draft {
    std::array<std::string,FieldCount> text{};
    FanMode fanMode=FanMode::Simple;
    FanCurve fanPoints=defaultCurve();
};
struct Settings {
    bool remember=false;
    std::string selected;
    std::map<std::string,Draft> drafts;
    std::string language="pt-BR";
    bool dark=false;
    bool startWithWindows=false;
};
inline Json settingsJson(const Settings& s) {
    Json j={{"dark_theme",s.dark},{"schema_version",2},{"language",s.language=="en"?"en":"pt-BR"},{"remember_values",s.remember},{"selected_gpu",s.remember?s.selected:""},{"start_with_windows",s.startWithWindows},{"drafts",Json::object()}};
    if(s.remember)for(const auto& entry:s.drafts) {
        auto& d=entry.second;
        j["drafts"][entry.first]={{"text",d.text},{"fan_mode",d.fanMode==FanMode::Advanced?"advanced":"simple"},{"fan_points",curveJson(d.fanPoints)}};
    }
    return j;
}
inline Settings parseSettings(const Json& j) {
    Settings s;
    if(j.contains("dark_theme") && j["dark_theme"].is_boolean())s.dark=j["dark_theme"].get<bool>();
    if(j.contains("language") && j["language"].is_string() && j["language"]=="en")s.language="en";
    if(j.contains("start_with_windows") && j["start_with_windows"].is_boolean())s.startWithWindows=j["start_with_windows"].get<bool>();
    if(j.value("schema_version",0)==1) {s.remember=j.value("keep_on_close",false);return s;}
    if(j.value("schema_version",0)!=2)throw std::runtime_error("Versao de configuracao invalida.");
    s.remember=j.at("remember_values").get<bool>();
    if(!s.remember)return s;
    s.selected=j.at("selected_gpu").get<std::string>();
    if(s.selected.size()>128)throw std::runtime_error("GPU salva invalida.");
    const auto& drafts=j.at("drafts");
    if(!drafts.is_object() || drafts.size()>128)throw std::runtime_error("Rascunhos invalidos.");
    for(auto it=drafts.begin();it!=drafts.end();++it) {
        if(it.key().size()>128)throw std::runtime_error("GPU salva invalida.");
        const auto& a=it.value().at("text");
        if(!a.is_array() || a.size()!=FieldCount)throw std::runtime_error("Campos salvos invalidos.");
        Draft d;
        for(int i=0;i<FieldCount;++i) {d.text[i]=a[i].get<std::string>();if(d.text[i].size()>32)throw std::runtime_error("Campo salvo muito longo.");}
        d.fanMode=parseFanMode(it.value().at("fan_mode").get<std::string>());
        d.fanPoints=parseCurve(it.value().at("fan_points"));
        s.drafts[it.key()]=d;
    }
    return s;
}
}
