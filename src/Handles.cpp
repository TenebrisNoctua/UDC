#include "Handles.h"
#include "Controls/ControlRegistry.h"
#include "Controls/ControlView.h"
#include "ILuauHost.h"
#include "lualib.h"

#include <cmath>
#include <cstdio>
#include <string>

namespace Noctua::Udc {

LuauWindow* LuauWindow::Create(lua_State* L, IWindow* window, ControlView* view, const std::string& name) {
    LuauWindow* object = Push(L, window, view);
    object->name = name;
    object->retain(L);
    view->owner = object;
    return object;
}

void LuauWindow::destroy(lua_State* L) {
    // Destroying it from a script doesn't fire OnClose
    window->onCloseRequested = nullptr;
    window->onClose = nullptr;
    window->onFocused = nullptr;
    for (int* ref : { &ownerRef, &onCloseRequestedRef, &onCloseRef, &onFocusedRef }) {
        if (*ref != LUA_NOREF) lua_unref(L, *ref);
        *ref = LUA_NOREF;
    }

    window->hide();
    view->destroyAll(L);
    view->owner = nullptr;
    releasePropertySignals(L);
    window->destroy();
    BaseObject::destroy(L);
    release(L);
}

LuauWindow::~LuauWindow() {
    window->onCloseRequested = nullptr;
    window->onClose = nullptr;
    window->onFocused = nullptr;
    window->dispose();
}

std::vector<BaseGuiObject*> LuauWindow::childObjects() const {
    const auto& children = view->root().children;
    return std::vector<BaseGuiObject*>(children.begin(), children.end());
}

int LuauWindow::show(lua_State* L) {
    window->show();
    return 0;
}

int LuauWindow::hide(lua_State* L) {
    window->hide();
    return 0;
}

int LuauWindow::focus(lua_State* L) {
    window->focus();
    return 0;
}

int LuauWindow::center(lua_State* L) {
    window->center();
    return 0;
}

int LuauWindow::setClipboardText(lua_State* L) {
    size_t length = 0;
    const char* text = luaL_checklstring(L, 2, &length);
    view->surface->setClipboardText(std::string(text, length));
    return 0;
}

// The handler's thread is resumed by the scheduler, so it can yield; without one it runs right away
void LuauWindow::fire(int ref, const char* event) {
    if (ref == LUA_NOREF) return;
    Luwow::Engine::ILuauHost* host = view->luauHost;
    Luwow::Engine::StateLock lock(host);
    lua_State* L = host->getMainState();

    lua_State* thread = lua_newthread(L);
    lua_getref(L, ref);
    lua_xmove(L, thread, 1);

    Luwow::Engine::Message request;
    request.topic = Luwow::Engine::Topics::SchedulerResume;
    request.state = thread;
    request.result = 0;
    if (!host->request(request)) {
        int status = lua_resume(thread, L, 0);
        if (status != LUA_OK && status != LUA_YIELD) {
            const char* error = lua_tostring(thread, -1);
            fprintf(stderr, "[UDC] Error in %s handler: %s\n", event, error ? error : "unknown error");
        }
    }
    lua_pop(L, 1);
}

// A Window or nil, the owner is kept alive while it's referenced here
void LuauWindow::setOwnerObject(lua_State* L, int index) {
    IWindow* owner = nullptr;
    if (!lua_isnil(L, index)) {
        LuauWindow* object = Noctua::Objects::BaseObject::check<LuauWindow>(L, index, "Window");
        if (object == this) luaL_error(L, "a window can't own itself");
        owner = object->window;
    }
    if (ownerRef != LUA_NOREF) lua_unref(L, ownerRef);
    ownerRef = LUA_NOREF;
    if (owner) {
        lua_pushvalue(L, index);
        ownerRef = lua_ref(L, -1);
        lua_pop(L, 1);
    }
    window->setOwner(owner);
}

static int readFunction(lua_State* L, const char* name) {
    lua_getfield(L, 1, name);
    if (lua_isnil(L, -1)) {
        lua_pop(L, 1);
        return LUA_NOREF;
    }
    luaL_checktype(L, -1, LUA_TFUNCTION);
    int ref = lua_ref(L, -1);
    lua_pop(L, 1);
    return ref;
}

void LuauWindow::readDescriptor(lua_State* L, bool centered) {
    try {
        readFields(L, centered);
    } catch (...) {
        destroy(L);
        throw;
    }
}

void LuauWindow::readFields(lua_State* L, bool centered) {
    lua_getfield(L, 1, "Owner");
    int ownerIndex = lua_gettop(L);
    if (!lua_isnil(L, ownerIndex)) setOwnerObject(L, ownerIndex);
    lua_pop(L, 1);

    lua_getfield(L, 1, "Modal");
    if (!lua_isnil(L, -1)) {
        luaL_checktype(L, -1, LUA_TBOOLEAN);
        window->setModal(lua_toboolean(L, -1));
    }
    lua_pop(L, 1);

    lua_getfield(L, 1, "PreventClose");
    if (!lua_isnil(L, -1)) {
        luaL_checktype(L, -1, LUA_TBOOLEAN);
        window->preventClose = lua_toboolean(L, -1);
    }
    lua_pop(L, 1);

    onCloseRequestedRef = readFunction(L, "OnCloseRequested");
    onCloseRef = readFunction(L, "OnClose");
    window->onCloseRequested = [this] { fire(onCloseRequestedRef, "OnCloseRequested"); };
    window->onClose = [this] { fire(onCloseRef, "OnClose"); };
    onFocusedRef = readFunction(L, "OnFocused");
    window->onFocused = [this] { fire(onFocusedRef, "OnFocused"); };

    if (centered) window->center();
}

int LuauWindow::Luau::getTitle(lua_State* L, LuauWindow& object) {
    std::string title = object.window->getTitle();
    lua_pushlstring(L, title.data(), title.size());
    return 1;
}

int LuauWindow::Luau::setTitle(lua_State* L, LuauWindow& object) {
    object.window->setTitle(luaL_checkstring(L, 3));
    return 0;
}

int LuauWindow::Luau::getOwner(lua_State* L, LuauWindow& object) {
    if (object.ownerRef == LUA_NOREF) lua_pushnil(L);
    else lua_getref(L, object.ownerRef);
    return 1;
}

int LuauWindow::Luau::setOwner(lua_State* L, LuauWindow& object) {
    object.setOwnerObject(L, 3);
    return 0;
}

int LuauWindow::Luau::getModal(lua_State* L, LuauWindow& object) {
    lua_pushboolean(L, object.window->isModal());
    return 1;
}

int LuauWindow::Luau::setModal(lua_State* L, LuauWindow& object) {
    luaL_checktype(L, 3, LUA_TBOOLEAN);
    object.window->setModal(lua_toboolean(L, 3));
    return 0;
}

int LuauWindow::Luau::getEnabled(lua_State* L, LuauWindow& object) {
    lua_pushboolean(L, object.window->isEnabled());
    return 1;
}

int LuauWindow::Luau::setEnabled(lua_State* L, LuauWindow& object) {
    luaL_checktype(L, 3, LUA_TBOOLEAN);
    object.window->setEnabled(lua_toboolean(L, 3));
    return 0;
}

int LuauWindow::Luau::getTopMost(lua_State* L, LuauWindow& object) {
    lua_pushboolean(L, object.window->isTopMost());
    return 1;
}

int LuauWindow::Luau::setTopMost(lua_State* L, LuauWindow& object) {
    luaL_checktype(L, 3, LUA_TBOOLEAN);
    object.window->setTopMost(lua_toboolean(L, 3));
    return 0;
}

int LuauWindow::Luau::getPreventClose(lua_State* L, LuauWindow& object) {
    lua_pushboolean(L, object.window->preventClose);
    return 1;
}

int LuauWindow::Luau::setPreventClose(lua_State* L, LuauWindow& object) {
    luaL_checktype(L, 3, LUA_TBOOLEAN);
    object.window->preventClose = lua_toboolean(L, 3);
    return 0;
}

int LuauWindow::Luau::getClientSize(lua_State* L, LuauWindow& object) {
    int width = 0, height = 0;
    object.window->getClientSize(width, height);
    lua_pushvector(L, static_cast<float>(width), static_cast<float>(height), 0);
    return 1;
}

int LuauWindow::Luau::setClientSize(lua_State* L, LuauWindow& object) {
    const float* size = luaL_checkvector(L, 3);
    object.window->setClientSize(static_cast<int>(std::lround(size[0])), static_cast<int>(std::lround(size[1])));
    return 0;
}

int LuauWindow::Luau::getVisible(lua_State* L, LuauWindow& object) {
    lua_pushboolean(L, object.window->isVisible());
    return 1;
}

void LuauWindow::RegisterClass(lua_State* L) {
    RegisterGuiObject<LuauWindow>(L, {
        { "Show",  &LuauWindow::show },
        { "Hide", &LuauWindow::hide },
        { "Focus", &LuauWindow::focus },
        { "Center", &LuauWindow::center },
        { "SetClipboardText", &LuauWindow::setClipboardText }
    }, {
        { "Title", Bind<&Luau::getTitle>, Bind<&Luau::setTitle> },
        { "Owner", Bind<&Luau::getOwner>, Bind<&Luau::setOwner> },
        { "Modal", Bind<&Luau::getModal>, Bind<&Luau::setModal> },
        { "Enabled", Bind<&Luau::getEnabled>, Bind<&Luau::setEnabled> },
        { "TopMost", Bind<&Luau::getTopMost>, Bind<&Luau::setTopMost> },
        { "PreventClose", Bind<&Luau::getPreventClose>, Bind<&Luau::setPreventClose> },
        { "ClientSize", Bind<&Luau::getClientSize>, Bind<&Luau::setClientSize> },
        { "Visible", Bind<&Luau::getVisible> }
    });
}

void registerHandles(lua_State* L, Luwow::Engine::ILuauHost* host) {
    LuauWindow::RegisterClass(L);
    registerControlClasses(L, host);
}

} // namespace Noctua::Udc
