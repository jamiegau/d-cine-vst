#include "Editor.h"
#include <windows.h>
extern HINSTANCE ghInst;
namespace dcine {
struct WindowsCanvas : Canvas {
    HDC dc;
    explicit WindowsCanvas(HDC d) : dc(d) { SetBkMode(dc, TRANSPARENT); }
    COLORREF color(int v) { return RGB(v >> 16, v >> 8, v); }
    void box(int x, int y, int w, int h, int v) override {
        RECT rect{x, y, x + w, y + h};
        SetDCBrushColor(dc, color(v));
        FillRect(dc, &rect, (HBRUSH)GetStockObject(DC_BRUSH));
    }
    void trace(int x, int width, const int *ys, int count, int v) override {
        std::array<POINT, History::capacity> points;
        for (int i = 0; i < count; ++i)
            points[i] = {x + width * i / (count - 1), ys[i]};
        HPEN pen = CreatePen(PS_SOLID, 2, color(v));
        auto previous = SelectObject(dc, pen);
        Polyline(dc, points.data(), count);
        SelectObject(dc, previous);
        DeleteObject(pen);
    }
    void text(int x, int y, int size, int v, const char *str, bool bold) override {
        HFONT font = CreateFontA(-size, 0, 0, 0, bold ? 600 : 400, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
        auto old = SelectObject(dc, font);
        SetTextColor(dc, color(v));
        TextOutA(dc, x, y, str, int(std::strlen(str)));
        SelectObject(dc, old);
        DeleteObject(font);
    }
};
class WinEditor final : public Editor {
    HWND window = nullptr;
#ifdef DCineUpmix
    HWND field = nullptr;
    void beginName(const char *name) override {
        field = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", name, WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                                72, 232, 496, 30, window, nullptr, ghInst, nullptr);
        SendMessageW(field, EM_SETLIMITTEXT, 28, 0);
        SetFocus(field);
        SendMessageW(field, EM_SETSEL, 0, -1);
    }
    std::string readName() override {
        char buf[128]{};
        GetWindowTextA(field, buf, sizeof(buf));
        return buf;
    }
    void endName() override {
        DestroyWindow(field);
        field = nullptr;
    }
#endif
    static LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM w, LPARAM l) {
        auto *e = reinterpret_cast<WinEditor *>(GetWindowLongPtrW(h, GWLP_USERDATA));
        if (e)
            switch (msg) {
            case WM_TIMER:
                InvalidateRect(h, nullptr, FALSE);
                return 0;
            case WM_LBUTTONDOWN:
                SetCapture(h);
                e->down(short(LOWORD(l)), short(HIWORD(l)));
                return 0;
            case WM_MOUSEMOVE:
                if (w & MK_LBUTTON)
                    e->move(short(LOWORD(l)));
                return 0;
            case WM_LBUTTONUP:
                ReleaseCapture();
                e->up();
                return 0;
            case WM_CAPTURECHANGED:
                e->up();
                return 0;
            case WM_PAINT: {
                PAINTSTRUCT ps;
                HDC out = BeginPaint(h, &ps), mem = CreateCompatibleDC(out);
                auto bitmap = CreateCompatibleBitmap(out, W, H);
                auto old = SelectObject(mem, bitmap);
                WindowsCanvas g(mem);
                e->paint(g);
                BitBlt(out, 0, 0, W, H, mem, 0, 0, SRCCOPY);
                SelectObject(mem, old);
                DeleteObject(bitmap);
                DeleteDC(mem);
                EndPaint(h, &ps);
                return 0;
            }
            case WM_NCDESTROY:
                e->window = nullptr;
                break;
            }
        return DefWindowProcW(h, msg, w, l);
    }

  public:
    using Editor::Editor;
    ~WinEditor() override {
        if (window)
            DestroyWindow(window);
    }
    tresult PLUGIN_API isPlatformTypeSupported(FIDString type) override {
        return type && !std::strcmp(type, kPlatformTypeHWND) ? kResultTrue : kResultFalse;
    }
    tresult PLUGIN_API attached(void *parent, FIDString type) override {
        if (!parent || window || isPlatformTypeSupported(type) != kResultTrue)
            return kResultFalse;
        WNDCLASSW wc{};
        wc.lpfnWndProc = proc;
        wc.hInstance = ghInst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
#ifdef DCineUpmix
        wc.lpszClassName = L"DCineUpmixEditor";
#else
        wc.lpszClassName = L"DCineLeqEditor";
#endif
        RegisterClassW(&wc);
        window = CreateWindowExW(0, wc.lpszClassName, L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0,
                                 W, H, HWND(parent), nullptr, ghInst, nullptr);
        if (!window)
            return kResultFalse;
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        SetTimer(window, 1, 42, nullptr);
        return Editor::attached(parent, type);
    }
    tresult PLUGIN_API removed() override {
        up();
        if (window)
            DestroyWindow(window);
        return Editor::removed();
    }
};
IPlugView *makeEditor(EditController *c, Display &d) {
    return new WinEditor(c, d);
}
} // namespace dcine
