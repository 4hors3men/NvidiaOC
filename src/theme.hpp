#pragma once
#include <algorithm>

namespace theme {
inline bool dark = false;
inline HBRUSH background = CreateSolidBrush(RGB(30, 33, 37));
inline HBRUSH field = CreateSolidBrush(RGB(38, 42, 47));
inline HBRUSH btnNormal = CreateSolidBrush(RGB(48, 53, 60));
inline HBRUSH btnHover = CreateSolidBrush(RGB(62, 68, 77));
inline HBRUSH btnPressed = CreateSolidBrush(RGB(36, 40, 46));
inline HBRUSH btnDisabled = CreateSolidBrush(RGB(36, 39, 44));

inline void enableDarkTitleBar(HWND h, bool enable) {
    static bool lastSet = false;
    if (!enable && !lastSet) return;
    lastSet = enable;
    BOOL value = enable ? TRUE : FALSE;
    DwmSetWindowAttribute(h, 20, &value, sizeof(value));
    HMODULE ux = GetModuleHandleW(L"uxtheme.dll");
    if (ux) {
        using fnAllowDarkModeForWindow = bool (WINAPI *)(HWND, bool);
        using fnSetPreferredAppMode = int (WINAPI *)(int);
        auto setMode = reinterpret_cast<fnSetPreferredAppMode>(GetProcAddress(ux, MAKEINTRESOURCEA(135)));
        auto allowWnd = reinterpret_cast<fnAllowDarkModeForWindow>(GetProcAddress(ux, MAKEINTRESOURCEA(133)));
        if (setMode) setMode(enable ? 2 : 0);
        if (allowWnd) allowWnd(h, enable);
    }
}

inline LRESULT CALLBACK staticPaint(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    if (dark && m == WM_ERASEBKGND) {
        RECT r; GetClientRect(h, &r);
        FillRect(reinterpret_cast<HDC>(w), &r, background);
        return 1;
    }
    if (dark && m == WM_PAINT) {
        auto s = GetWindowLongPtrW(h, GWL_STYLE);
        if ((s & SS_TYPEMASK) != SS_ICON && (s & SS_TYPEMASK) != SS_OWNERDRAW) {
            PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r);
            FillRect(dc, &r, background);
            auto f = reinterpret_cast<HFONT>(SendMessageW(h, WM_GETFONT, 0, 0));
            auto old = f ? SelectObject(dc, f) : nullptr;
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, IsWindowEnabled(h) ? RGB(230, 234, 240) : RGB(125, 130, 140));
            wchar_t t[512]{}; GetWindowTextW(h, t, 512);
            UINT fmt = (s & SS_CENTER) ? DT_CENTER : ((s & SS_RIGHT) ? DT_RIGHT : DT_LEFT);
            if (s & SS_PATHELLIPSIS) fmt |= DT_SINGLELINE | DT_PATH_ELLIPSIS;
            else fmt |= DT_WORDBREAK;
            DrawTextW(dc, t, -1, &r, fmt);
            if (old) SelectObject(dc, old);
            EndPaint(h, &ps);
            return 0;
        }
    }
    return DefSubclassProc(h, m, w, l);
}

inline LRESULT CALLBACK groupPaint(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    if (dark && m == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r);
        FillRect(dc, &r, background);
        auto f = reinterpret_cast<HFONT>(SendMessageW(h, WM_GETFONT, 0, 0));
        auto old = f ? SelectObject(dc, f) : nullptr;
        wchar_t t[256]{}; GetWindowTextW(h, t, 256);
        SIZE sz{}; GetTextExtentPoint32W(dc, t, lstrlenW(t), &sz);
        int top = sz.cy / 2;
        auto pen = CreatePen(PS_SOLID, 1, RGB(66, 72, 82));
        auto oldPen = SelectObject(dc, pen);
        auto oldBr = SelectObject(dc, GetStockObject(NULL_BRUSH));
        RoundRect(dc, r.left, r.top + top, r.right, r.bottom, 6, 6);
        SelectObject(dc, oldBr); SelectObject(dc, oldPen); DeleteObject(pen);
        if (t[0]) {
            RECT tr{r.left + 8, r.top, r.left + 14 + sz.cx, r.top + sz.cy};
            FillRect(dc, &tr, background);
            SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(230, 234, 240));
            RECT tx{r.left + 11, r.top, r.left + 13 + sz.cx, r.top + sz.cy};
            DrawTextW(dc, t, -1, &tx, DT_LEFT | DT_SINGLELINE);
        }
        if (old) SelectObject(dc, old);
        EndPaint(h, &ps);
        return 0;
    }
    return DefSubclassProc(h, m, w, l);
}

