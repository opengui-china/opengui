#include <og/platform/native_window.hpp>

#ifndef _WIN32
#error "This file must only be compiled on Windows"
#endif

#include <windows.h>

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <string>
#include <vector>

namespace og::platform {
namespace {

constexpr wchar_t kClassName[] = L"og.NativeWindow";

std::wstring toWide(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return {};
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

// og::Image is RGBA; a 32bpp Windows DIB is BGRA.
void rgbaToBgra(const std::uint8_t* rgba, std::vector<std::uint8_t>& bgra, int w, int h) {
    const std::size_t count = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
    bgra.resize(count * 4);
    for (std::size_t i = 0; i < count; ++i) {
        bgra[i * 4 + 0] = rgba[i * 4 + 2];
        bgra[i * 4 + 1] = rgba[i * 4 + 1];
        bgra[i * 4 + 2] = rgba[i * 4 + 0];
        bgra[i * 4 + 3] = rgba[i * 4 + 3];
    }
}

Point mousePos(LPARAM lp) {
    return Point{
        static_cast<float>(static_cast<std::int16_t>(lp & 0xFFFF)),
        static_cast<float>(static_cast<std::int16_t>((lp >> 16) & 0xFFFF))};
}

Key mapVk(WPARAM vk) {
    switch (vk) {
        case VK_BACK: return Key::Backspace;
        case VK_TAB: return Key::Tab;
        case VK_RETURN: return Key::Enter;
        case VK_ESCAPE: return Key::Escape;
        case VK_HOME: return Key::Home;
        case VK_END: return Key::End;
        case VK_LEFT: return Key::Left;
        case VK_UP: return Key::Up;
        case VK_RIGHT: return Key::Right;
        case VK_DOWN: return Key::Down;
        case VK_DELETE: return Key::Delete;
        default: return Key::None;
    }
}

class NativeWindowWin32 final : public NativeWindow {
public:
    ~NativeWindowWin32() override {
        if (hwnd_) DestroyWindow(hwnd_);
    }

    void create(const std::string& title, Size size) override {
        registerClass();

        RECT rc{0, 0, static_cast<LONG>(std::max(1.0f, size.width)),
                static_cast<LONG>(std::max(1.0f, size.height))};
        AdjustWindowRectEx(&rc, WS_OVERLAPPEDWINDOW, FALSE, 0);

        const std::wstring wtitle = toWide(title);
        hwnd_ = CreateWindowExW(0, kClassName, wtitle.c_str(), WS_OVERLAPPEDWINDOW,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left,
                                rc.bottom - rc.top, nullptr, nullptr,
                                GetModuleHandleW(nullptr), this);
        assert(hwnd_ != nullptr);
    }

    void show() override {
        if (hwnd_) ShowWindow(hwnd_, SW_SHOW);
    }

    void hide() override {
        if (hwnd_) ShowWindow(hwnd_, SW_HIDE);
    }

    void destroy() override {
        if (hwnd_) {
            DestroyWindow(hwnd_);
            hwnd_ = nullptr;
        }
    }

    void setTitle(const std::string& title) override {
        if (hwnd_) SetWindowTextW(hwnd_, toWide(title).c_str());
    }

    void present(const Image& frame) override {
        if (!hwnd_) return;
        const int w = frame.width();
        const int h = frame.height();
        if (w <= 0 || h <= 0) return;

        rgbaToBgra(frame.data(), bgra_, w, h);

        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = w;
        bmi.bmiHeader.biHeight = -h; // top-down
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        HDC hdc = GetDC(hwnd_);
        if (!hdc) return;
        RECT rc{};
        GetClientRect(hwnd_, &rc);
        const int cw = rc.right - rc.left;
        const int ch = rc.bottom - rc.top;
        SetStretchBltMode(hdc, COLORONCOLOR);
        StretchDIBits(hdc, 0, 0, cw, ch, 0, 0, w, h, bgra_.data(), &bmi,
                      DIB_RGB_COLORS, SRCCOPY);
        ReleaseDC(hwnd_, hdc);
    }

private:
    static void registerClass() {
        static const bool registered = [] {
            WNDCLASSEXW wc{};
            wc.cbSize = sizeof(wc);
            wc.lpfnWndProc = &NativeWindowWin32::wndProc;
            wc.hInstance = GetModuleHandleW(nullptr);
            wc.hCursor = LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_ARROW));
            wc.hbrBackground = nullptr; // full-frame blit, no erase needed
            wc.lpszClassName = kClassName;
            RegisterClassExW(&wc);
            return true;
        }();
        (void)registered;
    }

    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        if (msg == WM_NCCREATE) {
            auto* self = static_cast<NativeWindowWin32*>(
                reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
            self->hwnd_ = hwnd;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            return DefWindowProcW(hwnd, msg, wp, lp);
        }
        auto* self = reinterpret_cast<NativeWindowWin32*>(
            GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (!self) return DefWindowProcW(hwnd, msg, wp, lp);
        return self->handle(msg, wp, lp);
    }

    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            BeginPaint(hwnd_, &ps);
            if (delegate_) delegate_->onPaint();
            EndPaint(hwnd_, &ps);
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;

        case WM_SIZE: {
            const int w = LOWORD(lp);
            const int h = HIWORD(lp);
            if (delegate_ && w > 0 && h > 0) {
                delegate_->onResize({static_cast<float>(w), static_cast<float>(h)});
            }
            return 0;
        }

        case WM_CLOSE:
            if (delegate_) delegate_->onClose();
            else DestroyWindow(hwnd_);
            return 0;

        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        case WM_MBUTTONDOWN:
        case WM_MBUTTONUP: {
            if (!delegate_) return 0;
            const bool down = (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN ||
                               msg == WM_MBUTTONDOWN);
            MouseButton button = MouseButton::Left;
            if (msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP) button = MouseButton::Right;
            else if (msg == WM_MBUTTONDOWN || msg == WM_MBUTTONUP) button = MouseButton::Middle;
            const Event::Type type = down ? Event::Type::MousePress : Event::Type::MouseRelease;
            MouseEvent e(type, mousePos(lp), button);
            delegate_->onMouse(e);
            return 0;
        }

        case WM_MOUSEMOVE: {
            if (!delegate_) return 0;
            MouseEvent e(Event::Type::MouseMove, mousePos(lp), MouseButton::None);
            delegate_->onMouse(e);
            return 0;
        }

        case WM_KEYDOWN:
        case WM_KEYUP: {
            if (!delegate_) return 0;
            const Event::Type type = (msg == WM_KEYDOWN) ? Event::Type::KeyPress
                                                         : Event::Type::KeyRelease;
            KeyEvent e(type, mapVk(wp));
            delegate_->onKey(e);
            return 0;
        }

        case WM_CHAR: {
            if (!delegate_) return 0;
            // Printable ASCII only for now (matches the Latin-only bitmap font).
            const wchar_t wc = static_cast<wchar_t>(wp);
            if (wc >= 0x20 && wc <= 0x7E) {
                KeyEvent e(Event::Type::KeyPress, Key::None,
                           std::string(1, static_cast<char>(wc)));
                delegate_->onKey(e);
            }
            return 0;
        }

        default:
            return DefWindowProcW(hwnd_, msg, wp, lp);
        }
    }

    HWND hwnd_ = nullptr;
    std::vector<std::uint8_t> bgra_;
};

} // namespace

std::unique_ptr<NativeWindow> NativeWindow::create() {
    return std::make_unique<NativeWindowWin32>();
}

bool NativeWindow::supported() {
    return true;
}

void NativeWindow::pumpAll() {
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

} // namespace og::platform
