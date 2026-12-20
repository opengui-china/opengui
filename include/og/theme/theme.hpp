#pragma once
#include <og/render/color.hpp>
#include <og/style/stylesheet.hpp>

namespace og {

// A theme bundles a window background color with a stylesheet. It is attached
// to the Window tree (project rule 3: no global mutable state) and can be
// swapped at runtime for light/dark switching.
class Theme {
public:
    Color background = Color::white();
    StyleSheet stylesheet;

    static Theme light();
    static Theme dark();
};

} // namespace og
