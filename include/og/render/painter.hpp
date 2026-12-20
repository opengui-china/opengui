#pragma once
#include <og/render/color.hpp>
#include <og/render/geometry.hpp>
#include <string_view>

namespace og {

// Backend-replaceable 2D drawing interface (see plan §七 / risk R5).
// Implementations render into an Image, a GPU surface, or a native window.
// All coordinates are in the painter's current logical space (affected by
// translate()).
class Painter {
public:
    virtual ~Painter() = default;

    virtual void setFillColor(Color c) = 0;
    virtual void setStrokeColor(Color c) = 0;
    virtual void setStrokeWidth(float w) = 0;
    virtual void setFontSize(float px) = 0;

    virtual void fillRect(Rect r) = 0;
    virtual void drawRect(Rect r) = 0;
    virtual void fillEllipse(Rect r) = 0;
    virtual void drawEllipse(Rect r) = 0;
    virtual void drawLine(Point a, Point b) = 0;

    // Draw text with its top-left corner at `topLeft`.
    virtual void drawText(Point topLeft, std::string_view text) = 0;
    virtual float textWidth(std::string_view text) const = 0;
    virtual float textHeight() const = 0;

    virtual void setClip(Rect r) = 0;
    virtual void clearClip() = 0;
    virtual void translate(Point offset) = 0;

    virtual void save() = 0;
    virtual void restore() = 0;
};

} // namespace og