inline LRESULT CALLBACK checkPaint(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    if (dark && m == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r);
        FillRect(dc, &r, background);
        int box = 13, y = (r.bottom - box) / 2;
        RECT b{r.left + 1, y, r.left + 1 + box, y + box};
        bool checked = SendMessageW(h, BM_GETCHECK, 0, 0) == BST_CHECKED;
        FillRect(dc, &b, checked ? btnHover : field);
        auto pen = CreatePen(PS_SOLID, 1, checked ? RGB(115, 165, 235) : RGB(88, 95, 108));
        auto oldPen = SelectObject(dc, pen); auto oldBr = SelectObject(dc, GetStockObject(NULL_BRUSH));
        Rectangle(dc, b.left, b.top, b.right, b.bottom);
        SelectObject(dc, oldBr); SelectObject(dc, oldPen); DeleteObject(pen);
        if (checked) {
            auto ck = CreatePen(PS_SOLID, 2, RGB(235, 240, 246));
            auto op = SelectObject(dc, ck);
            MoveToEx(dc, b.left + 3, b.top + 6, nullptr); LineTo(dc, b.left + 6, b.top + 9); LineTo(dc, b.left + 10, b.top + 3);
            SelectObject(dc, op); DeleteObject(ck);
        }
        auto f = reinterpret_cast<HFONT>(SendMessageW(h, WM_GETFONT, 0, 0));
        auto old = f ? SelectObject(dc, f) : nullptr;
        SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(230, 234, 240));
        wchar_t t[256]{}; GetWindowTextW(h, t, 256);
        RECT tr{b.right + 6, r.top, r.right, r.bottom};
        DrawTextW(dc, t, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        if (old) SelectObject(dc, old);
        EndPaint(h, &ps);
        return 0;
    }
    return DefSubclassProc(h, m, w, l);
}

inline LRESULT CALLBACK buttonPaint(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR d) {
    if (dark && (m == WM_ENABLE || m == WM_SETFOCUS || m == WM_KILLFOCUS || m == BM_SETSTATE || m == BM_SETSTYLE || m == WM_UPDATEUISTATE)) {
        LRESULT res = DefSubclassProc(h, m, w, l);
        InvalidateRect(h, nullptr, FALSE);
        return res;
    }
    if (dark && m == WM_ERASEBKGND) {
        RECT r; GetClientRect(h, &r); FillRect(reinterpret_cast<HDC>(w), &r, background); return 1;
    }
    if (dark && (m == WM_MOUSEMOVE || m == WM_MOUSELEAVE)) {
        bool hover = m == WM_MOUSEMOVE;
        if (hover && !d) {
            TRACKMOUSEEVENT t{sizeof(t), TME_LEAVE, h, 0}; TrackMouseEvent(&t);
            SetWindowSubclass(h, buttonPaint, 1, 1); InvalidateRect(h, nullptr, FALSE);
        } else if (!hover && d) {
            SetWindowSubclass(h, buttonPaint, 1, 0); InvalidateRect(h, nullptr, FALSE);
        }
    }
    if (dark && m == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r);
        FillRect(dc, &r, background);
        bool enabled = IsWindowEnabled(h) != FALSE, pressed = (SendMessageW(h, BM_GETSTATE, 0, 0) & BST_PUSHED) != 0;
        RECT b = r; InflateRect(&b, -1, -1);
        auto fill = !enabled ? btnDisabled : (pressed ? btnPressed : (d ? btnHover : btnNormal));
        FillRect(dc, &b, fill);
        bool def = (GetWindowLongPtrW(h, GWL_STYLE) & BS_DEFPUSHBUTTON) == BS_DEFPUSHBUTTON;
        auto pen = CreatePen(PS_SOLID, 1, def ? RGB(95, 138, 200) : (d && enabled ? RGB(104, 114, 128) : RGB(76, 82, 92)));
        auto oldPen = SelectObject(dc, pen); auto oldBr = SelectObject(dc, GetStockObject(NULL_BRUSH));
        RoundRect(dc, b.left, b.top, b.right, b.bottom, 5, 5);
        SelectObject(dc, oldBr); SelectObject(dc, oldPen); DeleteObject(pen);
        auto f = reinterpret_cast<HFONT>(SendMessageW(h, WM_GETFONT, 0, 0));
        auto old = f ? SelectObject(dc, f) : nullptr;
        SetBkMode(dc, TRANSPARENT); SetTextColor(dc, enabled ? RGB(236, 240, 245) : RGB(120, 126, 136));
        wchar_t t[256]{}; GetWindowTextW(h, t, 256);
        DrawTextW(dc, t, -1, &b, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        if (old) SelectObject(dc, old);
        EndPaint(h, &ps);
        return 0;
    }
    return DefSubclassProc(h, m, w, l);
}

