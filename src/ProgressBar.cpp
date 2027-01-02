#include "silica/ProgressBar.h"

#include "silica/Property.h"
#include "silica/Renderer.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace silica {

SilicaProgressBar::SilicaProgressBar() {
    height           = 8.f;
    style.background = Color{.22f, .23f, .25f, 1.f};
}

void SilicaProgressBar::SetValue(float next) { value = next; }

float SilicaProgressBar::Fraction() const {
    if (max <= min || !std::isfinite(min) || !std::isfinite(max) || !std::isfinite(value)) return 0.f;
    // Subtract in double so a range spanning both float extremes stays finite.
    double const ratio = (static_cast<double>(value) - min) / (static_cast<double>(max) - min);
    return static_cast<float>(std::clamp(ratio, 0., 1.));
}

bool SilicaProgressBar::ApplyProperty(std::string_view key, std::string_view text) {
    std::string const k = property::ToLower(property::Trim(key));
    if (k == "min" || k == "max" || k == "value") {
        auto const number = property::ParseNumber(text);
        if (!number) return false;
        if (k == "min") min = *number;
        else if (k == "max") max = *number;
        else SetValue(*number);
        return true;
    }
    if (k == "direction" || k == "orientation") {
        std::string const dir = property::ToLower(property::Trim(text));
        if (dir == "right" || dir == "horizontal") direction = Direction::Right;
        else if (dir == "left") direction = Direction::Left;
        else if (dir == "up" || dir == "vertical") direction = Direction::Up;
        else if (dir == "down") direction = Direction::Down;
        else return false;
        return true;
    }
    if (k == "track-color" || k == "trackcolor") return SilicaWidget::ApplyProperty("background", text);
    if (k == "fill" || k == "fill-color" || k == "fillcolor" || k == "accent") {
        if (auto color = property::ParseColor(text)) {
            fillColor = *color;
            fillGradient.reset();
            return true;
        }
        if (auto gradient = ParseGradient(text)) {
            fillGradient = std::move(gradient);
            return true;
        }
        return false;
    }
    return SilicaWidget::ApplyProperty(key, text);
}

void SilicaProgressBar::Render(MinecraftUIRenderContext& context) {
    if (!visible || width <= 0.f || height <= 0.f) return;
    float const alpha = PaintAlpha();
    PaintBackground(context, alpha);

    float const fraction = Fraction();
    float const inset    = std::max(0.f, style.borderWidth) + std::max(0.f, padding);
    float const w        = width - 2.f * inset;
    float const h        = height - 2.f * inset;
    if (fraction > 0.f && w > 0.f && h > 0.f) {
        bool const  horizontal = direction == Direction::Right || direction == Direction::Left;
        float const fillW      = horizontal ? w * fraction : w;
        float const fillH      = horizontal ? h : h * fraction;
        float const fillX      = x + inset + (direction == Direction::Left ? w - fillW : 0.f);
        float const fillY      = y + inset + (direction == Direction::Up ? h - fillH : 0.f);
        float const radius     = std::max(0.f, style.radius - inset);

        // Reveal a fixed gradient and keep even a tiny fill inside the rounded
        // track. Plain rectangular fills need neither a clip nor a batch flush.
        if (fillGradient || radius > 0.f) {
            if (fraction < 1.f) PushClip(context, fillX, fillY, fillW, fillH);
            if (fillGradient) {
                FillRoundLinearGradient(context, x + inset, y + inset, w, h, radius, fillGradient->WithAlpha(alpha));
            } else {
                FillRoundRect(context, x + inset, y + inset, w, h, radius, fillColor.ScaleAlpha(alpha));
            }
            if (fraction < 1.f) PopClip(context);
        } else {
            FillRect(context, fillX, fillY, fillW, fillH, fillColor.ScaleAlpha(alpha));
        }
    }
    PaintBorder(context, alpha);
}

} // namespace silica
