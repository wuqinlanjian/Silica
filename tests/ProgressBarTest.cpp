#include "RendererStubs.h"
#include "silica/Silica.h"

#include <cstdio>
#include <limits>

using namespace silica;

namespace {

using Kind = MinecraftUIRenderContext::Kind;
int failures = 0;

void check(bool ok, char const* message) {
    if (ok) return;
    std::fprintf(stderr, "FAIL: %s\n", message);
    ++failures;
}

void testBindings() {
    DataStore::Set("ready", true);
    DataStore::Set("done", 35);
    DataStore::Set("total", 110);
    auto result = UICompiler::CompileDetailed(R"(
        Style Track { track-color: #123456; border-radius: 3; }
        Style Meter extends Track { fill-color: #FFFF00; }
        ProgressBar {
            class: Meter; min: 10; max: @total;
            value: @ready ? @done : 10;
            fill-color: @done >= @total ? "#0F0" : "#00F";
        }
    )");
    auto bar = std::dynamic_pointer_cast<SilicaProgressBar>(result.root);
    check(bar && result.diagnostics.empty(), "native ProgressBar compiles without diagnostics");
    if (!bar) return;
    auto alias = std::dynamic_pointer_cast<SilicaProgressBar>(WidgetFactory::Create("Progress"));
    check(WidgetFactory::Has("progressbar") && alias, "built-in name and alias are available in the context");
    check(bar->Fraction() == .25f && bar->style.radius == 3.f && bar->style.background.r == 0x12 / 255.f
          && bar->fillColor.b == 1.f, "range, inherited track and inline fill binding");
    DataStore::Set("done", 160);
    check(bar->Fraction() == 1.f && bar->fillColor.g == 1.f, "out-of-range data fills but does not overflow");
    DataStore::Set("total", 310);
    check(bar->Fraction() == .5f, "changing the range recovers the original input");
    DataStore::Set("ready", false);
    check(bar->Fraction() == 0.f, "conditional binding can reset the bar");
    check(!bar->Focusable() && !bar->OnMouseDown(5, 5) && !bar->OnKeyDown(39) && !bar->OnActivate(),
          "progress does not handle slider input");
    auto direct = UICompiler::Compile("ProgressBar { value: @done; }");
    auto bound = std::dynamic_pointer_cast<SilicaProgressBar>(direct);
    if (bound) bound->SetValue(2.f);
    check(bound && bound->value == 2.f && DataStore::Get("done").ToNumber() == 160., "SetValue never writes back");
    DataStore::Set("done", 50);
    check(bound && bound->Fraction() == .5f, "a later store update still reaches the bar");

    auto styled = UICompiler::CompileDetailed(R"(
        ProgressBar {
            track-color: linear-gradient(to right, #000, #333);
            fill-color: linear-gradient(to right, #F00, #0F0);
            value: 50; width: 100;
        }
    )");
    auto gradient = std::dynamic_pointer_cast<SilicaProgressBar>(styled.root);
    check(gradient && styled.diagnostics.empty() && gradient->style.gradient && gradient->fillGradient
          && gradient->fillGradient->horizontal, "the document accepts separate track and fill gradients");
}

void testRange() {
    SilicaProgressBar bar;
    check(bar.Fraction() == 0.f && bar.height > 0.f && bar.min == 0.f && bar.max == 100.f, "default empty meter");
    bar.SetValue(-12.f);
    check(bar.Fraction() == 0.f, "negative input clamps at the lower bound");
    bar.min = -22.f;
    bar.max = -2.f;
    check(bar.Fraction() == .5f, "negative ranges work");
    bar.max = bar.min;
    check(bar.Fraction() == 0.f, "empty range is empty");
    bar.max -= 1.f;
    check(bar.Fraction() == 0.f, "reversed range is empty");
    bar.max = std::numeric_limits<float>::max();
    bar.min = -bar.max;
    bar.SetValue(0.f);
    check(bar.Fraction() == .5f, "extreme finite bounds do not overflow");
    check(!bar.ApplyProperty("value", "nan") && !bar.ApplyProperty("max", "bad")
          && !bar.ApplyProperty("direction", "diagonal") && !bar.ApplyProperty("fill-color", "#zzz")
          && !bar.ApplyProperty("track-color", "bogus") && !bar.ApplyProperty("knob-size", "4")
          && bar.Fraction() == .5f, "invalid properties leave the meter intact");
    bar.SetValue(std::numeric_limits<float>::infinity());
    check(bar.Fraction() == 0.f, "non-finite SDK input never reaches the renderer");
}

void testPaint() {
    MinecraftUIRenderContext ctx;
    auto& draws = ctx.draws;
    SilicaProgressBar bar;
    bar.x = 10.f;
    bar.y = 20.f;
    bar.width = 104.f;
    bar.height = 24.f;
    bar.padding = 1.f;
    bar.ApplyProperty("border", "1 solid white");
    bar.ApplyProperty("opacity", "0.5");
    bar.ApplyProperty("disabled-opacity", "0.5");
    bar.disabled = true;
    bar.Render(ctx);
    check(draws.size() == 2 && draws[0].kind == Kind::Fill && draws[1].kind == Kind::Frame,
          "zero paints only the track and border");
    bar.SetValue(25.f);
    auto expectFill = [&](char const* dir, float x, float y, float w, float h) {
        draws.clear();
        check(bar.ApplyProperty("direction", dir), "valid direction");
        bar.Render(ctx);
        check(draws.size() == 3 && draws[1].kind == Kind::Fill && draws[1].x == x && draws[1].y == y
              && draws[1].width == w && draws[1].height == h && draws[1].color.a == .25f
              && draws[0].color.a == .25f && draws[2].kind == Kind::Frame, dir);
    };
    expectFill("right", 12, 22, 25, 20);
    expectFill("left", 87, 22, 25, 20);
    expectFill("up", 12, 37, 100, 5);
    expectFill("down", 12, 22, 100, 5);

    draws.clear();
    bar.ApplyProperty("radius", "5");
    bar.ApplyProperty("fill-color", "linear-gradient(to right, #F00, #0F0)");
    bar.Render(ctx);
    check(draws.size() == 5 && draws[1].kind == Kind::PushClip && draws[1].height == 5.f
          && draws[2].kind == Kind::Gradient && draws[2].radius == 3.f && draws[2].color.a == .25f
          && draws[3].kind == Kind::PopClip && draws[4].kind == Kind::Frame,
          "rounded gradient reveals progress inside the border and restores the clip");
    draws.clear();
    bar.ApplyProperty("fill-color", "#0F0");
    bar.SetValue(120.f);
    bar.Render(ctx);
    check(draws.size() == 3 && draws[1].kind == Kind::Fill && draws[1].height == 20.f && draws[1].radius == 3.f,
          "a full solid fill replaces the gradient and needs no clip");
    draws.clear();
    bar.visible = false;
    bar.Render(ctx);
    check(draws.empty(), "hidden bar draws nothing");
}

} // namespace

int main() {
    testBindings();
    testRange();
    testPaint();
    return failures ? 1 : 0;
}
