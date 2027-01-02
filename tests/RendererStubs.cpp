// Test DLL only. Every caller still crosses the same C++ DLL boundary.
#include "RendererStubs.h"
#include "silica/Renderer.h"

namespace silica {

using Render = MinecraftUIRenderContext&;
using Kind = MinecraftUIRenderContext::Kind;

Font* ResolveFont(Render, std::string_view) { return nullptr; }
float TextWidth(Render, std::string_view, float, std::string_view) { return 0.f; }
void FillRect(Render ctx, float x, float y, float w, float h, Color color) {
    ctx.draws.push_back({Kind::Fill, x, y, w, h, color});
}
void DrawFrame(Render ctx, float x, float y, float w, float h, Color color, float) {
    ctx.draws.push_back({Kind::Frame, x, y, w, h, color});
}
void FillRoundRect(Render ctx, float x, float y, float w, float h, float r, Color color) {
    ctx.draws.push_back({Kind::Fill, x, y, w, h, color, r});
}
void DrawRoundFrame(Render ctx, float x, float y, float w, float h, float r, Color color, float) {
    ctx.draws.push_back({Kind::Frame, x, y, w, h, color, r});
}
void FillGradientRect(Render, float, float, float, float, Color, Color, bool) {}
void FillRoundGradientRect(Render, float, float, float, float, float, Color, Color, bool) {}
void FillLinearGradient(Render, float, float, float, float, GradientSpec const&) {}
void FillRoundLinearGradient(Render ctx, float x, float y, float w, float h, float r, GradientSpec const& spec) {
    ctx.draws.push_back({Kind::Gradient, x, y, w, h, spec.from, r});
}
void DrawShadow(Render, float, float, float, float, float, ShadowSpec const&, float) {}
bool DrawNineSlice(Render, std::string_view, float, float, float, float, NineSliceSpec const&, Color, float) {
    return false;
}
void DrawText(Render, float, float, float, std::string_view, Color, float, ::ui::TextAlignment, std::string_view) {}
void FlushText(Render) {}
void FlushDraws(Render) {}
bool RectVisibleInClip(float, float, float, float) { return true; }
bool ClipIsEmpty() { return false; }
void PushClip(Render ctx, float x, float y, float w, float h) {
    ctx.draws.push_back({Kind::PushClip, x, y, w, h, {}});
}
void PopClip(Render ctx) { ctx.draws.push_back({Kind::PopClip}); }
bool DrawTexture(Render, std::string_view, float, float, float, float, Color, float) { return false; }

} // namespace silica
