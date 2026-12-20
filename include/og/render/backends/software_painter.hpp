#pragma once
#include <og/render/image.hpp>
#include <og/render/painter.hpp>
#include <vector>

namespace og {

// Reference CPU rasterizer: renders straight-alpha RGBA into an Image.
// Text uses an embedded 5x7 bitmap font (Latin-only); real shaping via
// HarfBuzz/FreeType arrives in P4.
class SoftwarePainter : public Painter {
public:
    explicit SoftwarePainter(Image& target);

    void setFillColor(Color c) override;
    void setStrokeColor(Color c) override;
    void setStrokeWidth(float w) override;
    void setFontSize(float px) override;

    void fillRect(Rect r) override;
    void drawRect(Rect r) override;
    void fillEllipse(Rect r) override;
    void drawEllipse(Rect r) override;
    void drawLine(Point a, Point b) override;
    void drawText(Point topLeft, std::string_view text) override;

    float textWidth(std::string_view text) const override;
    float textHeight() const override;

    void setClip(Rect r) override;
    void clearClip() override;
    void translate(Point offset) override;

    void save() override;
    void restore() override;

private:
    struct State {
        Color fill{0, 0, 0, 255};
        Color stroke{0, 0, 0, 255};
        float strokeWidth = 1.0f;
        float fontSize = 12.0f;
        Rect clip{0, 0, 0, 0};
        bool hasClip = false;
        Point offset{0, 0};
    };

    void blendPixel(float lx, float ly, Color src);
    void fillRectColor(Rect r, Color c);
    void drawGlyph(float x, float y, unsigned char ch, int scale, Color c);

    Image& target_;
    State state_;
    std::vector<State> stack_;
};

} // namespace og
