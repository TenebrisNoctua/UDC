#include "View.h"

namespace Noctua::Udc {
    void View::RegisterClass(lua_State* L) {
        RegisterGuiObject<View>(L, {}, ControlObject::properties<View>());
    }
} // namespace Noctua::Udc
