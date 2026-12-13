#pragma once

#include "IUdcModule.h"
#include <functional>
#include <memory>
#include <vector>
#include <windows.h>
#include <unordered_map>

namespace Noctua::Udc {

class GdiSurface;

class Window : public IWindow {
public:
    Window(const WindowDescriptor& descriptor, Luwow::Engine::ILuauHost* host);
    ~Window();
    virtual void show() override;
    void hide() override;
    void destroy() override;
    void focus() override;
    void center() override;

    bool isVisible() const override;
    std::string getTitle() const override { return title; }
    void setTitle(const std::string& title) override;
    IWindow* getOwner() const override { return owner; }
    void setOwner(IWindow* owner) override;
    bool isModal() const override { return modal; }
    void setModal(bool modal) override;
    bool isEnabled() const override;
    void setEnabled(bool enabled) override;
    bool isTopMost() const override { return topMost; }
    void setTopMost(bool topMost) override;
    void getClientSize(int& width, int& height) const override;
    void setClientSize(int width, int height) override;

    // the user asked to close it
    void closeRequested();
    // the native window is gone
    void destroyed();
    // Whether a window is open
    static bool anyOpen();
    ControlView* getControlView(Luwow::Engine::ILuauHost* luauHost) override;
    void dispose() override;

    // Handles the window messages drawn controls need, returns false to leave a message to the default handling
    bool handleControlMessage(UINT message, WPARAM wParam, LPARAM lParam, LRESULT& result);

    // Accessors
    WindowDescriptor getDescriptor() const { return descriptor; };
    HWND getHWND() const { return hWnd; };

private:
    int wheelRemainderX = 0;
    int wheelRemainderY = 0;
    // Runs work on the window's thread
    void dispatch(std::function<void()> work);
    // A shown modal window's owner takes input again, and the focus when this one had it
    void releaseOwner();

    bool open = false;
    void setOpen(bool value);

    std::string title;
    Window* owner = nullptr;
    bool modal = false;
    bool topMost = false;

    WindowDescriptor descriptor;
    HWND hWnd;

    std::unique_ptr<GdiSurface> surface;
    std::unique_ptr<ControlView> controlView;
    bool trackingMouse = false;
    wchar_t pendingSurrogate = 0;

    UINT dpi = 96;

    // The descriptor's icon, at the title bar's and the taskbar's sizes, from the package or else the disk
    HICON smallIcon = nullptr;
    HICON bigIcon = nullptr;
    void loadIcons(Luwow::Engine::ILuauHost* host);
};

} // namespace Noctua::Udc
