#include <og/theme/theme.hpp>
#include <optional>
#include <string>
#include <utility>

namespace og {
namespace {

// Builds a Style from only the fields we care about, avoiding partial
// aggregate initialization (which triggers -Wmissing-field-initializers).
Style styleWith(std::optional<Color> bg = std::nullopt,
                std::optional<Color> fg = std::nullopt,
                std::optional<Color> border = std::nullopt,
                std::optional<float> borderWidth = std::nullopt,
                std::optional<float> fontSize = std::nullopt) {
    Style s;
    s.backgroundColor = std::move(bg);
    s.textColor = std::move(fg);
    s.borderColor = std::move(border);
    s.borderWidth = borderWidth;
    s.fontSize = fontSize;
    return s;
}

} // namespace

Theme Theme::light() {
    Theme t;
    t.background = Color::white();
    t.stylesheet.addRule("Button",
        styleWith(Color{0xE0, 0xE0, 0xE0}, Color::black(), Color{0x70, 0x70, 0x70},
                  1.0f, 12.0f));
    t.stylesheet.addRule("Button:pressed", styleWith(Color{0xBB, 0xBB, 0xBB}));
    t.stylesheet.addRule("Button:disabled", styleWith(std::nullopt, Color{0x90, 0x90, 0x90}));
    t.stylesheet.addRule("Label", styleWith(std::nullopt, Color::black(), std::nullopt,
                                            std::nullopt, 12.0f));
    t.stylesheet.addRule("LineEdit",
        styleWith(Color::white(), Color::black(), Color{0x90, 0x90, 0x90}, 1.0f, 12.0f));
    t.stylesheet.addRule("LineEdit:focus",
        styleWith(std::nullopt, std::nullopt, Color{0x3B, 0x82, 0xF6}));

    const Style view = styleWith(Color::white(), Color::black(),
                                 Color{0x90, 0x90, 0x90}, 1.0f, 12.0f);
    const Style viewFocus = styleWith(std::nullopt, std::nullopt,
                                      Color{0x3B, 0x82, 0xF6});
    for (const char* name : {"ListView", "TableView", "TreeView", "Menu"}) {
        t.stylesheet.addRule(name, view);
        t.stylesheet.addRule(std::string(name) + ":focus", viewFocus);
    }
    t.stylesheet.addRule("MenuBar",
        styleWith(Color{0xF0, 0xF0, 0xF0}, Color::black(), Color{0xA0, 0xA0, 0xA0},
                  1.0f, 12.0f));
    t.stylesheet.addRule("ToolBar",
        styleWith(Color{0xF0, 0xF0, 0xF0}, Color::black(), Color{0xA0, 0xA0, 0xA0},
                  1.0f, 12.0f));
    return t;
}

Theme Theme::dark() {
    Theme t;
    t.background = Color{0x1E, 0x1E, 0x1E};
    t.stylesheet.addRule("Button",
        styleWith(Color{0x3A, 0x3A, 0x3A}, Color{0xE0, 0xE0, 0xE0},
                  Color{0x80, 0x80, 0x80}, 1.0f, 12.0f));
    t.stylesheet.addRule("Button:pressed", styleWith(Color{0x2A, 0x2A, 0x2A}));
    t.stylesheet.addRule("Button:disabled", styleWith(std::nullopt, Color{0x70, 0x70, 0x70}));
    t.stylesheet.addRule("Label", styleWith(std::nullopt, Color{0xE0, 0xE0, 0xE0}, std::nullopt,
                                            std::nullopt, 12.0f));
    t.stylesheet.addRule("LineEdit",
        styleWith(Color{0x2A, 0x2A, 0x2A}, Color{0xE0, 0xE0, 0xE0}, Color{0x70, 0x70, 0x70},
                  1.0f, 12.0f));
    t.stylesheet.addRule("LineEdit:focus",
        styleWith(std::nullopt, std::nullopt, Color{0x4A, 0x90, 0xD9}));

    const Style view = styleWith(Color{0x2A, 0x2A, 0x2A}, Color{0xE0, 0xE0, 0xE0},
                                 Color{0x70, 0x70, 0x70}, 1.0f, 12.0f);
    const Style viewFocus = styleWith(std::nullopt, std::nullopt,
                                      Color{0x4A, 0x90, 0xD9});
    for (const char* name : {"ListView", "TableView", "TreeView", "Menu"}) {
        t.stylesheet.addRule(name, view);
        t.stylesheet.addRule(std::string(name) + ":focus", viewFocus);
    }
    t.stylesheet.addRule("MenuBar",
        styleWith(Color{0x2A, 0x2A, 0x2A}, Color{0xE0, 0xE0, 0xE0}, Color{0x70, 0x70, 0x70},
                  1.0f, 12.0f));
    t.stylesheet.addRule("ToolBar",
        styleWith(Color{0x2A, 0x2A, 0x2A}, Color{0xE0, 0xE0, 0xE0}, Color{0x70, 0x70, 0x70},
                  1.0f, 12.0f));
    return t;
}

} // namespace og