inline void style(HWND w, bool isDark) {
    wchar_t cls[32]{}; GetClassNameW(w, cls, 32);
    auto s = GetWindowLongPtrW(w, GWL_STYLE);
    if (!lstrcmpiW(cls, L"Static")) {
        if (isDark) {
            SetWindowTheme(w, L"", nullptr);
            SetWindowSubclass(w, staticPaint, 1, 0);
        } else {
            RemoveWindowSubclass(w, staticPaint, 1);
            SetWindowTheme(w, nullptr, nullptr);
        }
    } else if (!lstrcmpiW(cls, L"Button")) {
        auto type = s & BS_TYPEMASK;
        if (type == BS_GROUPBOX) {
            if (isDark) { SetWindowTheme(w, L"", nullptr); SetWindowSubclass(w, groupPaint, 1, 0); }
            else { RemoveWindowSubclass(w, groupPaint, 1); SetWindowTheme(w, nullptr, nullptr); }
        } else if (type == BS_AUTOCHECKBOX || type == BS_CHECKBOX) {
            if (isDark) { SetWindowTheme(w, L"", nullptr); SetWindowSubclass(w, checkPaint, 1, 0); }
            else { RemoveWindowSubclass(w, checkPaint, 1); SetWindowTheme(w, nullptr, nullptr); }
        } else if (type == BS_PUSHBUTTON || type == BS_DEFPUSHBUTTON) {
            if (isDark) { SetWindowTheme(w, L"", nullptr); SetWindowSubclass(w, buttonPaint, 1, 0); }
            else { RemoveWindowSubclass(w, buttonPaint, 1); SetWindowTheme(w, nullptr, nullptr); }
        }
    } else if (!lstrcmpiW(cls, L"Edit") || !lstrcmpiW(cls, L"ComboBox")) {
        SetWindowTheme(w, isDark ? L"DarkMode_CFD" : nullptr, nullptr);
    }
}

inline void applyWindowIcon(HWND h) {
    HINSTANCE inst = GetModuleHandleW(nullptr);
    auto smallIcon = reinterpret_cast<HICON>(LoadImageW(inst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR | LR_SHARED));
    auto bigIcon = reinterpret_cast<HICON>(LoadImageW(inst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR | LR_SHARED));
    if (smallIcon) SendMessageW(h, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(smallIcon));
    if (bigIcon) SendMessageW(h, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(bigIcon));
}

