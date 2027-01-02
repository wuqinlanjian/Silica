#pragma once

#include "Api.h"
#include "Widget.h"

#include <optional>

namespace silica {

// Read-only meter. Unlike a Slider it never takes focus, handles a drag or
// writes back to the store. The normal box background is the empty track.
class SILICA_API SilicaProgressBar : public SilicaWidget {
public:
    enum class Direction { Right, Left, Up, Down };

    SilicaProgressBar();

    float     min       = 0.f;
    float     max       = 100.f;
    float     value     = 0.f;
    Direction direction = Direction::Right;
    Color     fillColor{.42f, .76f, .29f, 1.f};
    std::optional<GradientSpec> fillGradient;

    // Keep the input intact: a bound max may arrive after the value. Fraction
    // clamps only the displayed range and returns zero for an invalid range.
    void SetValue(float next);
    [[nodiscard]] float Fraction() const;

    void Render(MinecraftUIRenderContext& context) override;
    bool ApplyProperty(std::string_view key, std::string_view value) override;
};

} // namespace silica
