#pragma once
#include "IUdcModule.h"
#include "ILuauHost.h"

#include <functional>
#include <thread>

namespace Noctua::Udc {

// Runs work on the main thread, after the work posted before it.
void postToMainThread(std::function<void()> work);

using ILuauHost = Luwow::Engine::ILuauHost;
using RunMode = Luwow::Engine::RunMode;

class UdcModule : public IUdcModule {
public:
    UdcModule();
    ~UdcModule();

    const char* getModuleName() const override;
    const char* getModuleAlias() const override;
    const LuauExport* getExports() const override;
    ILuauModule* initialize(ILuauHost* host) override;
    IWindow* createWindow(const WindowDescriptor& descriptor) override;
    
    RunMode getRunMode() const override;
    ILuauHost* getHost() const { return host; }
    
    // Windows belong to the thread that created them, so the API is limited to the main thread
    bool isMainThread() const { return std::this_thread::get_id() == mainThread; }
    // Runs the window message loop on the main thread until the windows are closed
    void run() override;
private:
    void setHost(ILuauHost* host);
    ILuauHost* host;
    std::thread::id mainThread;
    bool createdWindow = false;
};

} // namespace Noctua::Udc