inline void apply(HWND dialog) {
    applyWindowIcon(dialog);
    enableDarkTitleBar(dialog, dark);
    SetWindowTheme(dialog, dark ? L"" : nullptr, nullptr);
    EnumChildWindows(dialog, [](HWND w, LPARAM p) -> BOOL { style(w, p != 0); return TRUE; }, dark ? 1 : 0);
    RedrawWindow(dialog, nullptr, nullptr, RDW_INVALIDATE | (dark ? RDW_ERASE : 0) | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

inline INT_PTR color(UINT msg, WPARAM w) {
    if (!dark) return 0;
    auto dc = reinterpret_cast<HDC>(w);
    SetTextColor(dc, RGB(230, 234, 240));
    if (msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX) {
        SetBkColor(dc, RGB(38, 42, 47));
        return reinterpret_cast<INT_PTR>(field);
    }
    SetBkColor(dc, RGB(30, 33, 37));
    return reinterpret_cast<INT_PTR>(background);
}

inline bool drawCombo(const DRAWITEMSTRUCT& d) {
    if (d.CtlType != ODT_COMBOBOX) return false;
    bool sel = (d.itemState & ODS_SELECTED) != 0, dis = (d.itemState & ODS_DISABLED) != 0;
    auto bg = dark ? (sel ? RGB(64, 96, 148) : RGB(38, 42, 47)) : GetSysColor(sel ? COLOR_HIGHLIGHT : COLOR_WINDOW);
    auto fg = dark ? (dis ? RGB(125, 130, 140) : RGB(235, 239, 245)) : GetSysColor(dis ? COLOR_GRAYTEXT : (sel ? COLOR_HIGHLIGHTTEXT : COLOR_WINDOWTEXT));
    auto b = CreateSolidBrush(bg); FillRect(d.hDC, &d.rcItem, b); DeleteObject(b);
    if (d.itemID != UINT(-1)) {
        int len = int(SendMessageW(d.hwndItem, CB_GETLBTEXTLEN, d.itemID, 0));
        if (len > 0) {
            std::wstring text(len + 1, L'\0');
            SendMessageW(d.hwndItem, CB_GETLBTEXT, d.itemID, reinterpret_cast<LPARAM>(text.data()));
            text.resize(len);
            RECT r = d.rcItem; r.left += 6;
            SetBkMode(d.hDC, TRANSPARENT); SetTextColor(d.hDC, fg);
            DrawTextW(d.hDC, text.c_str(), -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }
    }
    if (dark && (d.itemState & ODS_FOCUS)) DrawFocusRect(d.hDC, &d.rcItem);
    return true;
}

inline INT_PTR CALLBACK about(HWND h, UINT m, WPARAM w, LPARAM) {
    static HFONT aboutTitleFont = nullptr;
    if (m == WM_INITDIALOG) {
        apply(h);
        auto logo = reinterpret_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, 64, 64, LR_DEFAULTCOLOR | LR_SHARED));
        if (logo) SendDlgItemMessageW(h, 854, STM_SETICON, reinterpret_cast<WPARAM>(logo), 0);
        if (aboutTitleFont) { DeleteObject(aboutTitleFont); aboutTitleFont = nullptr; }
        LOGFONTW lf{};
        if (GetObjectW(reinterpret_cast<HFONT>(SendDlgItemMessageW(h, 850, WM_GETFONT, 0, 0)), sizeof(lf), &lf)) {
            lf.lfWeight = FW_BOLD;
            lf.lfHeight = lf.lfHeight * 3 / 2;
            aboutTitleFont = CreateFontIndirectW(&lf);
            if (aboutTitleFont) SendDlgItemMessageW(h, 850, WM_SETFONT, reinterpret_cast<WPARAM>(aboutTitleFont), TRUE);
        }
        oc::localizeControl(h, 852);
        oc::localizeControl(h, 853);
        return TRUE;
    }
    if (m == WM_DESTROY) {
        if (aboutTitleFont) { DeleteObject(aboutTitleFont); aboutTitleFont = nullptr; }
        return FALSE;
    }
    if (m == WM_CTLCOLORDLG || m == WM_CTLCOLORSTATIC || m == WM_CTLCOLORBTN) return color(m, w);
    if (m == WM_COMMAND && (LOWORD(w) == IDOK || LOWORD(w) == IDCANCEL)) { EndDialog(h, 0); return TRUE; }
    return FALSE;
}
}
