#pragma once
#include <og/render/color.hpp>
#include <optional>

namespace og {

// Concrete visual properties the current Painter abstraction can honor. Unset
// fields (nullopt) mean "not specified" so a cascade can fall through to a
// lower-priority rule or a widget default.
struct Style {
    std::optional<Color> backgroundColor;
    std::optional<Color> textColor;
    std::optional<Color> borderColor;
    std::optional<float> borderWidth;
    std::optional<float> fontSize;

    // Overwrite this style's set fields with `other`'s set fields.
    Style& merge(const Style& other) {
        if (other.backgroundColor) backgroundColor = other.backgroundColor;
        if (other.textColor) textColor = other.textColor;
        if (other.borderColor) borderColor = other.borderColor;
        if (other.borderWidth) borderWidth = other.borderWidth;
        if (other.fontSize) fontSize = other.fontSize;
        return *this;
    }
};

} // namespace og
