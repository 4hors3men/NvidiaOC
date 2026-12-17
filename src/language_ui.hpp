#pragma once
#include "i18n.hpp"
namespace oc {
inline std::wstring localized(const std::string& s) {return wide(i18n::translate(s));}
inline void localizeControl(HWND window,int id) {
    wchar_t value[1024]{};GetDlgItemTextW(window,id,value,1024);
    SetDlgItemTextW(window,id,localized(utf8(value)).c_str());
}
inline void drawLanguageFlag(const DRAWITEMSTRUCT& di) {
    HDC dc=di.hDC;RECT frame=di.rcItem;
    FillRect(dc,&frame,GetSysColorBrush(COLOR_BTNFACE));
    RECT r=frame;InflateRect(&r,-2,-2);
    if(di.itemState&ODS_SELECTED)OffsetRect(&r,1,1);
    int saved=SaveDC(dc);IntersectClipRect(dc,r.left,r.top,r.right,r.bottom);
    SetMapMode(dc,MM_ANISOTROPIC);SetWindowExtEx(dc,60,36,nullptr);
    SetViewportOrgEx(dc,r.left,r.top,nullptr);SetViewportExtEx(dc,r.right-r.left,r.bottom-r.top,nullptr);
    auto rect=[&](int x,int y,int w,int h,COLORREF color){RECT area{x,y,x+w,y+h};auto brush=CreateSolidBrush(color);FillRect(dc,&area,brush);DeleteObject(brush);};
    auto polygon=[&](POINT* points,int count,COLORREF color){auto brush=CreateSolidBrush(color);auto old=SelectObject(dc,brush);auto pen=SelectObject(dc,GetStockObject(NULL_PEN));Polygon(dc,points,count);SelectObject(dc,pen);SelectObject(dc,old);DeleteObject(brush);};
    if(i18n::current==i18n::Language::Portuguese) {
        rect(0,0,60,36,RGB(1,33,105));
        POINT white1[]={{0,0},{7,0},{60,32},{60,36},{53,36},{0,4}};
        POINT white2[]={{53,0},{60,0},{60,4},{7,36},{0,36},{0,32}};
        polygon(white1,6,RGB(255,255,255));polygon(white2,6,RGB(255,255,255));
        POINT red1[]={{0,0},{3,0},{30,16},{30,18}};
        POINT red2[]={{30,18},{33,18},{60,34},{60,36}};
        POINT red3[]={{60,0},{60,2},{33,18},{30,18}};
        POINT red4[]={{30,18},{30,20},{3,36},{0,36}};
        for(auto points:{red1,red2,red3,red4})polygon(points,4,RGB(200,16,46));
        rect(0,12,60,12,RGB(255,255,255));rect(24,0,12,36,RGB(255,255,255));
        rect(0,14,60,8,RGB(200,16,46));rect(26,0,8,36,RGB(200,16,46));
    } else {
        rect(0,0,60,36,RGB(0,156,59));
        POINT diamond[]={{30,3},{56,18},{30,33},{4,18}};polygon(diamond,4,RGB(255,223,0));
        auto brush=CreateSolidBrush(RGB(0,39,118));auto old=SelectObject(dc,brush);auto pen=SelectObject(dc,GetStockObject(NULL_PEN));
        Ellipse(dc,19,7,42,30);SelectObject(dc,pen);SelectObject(dc,old);DeleteObject(brush);
        POINT band[]={{20,13},{29,13},{40,18},{41,21},{29,16},{20,16}};polygon(band,6,RGB(255,255,255));
        for(POINT p: {POINT{26,20},POINT{32,23},POINT{35,19},POINT{29,26},POINT{37,24}})rect(p.x,p.y,1,1,RGB(255,255,255));
    }
    RestoreDC(dc,saved);
    if(di.itemState&ODS_FOCUS)DrawFocusRect(dc,&frame);
}
}
