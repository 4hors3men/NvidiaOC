#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <dwmapi.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <fstream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <deque>
#include <memory>
#include <iomanip>
#include "resource.h"
#include "engine.hpp"
#include "windows_backend.hpp"
#include "settings.hpp"
#include "language_ui.hpp"
#include "theme.hpp"
#include "fan_dialog.hpp"
#include "vf_addon.hpp"
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")


using namespace oc;
constexpr UINT WM_UPDATE=WM_APP+1;
constexpr UINT WM_TRAY=WM_APP+2;
enum class TaskKind { Discover, Select, Apply, Reset, Shutdown };
struct Task {TaskKind kind;std::string uuid;Profile profile;};
enum class EventKind { Devices, Metrics, Complete, Log };
struct Event {
    EventKind kind;TaskKind task=TaskKind::Select;std::string uuid,message;
    std::vector<Device> devices;Metrics metrics;Result result;bool modified=false;
    explicit Event(EventKind k):kind(k){}
};
class Worker {
    HWND window;bool demo;VfAddon* vfAddon;std::thread thread;std::mutex mutex;std::condition_variable cv;
    std::deque<Task> tasks;bool stopping=false;
    void send(Event e) {auto p=new Event(std::move(e));if(!PostMessageW(window,WM_UPDATE,0,reinterpret_cast<LPARAM>(p)))delete p;}
    void run() {
        try {
            std::unique_ptr<Backend> b=demo?std::unique_ptr<Backend>(new DemoBackend):std::unique_ptr<Backend>(new NvidiaBackend);
            Engine engine(*b,[&](auto& s){Event e{EventKind::Log};e.message=s;send(std::move(e));});
            std::string selected;auto next=std::chrono::steady_clock::now();
            for(;;) {
                std::optional<Task> task;
                {
                    std::unique_lock<std::mutex> lock(mutex);
                    cv.wait_until(lock,next,[&]{return stopping || !tasks.empty();});
                    if(stopping)break;
                    if(!tasks.empty()){task=std::move(tasks.front());tasks.pop_front();}
                }
                if(task) {
                    Event e{EventKind::Complete};e.task=task->kind;e.uuid=task->uuid;
                    try {
                        switch(task->kind) {
                            case TaskKind::Discover: e.devices=b->discover();e.kind=EventKind::Devices;break;
                            case TaskKind::Select:selected=task->uuid;break;
                            case TaskKind::Apply:e.result=engine.apply(task->profile);break;
                            case TaskKind::Reset: {
                                if(vfAddon && vfAddon->module && !task->uuid.empty()) {
                                    char err[256]{};
                                    if(!vfAddon->resetCurve(task->uuid.c_str(),demo?TRUE:FALSE,err,sizeof(err)) && err[0]!='\0') {
                                        Event le{EventKind::Log};le.message=task->uuid+" | Reset Curva V/F: "+std::string(err);send(std::move(le));
                                    }
                                }
                                e.result=engine.resetGpu(task->uuid);
                                break;
                            }
                            case TaskKind::Shutdown:e.result=engine.shutdown();break;
                        }
                    }catch(const std::exception& ex){e.result=Result::fail(ex.what());}
                    e.modified=engine.modified();send(std::move(e));
                    if(task->kind==TaskKind::Shutdown)return;
                }
                if(std::chrono::steady_clock::now()>=next) {
                    try {
                        engine.tick();
                        if(!selected.empty()){Event e{EventKind::Metrics};e.uuid=selected;e.metrics=b->metrics(selected);e.modified=engine.modified();send(std::move(e));}
                    }catch(const std::exception& ex){Event e{EventKind::Log};e.message=std::string("Falha de monitoramento: ")+ex.what();send(std::move(e));}
                    next=std::chrono::steady_clock::now()+std::chrono::seconds(1);
                }
            }
        } catch(const std::exception& ex) {Event e{EventKind::Complete};e.task=TaskKind::Discover;e.result=Result::fail(ex.what());send(std::move(e));}
    }
public:
    Worker(HWND h,bool d,VfAddon* vf):window(h),demo(d),vfAddon(vf){thread=std::thread([this]{run();});}
    ~Worker(){stop();}
    void enqueue(Task t){{std::lock_guard<std::mutex> lock(mutex);tasks.push_back(std::move(t));}cv.notify_one();}
    void stop(){ {std::lock_guard<std::mutex> lock(mutex);stopping=true;}cv.notify_one();if(thread.joinable())thread.join();}
};
inline std::wstring controlText(HWND w,int id) {
    HWND c=GetDlgItem(w,id);int n=GetWindowTextLengthW(c);std::wstring s(n+1,L'\0');GetWindowTextW(c,s.data(),n+1);s.resize(n);return s;
}
inline void text(HWND h,int id,const std::string& value){
    const bool raw=id==ID_UUID || (id>=ID_FIELD_BASE && id<ID_FIELD_BASE+FieldCount);
    SetDlgItemTextW(h,id,(raw?wide(value):localized(value)).c_str());
}
inline std::filesystem::path settingsDir() {
    PWSTR path=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&path)))throw std::runtime_error("Nao foi possivel localizar AppData.");
    std::filesystem::path p=std::filesystem::path(path)/L"CaioFonseca"/L"NvidiaOC";CoTaskMemFree(path);std::filesystem::create_directories(p);return p;
}
inline void writeJson(const std::filesystem::path& path,const Json& j) {
    auto temp=path;temp+=L".tmp";
    {std::ofstream out(temp,std::ios::binary|std::ios::trunc);if(!out)throw std::runtime_error("Nao foi possivel criar o arquivo.");out<<j.dump(2)<<"\n";out.close();if(!out)throw std::runtime_error("Falha ao gravar arquivo.");}
    if(!MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {std::filesystem::remove(temp);throw std::runtime_error("Nao foi possivel concluir a gravacao do arquivo.");}
}
inline Json readJson(const std::filesystem::path& path) {
    if(std::filesystem::file_size(path)>65536)throw std::runtime_error("O JSON excede o limite de 64 KB.");
    std::ifstream in(path,std::ios::binary);if(!in)throw std::runtime_error("Nao foi possivel abrir o arquivo.");return Json::parse(in);
}
// Startup with Windows uses the per-user Run key:
//   HKCU\Software\Microsoft\Windows\CurrentVersion\Run, value "NvidiaOC"
// The registry is the source of truth: on load the checkbox follows it, so a
// change made outside the app (Task Manager, Autoruns) is respected, and the
// demo and real settings files cannot disagree about it. Disabling in Task
// Manager writes StartupApproved\Run instead of deleting the Run value, so
// that entry is checked too; re-enabling here clears it.
inline std::wstring startupCommand() {
    wchar_t path[MAX_PATH]{};
    DWORD n=GetModuleFileNameW(nullptr,path,MAX_PATH);
    if(n==0 || n>=MAX_PATH)throw std::runtime_error("Nao foi possivel localizar o executavel.");
    return std::wstring(L"\"")+path+L"\"";
}
inline std::optional<std::wstring> startupRunValue() {
    HKEY key=nullptr;
    if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",0,KEY_QUERY_VALUE,&key)!=ERROR_SUCCESS)return {};
    wchar_t value[32768]{};DWORD size=sizeof(value),type=0;
    LONG r=RegQueryValueExW(key,L"NvidiaOC",nullptr,&type,reinterpret_cast<LPBYTE>(value),&size);
    RegCloseKey(key);
    if(r!=ERROR_SUCCESS || type!=REG_SZ)return {};
    return std::wstring(value);
}
inline bool startupApprovedDisabled() {
    HKEY key=nullptr;
    if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run",0,KEY_QUERY_VALUE,&key)!=ERROR_SUCCESS)return false;
    BYTE data[16]{};DWORD size=sizeof(data),type=0;
    LONG r=RegQueryValueExW(key,L"NvidiaOC",nullptr,&type,data,&size);
    RegCloseKey(key);
    return r==ERROR_SUCCESS && size>=1 && data[0]==0x02;
}
inline bool startupEnabled() {auto v=startupRunValue();return v.has_value() && !startupApprovedDisabled();}
inline void setStartupEnabled(bool enable) {
    HKEY key=nullptr;
    LONG r=RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",0,KEY_SET_VALUE,&key);
    if(r!=ERROR_SUCCESS)throw std::runtime_error("Nao foi possivel abrir a chave de inicializacao do Windows.");
    if(enable) {
        auto cmd=startupCommand();
        r=RegSetValueExW(key,L"NvidiaOC",0,REG_SZ,reinterpret_cast<const BYTE*>(cmd.c_str()),DWORD((cmd.size()+1)*sizeof(wchar_t)));
    } else {
        r=RegDeleteValueW(key,L"NvidiaOC");
        if(r==ERROR_FILE_NOT_FOUND)r=ERROR_SUCCESS;
    }
    RegCloseKey(key);
    if(r!=ERROR_SUCCESS)throw std::runtime_error("Nao foi possivel alterar a inicializacao com o Windows.");
    if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run",0,KEY_SET_VALUE,&key)==ERROR_SUCCESS) {
        RegDeleteValueW(key,L"NvidiaOC");
        RegCloseKey(key);
    }
}

