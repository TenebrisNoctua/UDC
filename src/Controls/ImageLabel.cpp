#include "ImageLabel.h"

namespace Noctua::Udc {
    void ImageLabel::RegisterClass(lua_State* L) {
        RegisterGuiObject<ImageLabel>(L, {}, ImageObject::properties<ImageLabel>());
    }
} // namespace Noctua::Udc
