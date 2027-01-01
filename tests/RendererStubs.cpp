// Test DLL only. Every caller still crosses the same C++ DLL boundary.
#include "silica/Renderer.h"

namespace silica {

using Render = MinecraftUIRenderContext&;

Font* ResolveFont(Render, std::string_view) { return nullptr; }
float TextWidth(Render, std::string_view, float, std::string_view) { return 0.f; }
void FillRect(Render, float, float, float, float, Color) {}
void DrawFrame(Render, float, float, float, float, Color, float) {}
void FillRoundRect(Render, float, float, float, float, float, Color) {}
void DrawRoundFrame(Render, float, float, float, float, float, Color, float) {}
void FillGradientRect(Render, float, float, float, float, Color, Color, bool) {}
void FillRoundGradientRect(Render, float, float, float, float, float, Color, Color, bool) {}
void FillLinearGradient(Render, float, float, float, float, GradientSpec const&) {}
void FillRoundLinearGradient(Render, float, float, float, float, float, GradientSpec const&) {}
void DrawShadow(Render, float, float, float, float, float, ShadowSpec const&, float) {}
bool DrawNineSlice(Render, std::string_view, float, float, float, float, NineSliceSpec const&, Color, float) {
    return false;
}
void DrawText(Render, float, float, float, std::string_view, Color, float, ::ui::TextAlignment, std::string_view) {}
void FlushText(Render) {}
void FlushDraws(Render) {}
bool RectVisibleInClip(float, float, float, float) { return true; }
bool ClipIsEmpty() { return false; }
void PushClip(Render, float, float, float, float) {}
void PopClip(Render) {}
bool DrawTexture(Render, std::string_view, float, float, float, float, Color, float) { return false; }

} // namespace silica