class App {
    HWND window=nullptr;bool demo=false,busy=true,modified=false;std::unique_ptr<Worker> worker;
    VfAddon vfAddon;
    std::vector<Device> devices;std::string selected,startupSelected;
    std::map<std::string,Draft> drafts;
    FanMode currentFanMode=FanMode::Simple;FanCurve currentFanPoints=defaultCurve();
    std::filesystem::path directory;HFONT titleFont=nullptr;HICON icon=nullptr;
    std::map<int,std::string> captions;
    std::deque<std::string> logLines;
    size_t logBytes=0;
    std::string statusSource="Inicializando...";
    std::array<std::string,9> metricSources{{"N/D","N/D","N/D","N/D","N/D","N/D","N/D","N/D","N/D"}};
    HWND languageTip=nullptr;
    std::wstring languageHint;
    bool inTray=false;
    void setStatus(const std::string& s){statusSource=s;text(window,ID_STATUS,s);}
    void renderLog() {
        std::string all;for(const auto& line:logLines)all+=i18n::translate(line)+"\r\n";
        SetDlgItemTextW(window,ID_LOG,wide(all).c_str());
        SendDlgItemMessageW(window,ID_LOG,EM_SETSEL,WPARAM(-1),LPARAM(-1));
        SendDlgItemMessageW(window,ID_LOG,EM_SCROLLCARET,0,0);
    }
    void setMetric(int index,const std::string& s){metricSources[index]=s;text(window,ID_METRIC_BASE+index,s);}
    void applyLanguage() {
        SetWindowTextW(window,localized(demo?"NVIDIA OC 1.3.13 - DEMONSTRACAO":"NVIDIA OC 1.3.13").c_str());
        for(const auto& caption:captions)text(window,caption.first,caption.second);
        SetDlgItemTextW(window,ID_VF_CURVE,i18n::current==i18n::Language::English?L"V/F Curve...":L"Curva V/F...");
        SendDlgItemMessageW(window,ID_FAN_MODE,CB_RESETCONTENT,0,0);
        for(const char* label:{"Simples","Avançado"}) {
            auto value=localized(label);SendDlgItemMessageW(window,ID_FAN_MODE,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(value.c_str()));
        }
        SendDlgItemMessageW(window,ID_FAN_MODE,CB_SETCURSEL,currentFanMode==FanMode::Advanced?1:0,0);
        updateFanMode();setStatus(statusSource);
        if(selected.empty() && devices.empty())SetDlgItemTextW(window,ID_UUID,localized("Procurando dispositivos...").c_str());
        for(int i=0;i<9;++i)text(window,ID_METRIC_BASE+i,metricSources[i]);
        renderLog();
        RECT gpuBox{},refreshBtn{};GetWindowRect(GetDlgItem(window,ID_GPU),&gpuBox);GetWindowRect(GetDlgItem(window,ID_REFRESH),&refreshBtn);
        MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&gpuBox),2);MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&refreshBtn),2);
        SetWindowPos(GetDlgItem(window,ID_REFRESH),nullptr,refreshBtn.left,gpuBox.top,refreshBtn.right-refreshBtn.left,gpuBox.bottom-gpuBox.top,SWP_NOZORDER|SWP_NOACTIVATE);
        RECT modeBox{},advBtn{},saveBtn{};GetWindowRect(GetDlgItem(window,ID_FAN_MODE),&modeBox);GetWindowRect(GetDlgItem(window,ID_FAN_ADVANCED),&advBtn);GetWindowRect(GetDlgItem(window,ID_SAVE),&saveBtn);
        MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&modeBox),2);MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&advBtn),2);MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&saveBtn),2);
        SetWindowPos(GetDlgItem(window,ID_FAN_ADVANCED),nullptr,advBtn.left,modeBox.top,advBtn.right-advBtn.left,modeBox.bottom-modeBox.top,SWP_NOZORDER|SWP_NOACTIVATE);
        SetWindowPos(GetDlgItem(window,ID_VF_CURVE),nullptr,saveBtn.left,modeBox.top,saveBtn.right-saveBtn.left,modeBox.bottom-modeBox.top,SWP_NOZORDER|SWP_NOACTIVATE);
        {
            HWND darkCtrl=GetDlgItem(window,ID_DARK);
            RECT refRight{},darkRc{};GetWindowRect(GetDlgItem(window,ID_REFRESH),&refRight);GetWindowRect(darkCtrl,&darkRc);
            MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&refRight),2);MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&darkRc),2);
            HDC hdc=GetDC(darkCtrl);HFONT f=reinterpret_cast<HFONT>(SendMessageW(darkCtrl,WM_GETFONT,0,0));
            HGDIOBJ oldF=f?SelectObject(hdc,f):nullptr;
            wchar_t txt[128]{};int len=GetWindowTextW(darkCtrl,txt,128);
            SIZE sz{};if(len>0)GetTextExtentPoint32W(hdc,txt,len,&sz);
            if(oldF)SelectObject(hdc,oldF);ReleaseDC(darkCtrl,hdc);
            int checkBoxW=GetSystemMetrics(SM_CXMENUCHECK)+6;
            int newW=checkBoxW+sz.cx+4;
            int newX=refRight.right-newW;
            int newH=darkRc.bottom-darkRc.top;
            int newY=modeBox.top+((modeBox.bottom-modeBox.top)-newH)/2;
            SetWindowPos(darkCtrl,nullptr,newX,newY,newW,newH,SWP_NOZORDER|SWP_NOACTIVATE);
        }
        languageHint=i18n::current==i18n::Language::Portuguese?L"Switch to English (Alt+I)":L"Mudar para Português-BR (Alt+I)";
        SetDlgItemTextW(window,ID_LANGUAGE,languageHint.c_str());
        TOOLINFOW ti{};ti.cbSize=sizeof(ti);ti.hwnd=window;ti.uId=reinterpret_cast<UINT_PTR>(GetDlgItem(window,ID_LANGUAGE));ti.lpszText=languageHint.data();
        SendMessageW(languageTip,TTM_UPDATETIPTEXTW,0,reinterpret_cast<LPARAM>(&ti));
        InvalidateRect(GetDlgItem(window,ID_LANGUAGE),nullptr,TRUE);
        RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_UPDATENOW);
    }
    void initializeLanguageUI() {
        for(int id=600;id<=623;++id)if(GetDlgItem(window,id))captions[id]=utf8(controlText(window,id));
        for(int id:{ID_ABOUT,ID_REFRESH,ID_APPLY,ID_RESET,ID_CLEAR,ID_SAVE,ID_LOAD,ID_KEEP,ID_STARTUP,ID_FAN_ADVANCED,ID_DARK})captions[id]=utf8(controlText(window,id));
        /* Preserve original dialog control dimensions */
        languageTip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,window,nullptr,GetModuleHandleW(nullptr),nullptr);
        TOOLINFOW ti{};ti.cbSize=sizeof(ti);ti.uFlags=TTF_IDISHWND|TTF_SUBCLASS;ti.hwnd=window;ti.uId=reinterpret_cast<UINT_PTR>(GetDlgItem(window,ID_LANGUAGE));ti.lpszText=const_cast<wchar_t*>(L"");
        SendMessageW(languageTip,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&ti));
        applyLanguage();
    }
    NOTIFYICONDATAW tray{};
    void minimizeTray(){
        if(!IsWindowVisible(window))return;
        tray.cbSize=sizeof(tray);tray.hWnd=window;tray.uID=1;tray.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;tray.uCallbackMessage=WM_TRAY;tray.hIcon=icon;lstrcpyW(tray.szTip,L"NVIDIA OC");
        if(Shell_NotifyIconW(inTray?NIM_MODIFY:NIM_ADD,&tray)){inTray=true;ShowWindow(window,SW_HIDE);}
        else ShowWindow(window,SW_MINIMIZE);
    }
    void restoreTray(){
        if(inTray){Shell_NotifyIconW(NIM_DELETE,&tray);inTray=false;}
        ShowWindow(window,SW_RESTORE);SetForegroundWindow(window);
    }
    void initializeHints(){
        auto tips=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,window,nullptr,GetModuleHandleW(nullptr),nullptr);
        struct Hint{int id;const wchar_t* key;};
        for(const auto& hint: {Hint{ID_ABOUT,L"F1"},Hint{ID_REFRESH,L"Alt+U"},Hint{ID_APPLY,L"Alt+A"},Hint{ID_RESET,L"Alt+R"},Hint{ID_CLEAR,L"Alt+L"},Hint{ID_SAVE,L"Alt+S"},Hint{ID_LOAD,L"Alt+O"},Hint{ID_FAN_ADVANCED,L"Alt+F"},Hint{ID_VF_CURVE,L"Alt+V (Add-on vf_curve.dll)"},Hint{ID_DARK,L"Ctrl+T"}}){TOOLINFOW ti{};ti.cbSize=sizeof(ti);ti.uFlags=TTF_IDISHWND|TTF_SUBCLASS;ti.hwnd=window;ti.uId=reinterpret_cast<UINT_PTR>(GetDlgItem(window,hint.id));ti.lpszText=const_cast<wchar_t*>(hint.key);SendMessageW(tips,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&ti));}
    }
    bool keep()const{return IsDlgButtonChecked(window,ID_KEEP)==BST_CHECKED;}
    bool startWithWindows()const{return IsDlgButtonChecked(window,ID_STARTUP)==BST_CHECKED;}
    void log(const std::string& s) {
        SYSTEMTIME now;GetLocalTime(&now);char timestamp[20];snprintf(timestamp,sizeof(timestamp),"%02d:%02d:%02d",now.wHour,now.wMinute,now.wSecond);
        std::string line=std::string(timestamp)+" | "+s;
        logLines.push_back(line);logBytes+=line.size();
        while(logBytes>60000 && logLines.size()>1){logBytes-=logLines.front().size();logLines.pop_front();}
        renderLog();
        if(!directory.empty()){std::ofstream out(directory/(demo?L"demo.log":L"application.log"),std::ios::app|std::ios::binary);out<<i18n::plain(line)<<"\n";}
    }
    void message(const std::string& s, bool error=false) {MessageBoxW(window,localized(s).c_str(),localized(error?"NVIDIA OC - Erro":"NVIDIA OC").c_str(),MB_OK|(error?MB_ICONWARNING:MB_ICONINFORMATION));}
    void setBusy(bool value,const std::string& status="") {
        busy=value;
        for(int id:{ID_GPU,ID_REFRESH,ID_APPLY,ID_RESET,ID_CLEAR,ID_SAVE,ID_LOAD,ID_KEEP,ID_STARTUP,ID_FAN_MODE,ID_FAN_ADVANCED})EnableWindow(GetDlgItem(window,id),!value);
        EnableWindow(GetDlgItem(window,ID_VF_CURVE),!value && vfAddon.module!=nullptr && !selected.empty());
        for(int i=0;i<FanInit;++i)EnableWindow(GetDlgItem(window,ID_FIELD_BASE+i),!value);
        if(!value && selected.empty())for(int id:{ID_APPLY,ID_RESET,ID_SAVE})EnableWindow(GetDlgItem(window,id),FALSE);
        updateFanMode();
        if(!status.empty())setStatus(status);
        if(theme::dark)RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
    }
    void updateFanMode() {
        const bool enableFanFields = !busy && currentFanMode==FanMode::Simple;
        for(int i=FanInit;i<FieldCount;++i)EnableWindow(GetDlgItem(window,ID_FIELD_BASE+i),enableFanFields);
        text(window,ID_FAN_NOTE,currentFanMode==FanMode::Simple?
            "Fan simples: Init ao aplicar; Min (40 °C) até Max (80 °C). Proteção: 100% a 85 °C.":
            "Fan avançado: curva de cinco pontos. Use Configuração avançada para editar.");
    }
    void storeDraft() {
        if(selected.empty())return;
        auto& d=drafts[selected];
        for(int i=0;i<FieldCount;++i)d.text[i]=utf8(controlText(window,ID_FIELD_BASE+i));
        d.fanMode=currentFanMode;d.fanPoints=currentFanPoints;
    }
    void savePreferences() {
        if(directory.empty())return;
        storeDraft();
        try{writeJson(directory/(demo?L"demo-settings.json":L"settings.json"),settingsJson(Settings{keep(),selected.empty()?startupSelected:selected,drafts,i18n::code(),theme::dark,startWithWindows()}));}
        catch(const std::exception& e){log(std::string("Valores dos campos nao salvos: ")+e.what());}
    }
    void selectGpu() {
        storeDraft();int i=int(SendDlgItemMessageW(window,ID_GPU,CB_GETCURSEL,0,0));
        selected=i>=0 && i<int(devices.size())?devices[i].uuid:"";
        text(window,ID_UUID,selected);
        auto d=selected.empty()?Draft{}:drafts[selected];
        for(int f=0;f<FieldCount;++f)text(window,ID_FIELD_BASE+f,d.text[f]);
        currentFanMode=d.fanMode;currentFanPoints=d.fanPoints;
        SendDlgItemMessageW(window,ID_FAN_MODE,CB_SETCURSEL,currentFanMode==FanMode::Advanced?1:0,0);updateFanMode();
        EnableWindow(GetDlgItem(window,ID_VF_CURVE),!busy && vfAddon.module!=nullptr && !selected.empty());
        for(int n=0;n<9;++n)setMetric(n,"N/D");
        worker->enqueue({TaskKind::Select,selected,{}});
    }
    Profile profile() {
        Profile p;p.uuid=selected;p.rememberValues=keep();p.fanMode=currentFanMode;p.fanPoints=currentFanPoints;
        for(int i=0;i<FieldCount;++i) {
            auto s=trim(utf8(controlText(window,ID_FIELD_BASE+i)));if(s.empty())continue;
            if(i>=FanInit && p.fanMode==FanMode::Advanced) {
                try {size_t n=0;int v=std::stoi(s,&n);if(n==s.size() && v>=0 && v<=100)p.values[i]=v;}catch(...){}
                continue;
            }
            size_t first=(s[0]=='-' || s[0]=='+')?1:0;
            if(first==s.size() || !std::all_of(s.begin()+first,s.end(),[](unsigned char c){return c>='0'&&c<='9';}))throw std::runtime_error(std::string(labels[i])+": use somente numeros inteiros.");
            try{size_t n=0;int v=std::stoi(s,&n);if(n!=s.size())throw std::invalid_argument("numero");p.values[i]=v;}catch(...){throw std::runtime_error(std::string(labels[i])+": numero invalido.");}
        }
        validate(p);return p;
    }
    std::optional<std::filesystem::path> chooseFile(bool save) {
        wchar_t path[32768]=L"overclock.json";OPENFILENAMEW ofn{};ofn.lStructSize=sizeof(ofn);ofn.hwndOwner=window;
        ofn.lpstrFilter=i18n::current==i18n::Language::English?L"JSON profile (*.json)\0*.json\0\0":L"Perfil JSON (*.json)\0*.json\0\0";
        auto title=localized(save?"Salvar":"Carregar");ofn.lpstrTitle=title.c_str();ofn.lpstrFile=path;ofn.nMaxFile=32768;ofn.lpstrDefExt=L"json";
        ofn.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
        if(save?GetSaveFileNameW(&ofn):GetOpenFileNameW(&ofn))return std::filesystem::path(path);
        if(CommDlgExtendedError())throw std::runtime_error("Falha ao abrir seletor de arquivos.");return {};
    }
    void loadProfile() {
        auto path=chooseFile(false);if(!path)return;
        auto p=fromJson(readJson(*path));
        if(!p.uuid.empty()) {
            auto it=std::find_if(devices.begin(),devices.end(),[&](auto& d){return d.uuid==p.uuid;});
            if(it==devices.end())throw std::runtime_error("A GPU do perfil nao esta conectada. Se desejar reutilizar o perfil em outra placa, edite gpu_uuid para vazio e revise os valores antes de Apply.");
            SendDlgItemMessageW(window,ID_GPU,CB_SETCURSEL,it-devices.begin(),0);selectGpu();
        }
        for(int i=0;i<FieldCount;++i)text(window,ID_FIELD_BASE+i,p.values[i]?std::to_string(*p.values[i]):"");
        currentFanMode=p.fanMode;currentFanPoints=p.fanPoints;
        SendDlgItemMessageW(window,ID_FAN_MODE,CB_SETCURSEL,currentFanMode==FanMode::Advanced?1:0,0);updateFanMode();
        CheckDlgButton(window,ID_KEEP,p.rememberValues?BST_CHECKED:BST_UNCHECKED);savePreferences();
        log("Perfil carregado: "+i18n::literal(utf8(path->filename().wstring()))+". Nenhum ajuste foi aplicado.");
        setStatus("Perfil carregado. Revise os valores e clique em Apply.");
    }
    void requestClose() {
        if(busy){setStatus("Aguarde a operacao atual antes de fechar.");return;}
        savePreferences();
        setBusy(true,"Encerrando sem alterar os ajustes da GPU...");
        worker->enqueue({TaskKind::Shutdown,{},{}});
    }
    void metrics(const Metrics& m) {
        auto n=[](std::optional<int> v,const char* unit){return v?std::to_string(*v)+unit:std::string("N/D");};
        setMetric(0,n(m.core," MHz"));setMetric(1,n(m.memory," MHz"));
        setMetric(2,n(m.temperature," °C"));setMetric(3,n(m.hotspot," °C"));
        setMetric(4,n(m.vram," °C"));setMetric(5,n(m.fan," %"));
        auto watts=[](std::optional<double> v){return v?std::to_string(int(std::lround(*v))):std::string("N/D");};
        setMetric(6,watts(m.power)+" / "+watts(m.powerLimit)+" W");
        setMetric(7,n(m.coreOffset," MHz"));setMetric(8,n(m.memoryOffset," MHz"));
        if(!busy) {
            SYSTEMTIME now;GetLocalTime(&now);char stamp[16];snprintf(stamp,sizeof(stamp),"%02d:%02d:%02d",now.wHour,now.wMinute,now.wSecond);
            setStatus(m.error.empty()?(demo?"DEMONSTRACAO | Dados simulados | ":"Leitura atualizada: ")+std::string(stamp):m.error);
        }
    }
    void event(Event& e) {
        if(e.kind==EventKind::Log){log(e.message);return;}
        modified=e.modified;
        if(e.kind==EventKind::Metrics){if(e.uuid==selected)metrics(e.metrics);return;}
        if(e.kind==EventKind::Devices) {
            std::string old=selected.empty()?startupSelected:selected;storeDraft();devices=std::move(e.devices);SendDlgItemMessageW(window,ID_GPU,CB_RESETCONTENT,0,0);
            int index=0;
            for(size_t i=0;i<devices.size();++i) {
                auto label=wide("GPU "+devices[i].index+" — "+devices[i].name);SendDlgItemMessageW(window,ID_GPU,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
                if(devices[i].uuid==old)index=int(i);
            }
            SendDlgItemMessageW(window,ID_GPU,CB_SETCURSEL,index,0);selectGpu();setBusy(false,"Selecione os valores desejados.");
            log(std::to_string(devices.size())+" dispositivo(s) encontrado(s). "+(demo?"Modo demonstracao: nenhum acesso a GPU real.":"Offsets e fans dependem do suporte do driver."));return;
        }
        if(e.task==TaskKind::Select)return;
        if(e.task==TaskKind::Shutdown && e.result.ok) {DestroyWindow(window);return;}
        setBusy(false);
        if(!e.result.ok){log(e.result.message);setStatus("Operacao nao concluida. Consulte o registro.");message(e.result.message,true);return;}
        std::string status=e.task==TaskKind::Apply?"Overclock aplicado nos campos preenchidos.":"Reset concluido para os recursos suportados.";
        log(status);setStatus(status);
    }
    void openVfAddon() {
        if(!vfAddon.module || selected.empty())return;
        std::string gpuName="NVIDIA GPU";
        for(const auto& d:devices)if(d.uuid==selected){gpuName=d.name;break;}
        if(vfAddon.openEditor(window,selected.c_str(),gpuName.c_str(),demo?TRUE:FALSE,theme::dark?TRUE:FALSE,i18n::current==i18n::Language::English?1:0)) {
            log("Curva V/F aplicada na GPU.");
            setStatus("Curva V/F aplicada na GPU.");
        }
    }
    void command(int id,int notification) {
        try {
            if(id>=ID_FIELD_BASE && id<ID_FIELD_BASE+FieldCount && notification==EN_KILLFOCUS) {
                if(theme::dark)RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
                return;
            }
            if(id==ID_ABOUT){DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_ABOUT),window,theme::about,0);return;}
            if(id==ID_DARK){theme::dark=!theme::dark;CheckDlgButton(window,ID_DARK,theme::dark?BST_CHECKED:BST_UNCHECKED);theme::apply(window);savePreferences();return;}
            if(id==ID_LANGUAGE){i18n::current=i18n::current==i18n::Language::Portuguese?i18n::Language::English:i18n::Language::Portuguese;applyLanguage();savePreferences();return;}
            if(id==IDCANCEL){minimizeTray();return;}
            if(busy)return;
            switch(id) {
                case ID_GPU:if(notification==CBN_SELCHANGE){selectGpu();savePreferences();}break;
                case ID_REFRESH:setBusy(true,"Procurando dispositivos...");worker->enqueue({TaskKind::Discover,{},{}});break;
                case ID_APPLY:{auto p=profile();storeDraft();savePreferences();setBusy(true,"Validando e aplicando parametros...");worker->enqueue({TaskKind::Apply,selected,p});break;}
                case ID_RESET:
                    setBusy(true,"Restaurando padroes da GPU selecionada...");worker->enqueue({TaskKind::Reset,selected,{}});break;
                case ID_CLEAR:for(int i=0;i<FieldCount;++i)text(window,ID_FIELD_BASE+i,"");storeDraft();log("Campos limpos. Os ajustes da GPU continuam como estavam.");break;
                case ID_SAVE:{auto p=profile();auto path=chooseFile(true);if(path){writeJson(*path,toJson(p));log("Perfil salvo: "+i18n::literal(utf8(path->filename().wstring())));}break;}
                case ID_LOAD:loadProfile();break;
                case ID_KEEP:savePreferences();break;
                case ID_STARTUP: {
                    bool enable=startWithWindows();
                    try{setStartupEnabled(enable);savePreferences();log(enable?"Inicializacao com o Windows ativada.":"Inicializacao com o Windows desativada.");}
                    catch(const std::exception& ex){CheckDlgButton(window,ID_STARTUP,enable?BST_UNCHECKED:BST_CHECKED);message(ex.what(),true);}
                    break;
                }
                case ID_FAN_MODE:
                    if(notification==CBN_SELCHANGE){currentFanMode=SendDlgItemMessageW(window,ID_FAN_MODE,CB_GETCURSEL,0,0)==1?FanMode::Advanced:FanMode::Simple;updateFanMode();savePreferences();}break;
                case ID_FAN_ADVANCED:
                    if(fanui::Dialog::show(window,currentFanPoints)){storeDraft();savePreferences();log("Curva de fan atualizada nos campos. Selecione o modo Avançado e clique em Apply para aplicá-la.");}break;
                case ID_VF_CURVE:
                    openVfAddon();break;
            }
        }catch(const std::exception& ex){message(ex.what(),true);}
    }
