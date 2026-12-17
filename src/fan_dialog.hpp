#pragma once
#include <windowsx.h>
#include "model.hpp"
#include "resource.h"

// Shared by main and advanced dialogs; match the edit height to its actual font.
inline void compactEdit(HWND edit) {
    HDC dc=GetDC(edit);auto font=reinterpret_cast<HFONT>(SendMessageW(edit,WM_GETFONT,0,0));
    auto old=SelectObject(dc,font);TEXTMETRICW tm{};GetTextMetricsW(dc,&tm);SelectObject(dc,old);ReleaseDC(edit,dc);
    RECT r{};GetWindowRect(edit,&r);MapWindowPoints(nullptr,GetParent(edit),reinterpret_cast<POINT*>(&r),2);
    int padding=std::max(4,int(tm.tmHeight)/3),height=int(tm.tmHeight)+padding;
    SetWindowPos(edit,nullptr,r.left,r.top+(r.bottom-r.top-height)/2,r.right-r.left,height,SWP_NOZORDER|SWP_NOACTIVATE);
    SendMessageW(edit,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(2,2));
}
namespace fanui {
constexpr UINT KNOB_SET=WM_USER+10;
constexpr wchar_t KNOB_CLASS[]=L"NvidiaOC.RotaryKnob";
struct Knob {
    int value=0,low=0,high=100,wheel=0;
    bool temperature=false;
    static void changed(HWND h,Knob& k,int value) {
        value=std::clamp(value,k.low,k.high);if(value==k.value)return;
        k.value=value;InvalidateRect(h,nullptr,FALSE);
        SendMessageW(GetParent(h),WM_COMMAND,MAKEWPARAM(GetDlgCtrlID(h),BN_CLICKED),reinterpret_cast<LPARAM>(h));
    }
    static void pointer(HWND h,Knob& k,int x,int y) {
        RECT r;GetClientRect(h,&r);double dx=x-r.right/2.0,dy=y-r.bottom/2.0;
        if(dx*dx+dy*dy<25)return;
        constexpr double pi=3.141592653589793;
        double angle=std::atan2(dy,dx)*180/pi;if(angle<0)angle+=360;
        if(angle<135){if(angle<=45)angle+=360;else angle=angle<90?405:135;}
        changed(h,k,k.low+int(std::lround((angle-135)/270*(k.high-k.low))));
    }
    static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l) {
        auto k=reinterpret_cast<Knob*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(msg==WM_NCCREATE){k=new Knob;SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(k));}
        if(!k)return DefWindowProcW(h,msg,w,l);
        switch(msg) {
            case KNOB_SET:k->temperature=w!=0;k->low=k->temperature?20:0;k->high=k->temperature?85:100;k->value=std::clamp(int(l),k->low,k->high);InvalidateRect(h,nullptr,FALSE);return 0;
            case WM_GETDLGCODE:return DLGC_WANTARROWS;
            case WM_LBUTTONDOWN:SetFocus(h);SetCapture(h);pointer(h,*k,GET_X_LPARAM(l),GET_Y_LPARAM(l));return 0;
            case WM_MOUSEMOVE:if(GetCapture()==h)pointer(h,*k,GET_X_LPARAM(l),GET_Y_LPARAM(l));return 0;
            case WM_LBUTTONUP:if(GetCapture()==h)ReleaseCapture();return 0;
            case WM_MOUSEWHEEL:
                k->wheel+=GET_WHEEL_DELTA_WPARAM(w);
                while(std::abs(k->wheel)>=WHEEL_DELTA){int dir=k->wheel>0?1:-1;changed(h,*k,k->value+dir);k->wheel-=dir*WHEEL_DELTA;}return 0;
            case WM_KEYDOWN:
                if(w==VK_UP || w==VK_RIGHT)changed(h,*k,k->value+1);
                else if(w==VK_DOWN || w==VK_LEFT)changed(h,*k,k->value-1);
                else if(w==VK_PRIOR)changed(h,*k,k->value+5);
                else if(w==VK_NEXT)changed(h,*k,k->value-5);
                else if(w==VK_HOME)changed(h,*k,k->low);
                else if(w==VK_END)changed(h,*k,k->high);return 0;
            case WM_SETFOCUS:case WM_KILLFOCUS:InvalidateRect(h,nullptr,FALSE);return 0;
            case WM_ERASEBKGND:return 1;
            case WM_PAINT: {
                PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);
                FillRect(dc,&r,(theme::dark?theme::background:GetSysColorBrush(COLOR_BTNFACE)));int cx=r.right/2,cy=r.bottom/2,radius=std::min(cx,cy)-5;
                constexpr double pi=3.141592653589793;
                int active=int(std::lround(90.0*(k->value-k->low)/(k->high-k->low)));
                for(int i=0;i<90;++i) {
                    double a=(135+i*3)*pi/180,b=(138+i*3)*pi/180;
                    HPEN pen=CreatePen(PS_SOLID,4,i<active?RGB(85,155,34):RGB(190,198,205));auto old=SelectObject(dc,pen);
                    MoveToEx(dc,cx+int(radius*std::cos(a)),cy+int(radius*std::sin(a)),nullptr);LineTo(dc,cx+int(radius*std::cos(b)),cy+int(radius*std::sin(b)));
                    SelectObject(dc,old);DeleteObject(pen);
                }
                double a=(135+270.0*(k->value-k->low)/(k->high-k->low))*pi/180;
                auto pen=CreatePen(PS_SOLID,3,RGB(50,100,30));auto oldPen=SelectObject(dc,pen);
                MoveToEx(dc,cx+int((radius-13)*std::cos(a)),cy+int((radius-13)*std::sin(a)),nullptr);LineTo(dc,cx+int((radius-5)*std::cos(a)),cy+int((radius-5)*std::sin(a)));SelectObject(dc,oldPen);DeleteObject(pen);
                auto oldFont=SelectObject(dc,reinterpret_cast<HFONT>(SendMessageW(GetParent(h),WM_GETFONT,0,0)));
                SetBkMode(dc,TRANSPARENT);SetTextColor(dc,(theme::dark?RGB(235,235,235):GetSysColor(COLOR_WINDOWTEXT)));
                auto label=std::to_wstring(k->value)+(k->temperature?L" °C":L" %");DrawTextW(dc,label.c_str(),-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
                SelectObject(dc,oldFont);if(GetFocus()==h){InflateRect(&r,-1,-1);DrawFocusRect(dc,&r);}EndPaint(h,&ps);return 0;
            }
            case WM_NCDESTROY:delete k;SetWindowLongPtrW(h,GWLP_USERDATA,0);break;
        }
        return DefWindowProcW(h,msg,w,l);
    }
};
inline void registerKnob() {
    WNDCLASSW wc{};wc.lpfnWndProc=Knob::proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=KNOB_CLASS;wc.hCursor=LoadCursorW(nullptr,IDC_HAND);RegisterClassW(&wc);
}
class Dialog {
    oc::FanCurve points;bool syncing=false;
    static std::optional<int> input(HWND h,int id) {
        wchar_t b[32]{};GetDlgItemTextW(h,id,b,32);std::wstring s=b;
        if(s.empty() || !std::all_of(s.begin(),s.end(),[](wchar_t c){return c>=L'0'&&c<=L'9';}))return {};
        try{return std::stoi(s);}catch(...){return {};}
    }
    void fill(HWND h) {
        syncing=true;
        for(int i=0;i<5;++i) {
            SetDlgItemInt(h,ID_ADV_TEMP+i,points[i].temperature,FALSE);SetDlgItemInt(h,ID_ADV_PERCENT+i,points[i].percent,FALSE);
            SendDlgItemMessageW(h,ID_KNOB_TEMP+i,KNOB_SET,TRUE,points[i].temperature);
            SendDlgItemMessageW(h,ID_KNOB_PERCENT+i,KNOB_SET,FALSE,points[i].percent);
        }
        syncing=false;InvalidateRect(GetDlgItem(h,ID_CURVE_CHART),nullptr,TRUE);
    }
    void chart(const DRAWITEMSTRUCT& di) {
        HDC dc=di.hDC;RECT r=di.rcItem;FillRect(dc,&r,(theme::dark?theme::field:GetSysColorBrush(COLOR_WINDOW)));
        int left=r.left+34,top=r.top+10,right=r.right-16,bottom=r.bottom-24;
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,(theme::dark?RGB(235,235,235):GetSysColor(COLOR_WINDOWTEXT)));
        auto oldFont=SelectObject(dc,reinterpret_cast<HFONT>(SendMessageW(GetParent(di.hwndItem),WM_GETFONT,0,0)));
        for(int v=0;v<=100;v+=25) {
            int y=bottom-(bottom-top)*v/100;
            HPEN pen=CreatePen(PS_SOLID,1,RGB(215,220,224));auto old=SelectObject(dc,pen);MoveToEx(dc,left,y,nullptr);LineTo(dc,right,y);SelectObject(dc,old);DeleteObject(pen);
            auto label=std::to_wstring(v);RECT labelRect{r.left,y-8,left-4,y+8};DrawTextW(dc,label.c_str(),-1,&labelRect,DT_RIGHT|DT_SINGLELINE|DT_VCENTER);
        }
        for(int v:{20,40,60,85}) {int x=left+(right-left)*(v-20)/65;auto label=std::to_wstring(v)+L" °C";RECT lr{x-22,bottom+4,x+22,r.bottom};DrawTextW(dc,label.c_str(),-1,&lr,DT_CENTER|DT_SINGLELINE);}
        HPEN pen=CreatePen(PS_SOLID,2,RGB(85,155,34));auto old=SelectObject(dc,pen);
        for(int i=0;i<5;++i) {int x=left+(right-left)*(points[i].temperature-20)/65,y=bottom-(bottom-top)*points[i].percent/100;if(i==0)MoveToEx(dc,x,y,nullptr);else LineTo(dc,x,y);}
        for(auto p:points){int x=left+(right-left)*(p.temperature-20)/65,y=bottom-(bottom-top)*p.percent/100;Ellipse(dc,x-4,y-4,x+4,y+4);}
        SelectObject(dc,old);DeleteObject(pen);SelectObject(dc,oldFont);
    }
    INT_PTR handle(HWND h,UINT msg,WPARAM w,LPARAM l) {
        switch(msg) {
            case WM_INITDIALOG:
                theme::apply(h);
                SetWindowTextW(h,oc::localized("Configuração avançada de fan").c_str());
                for(int id:{800,801,840,IDOK,IDCANCEL})oc::localizeControl(h,id);
                for(int i=0;i<5;++i)for(int base:{810,820,830})oc::localizeControl(h,base+i);
                for(int i=0;i<5;++i)for(int id:{ID_ADV_TEMP+i,ID_ADV_PERCENT+i}){compactEdit(GetDlgItem(h,id));SendDlgItemMessageW(h,id,EM_SETLIMITTEXT,3,0);}fill(h);return TRUE;
            case WM_CTLCOLORDLG:case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:case WM_CTLCOLOREDIT:return theme::color(msg,w);
            case WM_DRAWITEM:if(w==ID_CURVE_CHART){chart(*reinterpret_cast<DRAWITEMSTRUCT*>(l));return TRUE;}break;
            case WM_CLOSE:EndDialog(h,IDCANCEL);return TRUE;
            case WM_COMMAND: {
                int id=LOWORD(w),code=HIWORD(w);if(syncing)return TRUE;
                if(code==EN_KILLFOCUS && theme::dark){RedrawWindow(h,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);}
                if(id==IDCANCEL){EndDialog(h,IDCANCEL);return TRUE;}
                if(id==IDOK) {
                    try {
                        oc::FanCurve candidate;
                        for(int i=0;i<5;++i) {auto t=input(h,ID_ADV_TEMP+i),f=input(h,ID_ADV_PERCENT+i);if(!t || !f)throw std::runtime_error("Preencha temperatura e percentual nos cinco pontos com numeros inteiros.");candidate[i]={*t,*f};}
                        oc::validateCurve(candidate);points=candidate;EndDialog(h,IDOK);
                    }catch(const std::exception& ex){MessageBoxW(h,oc::localized(ex.what()).c_str(),oc::localized("Curva de fan").c_str(),MB_OK|MB_ICONWARNING);}return TRUE;
                }
                for(int i=0;i<5;++i) {
                    bool temp=id==ID_ADV_TEMP+i || id==ID_KNOB_TEMP+i;
                    if(id!=ID_ADV_TEMP+i && id!=ID_ADV_PERCENT+i && id!=ID_KNOB_TEMP+i && id!=ID_KNOB_PERCENT+i)continue;
                    int edit=temp?ID_ADV_TEMP+i:ID_ADV_PERCENT+i,knob=temp?ID_KNOB_TEMP+i:ID_KNOB_PERCENT+i;
                    std::optional<int> value;
                    if(id==knob && code==BN_CLICKED){auto k=reinterpret_cast<Knob*>(GetWindowLongPtrW(GetDlgItem(h,knob),GWLP_USERDATA));value=k->value;syncing=true;SetDlgItemInt(h,edit,*value,FALSE);syncing=false;}
                    else if(id==edit && code==EN_CHANGE)value=input(h,edit);
                    if(value && *value>=(temp?20:0) && *value<=(temp?85:100)) {
                        if(temp)points[i].temperature=*value;else points[i].percent=*value;
                        SendDlgItemMessageW(h,knob,KNOB_SET,temp,*value);InvalidateRect(GetDlgItem(h,ID_CURVE_CHART),nullptr,FALSE);
                    }
                    return TRUE;
                }
                break;
            }
        }
        return FALSE;
    }
    static INT_PTR CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l) {
        auto self=reinterpret_cast<Dialog*>(GetWindowLongPtrW(h,DWLP_USER));
        if(m==WM_INITDIALOG){self=reinterpret_cast<Dialog*>(l);SetWindowLongPtrW(h,DWLP_USER,l);}
        return self?self->handle(h,m,w,l):FALSE;
    }
public:
    static bool show(HWND owner,oc::FanCurve& value) {
        registerKnob();Dialog d;d.points=value;
        INT_PTR result=DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_FAN),owner,proc,reinterpret_cast<LPARAM>(&d));
        if(result==-1)throw std::runtime_error("Nao foi possivel abrir a janela de fan avancado.");
        if(result==IDOK){value=d.points;return true;}return false;
    }
};
}