public:
    explicit App(bool d):demo(d){}
    INT_PTR handle(HWND h,UINT msg,WPARAM w,LPARAM l) {
        window=h;
        switch(msg) {
            case WM_INITDIALOG: {
                icon=LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDI_APP));SendMessageW(h,WM_SETICON,ICON_SMALL,reinterpret_cast<LPARAM>(icon));SendMessageW(h,WM_SETICON,ICON_BIG,reinterpret_cast<LPARAM>(icon));
                if(demo)SetWindowTextW(h,L"NVIDIA OC 1.3.13 - DEMONSTRACAO");
                LOGFONTW lf{};GetObjectW(reinterpret_cast<HFONT>(SendDlgItemMessageW(h,ID_TITLE,WM_GETFONT,0,0)),sizeof(lf),&lf);lf.lfWeight=FW_BOLD;lf.lfHeight=lf.lfHeight*3/2;titleFont=CreateFontIndirectW(&lf);SendDlgItemMessageW(h,ID_TITLE,WM_SETFONT,reinterpret_cast<WPARAM>(titleFont),TRUE);
                for(int i=0;i<FieldCount;++i){SendDlgItemMessageW(h,ID_FIELD_BASE+i,EM_SETLIMITTEXT,7,0);compactEdit(GetDlgItem(h,ID_FIELD_BASE+i));}
                SendDlgItemMessageW(h,ID_FAN_MODE,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"Simples"));
                SendDlgItemMessageW(h,ID_FAN_MODE,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"Avançado"));
                SendDlgItemMessageW(h,ID_FAN_MODE,CB_SETCURSEL,0,0);
                bool savedStartup=false;
                try {
                    directory=settingsDir();auto settings=directory/(demo?L"demo-settings.json":L"settings.json");
                    auto logFile=directory/(demo?L"demo.log":L"application.log");
                    if(std::filesystem::exists(logFile) && std::filesystem::file_size(logFile)>2*1024*1024){auto old=logFile;old+=L".old";std::filesystem::remove(old);std::filesystem::rename(logFile,old);}
                    if(std::filesystem::exists(settings)){auto saved=parseSettings(readJson(settings));CheckDlgButton(h,ID_KEEP,saved.remember?BST_CHECKED:BST_UNCHECKED);drafts=std::move(saved.drafts);startupSelected=saved.selected;i18n::current=i18n::parse(saved.language);theme::dark=saved.dark;savedStartup=saved.startWithWindows;}
                }catch(const std::exception& ex){log(std::string("Configuracao: ")+ex.what());}
                // The Run key decides the checkbox. A saved "on" with no Run
                // entry recreates it (settings copied to a new machine, entry
                // cleaned); an entry pointing elsewhere is rewritten to this
                // executable; a Task Manager disable is left disabled.
                bool startupOn=savedStartup;
                try {
                    startupOn=startupEnabled();
                    if(startupOn) {
                        auto current=startupRunValue();
                        if(!current || *current!=startupCommand())setStartupEnabled(true);
                    } else if(savedStartup && !startupRunValue()) {
                        setStartupEnabled(true);startupOn=true;
                    }
                }catch(const std::exception& ex){log(std::string("Inicializacao com o Windows: ")+ex.what());}
                CheckDlgButton(h,ID_STARTUP,startupOn?BST_CHECKED:BST_UNCHECKED);
                if(vfAddon.load()) {
                    log("Add-on carregado: vf_curve.dll (Editor de Curva V/F).");
                } else {
                    EnableWindow(GetDlgItem(h,ID_VF_CURVE),FALSE);
                    log("Add-on vf_curve.dll nao encontrado; editor V/F desabilitado.");
                }
                initializeLanguageUI();initializeHints();CheckDlgButton(h,ID_DARK,theme::dark?BST_CHECKED:BST_UNCHECKED);theme::apply(h);
                worker=std::make_unique<Worker>(h,demo,&vfAddon);setBusy(true);worker->enqueue({TaskKind::Discover,{},{}});return TRUE;
            }
            case WM_MEASUREITEM:{auto item=reinterpret_cast<MEASUREITEMSTRUCT*>(l);if(item->CtlType==ODT_COMBOBOX){item->itemHeight=18;return TRUE;}break;}
            case WM_SIZE:if(w==SIZE_MINIMIZED)minimizeTray();return TRUE;
            case WM_TRAY:if(l==WM_LBUTTONUP || l==WM_LBUTTONDBLCLK)restoreTray();else if(l==WM_RBUTTONUP){auto menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,i18n::current==i18n::Language::English?L"Open":L"Abrir");AppendMenuW(menu,MF_STRING,2,i18n::current==i18n::Language::English?L"Exit":L"Sair");POINT pt;GetCursorPos(&pt);SetForegroundWindow(window);int action=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,window,nullptr);DestroyMenu(menu);if(action==1)restoreTray();if(action==2){restoreTray();requestClose();}}return TRUE;
            case WM_DRAWITEM:if(theme::drawCombo(*reinterpret_cast<DRAWITEMSTRUCT*>(l)))return TRUE;if(w==ID_LANGUAGE){drawLanguageFlag(*reinterpret_cast<DRAWITEMSTRUCT*>(l));return TRUE;}break;
            case WM_CTLCOLORDLG:case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX:return theme::color(msg,w);
            case WM_COMMAND:command(LOWORD(w),HIWORD(w));return TRUE;
            case WM_CLOSE:requestClose();return TRUE;
            case WM_UPDATE:{std::unique_ptr<Event> e(reinterpret_cast<Event*>(l));event(*e);return TRUE;}
            case WM_QUERYENDSESSION:
                savePreferences();SetWindowLongPtrW(h,DWLP_MSGRESULT,TRUE);return TRUE;
            case WM_ENDSESSION:if(w){worker->stop();DestroyWindow(h);}return TRUE;
            case WM_DESTROY:
                if(inTray){Shell_NotifyIconW(NIM_DELETE,&tray);inTray=false;}
                worker->stop();
                {MSG pending;while(PeekMessageW(&pending,h,WM_UPDATE,WM_UPDATE,PM_REMOVE))delete reinterpret_cast<Event*>(pending.lParam);}
                if(titleFont)DeleteObject(titleFont);PostQuitMessage(0);return TRUE;
        }
        return FALSE;
    }
    static INT_PTR CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l) {
        auto app=reinterpret_cast<App*>(GetWindowLongPtrW(h,DWLP_USER));
        if(m==WM_INITDIALOG){app=reinterpret_cast<App*>(l);SetWindowLongPtrW(h,DWLP_USER,l);}
        return app?app->handle(h,m,w,l):FALSE;
    }
};
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int show) {
    int argc=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);bool demo=false;
    for(int i=1;i<argc;++i)if(std::wstring(argv[i])==L"--demo")demo=true;LocalFree(argv);
    try{auto path=settingsDir()/(demo?L"demo-settings.json":L"settings.json");if(std::filesystem::exists(path))i18n::current=i18n::parse(parseSettings(readJson(path)).language);}catch(...){}
    HANDLE instanceMutex=CreateMutexW(nullptr,TRUE,demo?L"Local\\CaioFonseca.NvidiaOC.Demo":L"Local\\CaioFonseca.NvidiaOC");
    if(!instanceMutex || GetLastError()==ERROR_ALREADY_EXISTS) {MessageBoxW(nullptr,localized("O NVIDIA OC ja esta aberto. Verifique a barra de tarefas do Windows.").c_str(),L"NVIDIA OC",MB_OK|MB_ICONINFORMATION);if(instanceMutex)CloseHandle(instanceMutex);return 0;}
    INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_STANDARD_CLASSES|ICC_WIN95_CLASSES};InitCommonControlsEx(&controls);CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    App app(demo);HWND window=CreateDialogParamW(instance,MAKEINTRESOURCEW(IDD_MAIN),nullptr,App::proc,reinterpret_cast<LPARAM>(&app));
    if(!window){MessageBoxW(nullptr,localized("Nao foi possivel criar a janela.").c_str(),L"NVIDIA OC",MB_OK|MB_ICONERROR);CloseHandle(instanceMutex);return 1;}
    ACCEL accelKeys[]={{FVIRTKEY,VK_ESCAPE,IDCANCEL},{FVIRTKEY,VK_F1,ID_ABOUT},{FVIRTKEY|FALT,'U',ID_REFRESH},
        {FVIRTKEY|FALT,'A',ID_APPLY},{FVIRTKEY|FALT,'R',ID_RESET},{FVIRTKEY|FALT,'L',ID_CLEAR},
        {FVIRTKEY|FALT,'S',ID_SAVE},{FVIRTKEY|FALT,'O',ID_LOAD},{FVIRTKEY|FALT,'F',ID_FAN_ADVANCED},
        {FVIRTKEY|FALT,'V',ID_VF_CURVE},{FVIRTKEY|FCONTROL,'T',ID_DARK},{FVIRTKEY|FALT,'I',ID_LANGUAGE}};
    auto accelerators=CreateAcceleratorTableW(accelKeys,sizeof(accelKeys)/sizeof(accelKeys[0]));
    ShowWindow(window,show);MSG msg{};int result;
    while((result=GetMessageW(&msg,nullptr,0,0))>0) {
        if(IsWindowEnabled(window) && IsWindowVisible(window) &&
           (GetActiveWindow()==window || GetForegroundWindow()==window || msg.hwnd==window || IsChild(window,msg.hwnd))) {
            if(msg.message==WM_KEYDOWN && msg.wParam==VK_ESCAPE) {
                PostMessageW(window,WM_COMMAND,MAKEWPARAM(IDCANCEL,0),0);
                continue;
            }
            if(msg.message==WM_CHAR && msg.wParam==VK_ESCAPE) {
                continue;
            }
        }
        if(!TranslateAcceleratorW(window,accelerators,&msg) && !IsDialogMessageW(window,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
    }
    DestroyAcceleratorTable(accelerators);CoUninitialize();ReleaseMutex(instanceMutex);CloseHandle(instanceMutex);return result<0?1:0;
}