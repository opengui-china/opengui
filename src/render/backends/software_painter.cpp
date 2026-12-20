#include <og/render/backends/software_painter.hpp>
#include <cmath>
#include <cstdint>

namespace og {
namespace {

constexpr int kGlyphCols = 5;
constexpr int kGlyphRows = 7;

// Classic public-domain 5x7 bitmap font for printable ASCII 0x20..0x7E.
// Each glyph is 5 column bytes; bit 0 is the top row.
constexpr std::uint8_t kFont5x7[95][kGlyphCols] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, // ' '
    {0x00, 0x00, 0x5F, 0x00, 0x00}, // '!'
    {0x00, 0x07, 0x00, 0x07, 0x00}, // '"'
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, // '#'
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, // '$'
    {0x23, 0x13, 0x08, 0x64, 0x62}, // '%'
    {0x36, 0x49, 0x55, 0x22, 0x50}, // '&'
    {0x00, 0x05, 0x03, 0x00, 0x00}, // '\''
    {0x00, 0x1C, 0x22, 0x41, 0x00}, // '('
    {0x00, 0x41, 0x22, 0x1C, 0x00}, // ')'
    {0x14, 0x08, 0x3E, 0x08, 0x14}, // '*'
    {0x08, 0x08, 0x3E, 0x08, 0x08}, // '+'
    {0x00, 0x50, 0x30, 0x00, 0x00}, // ','
    {0x08, 0x08, 0x08, 0x08, 0x08}, // '-'
    {0x00, 0x60, 0x60, 0x00, 0x00}, // '.'
    {0x20, 0x10, 0x08, 0x04, 0x02}, // '/'
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // '0'
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // '1'
    {0x42, 0x61, 0x51, 0x49, 0x46}, // '2'
    {0x21, 0x41, 0x45, 0x4B, 0x31}, // '3'
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // '4'
    {0x27, 0x45, 0x45, 0x45, 0x39}, // '5'
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, // '6'
    {0x01, 0x71, 0x09, 0x05, 0x03}, // '7'
    {0x36, 0x49, 0x49, 0x49, 0x36}, // '8'
    {0x06, 0x49, 0x49, 0x29, 0x1E}, // '9'
    {0x00, 0x36, 0x36, 0x00, 0x00}, // ':'
    {0x00, 0x56, 0x36, 0x00, 0x00}, // ';'
    {0x08, 0x14, 0x22, 0x41, 0x00}, // '<'
    {0x14, 0x14, 0x14, 0x14, 0x14}, // '='
    {0x00, 0x41, 0x22, 0x14, 0x08}, // '>'
    {0x02, 0x01, 0x51, 0x09, 0x06}, // '?'
    {0x32, 0x49, 0x79, 0x41, 0x3E}, // '@'
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, // 'A'
    {0x7F, 0x49, 0x49, 0x49, 0x36}, // 'B'
    {0x3E, 0x41, 0x41, 0x41, 0x22}, // 'C'
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, // 'D'
    {0x7F, 0x49, 0x49, 0x49, 0x41}, // 'E'
    {0x7F, 0x09, 0x09, 0x09, 0x01}, // 'F'
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, // 'G'
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, // 'H'
    {0x00, 0x41, 0x7F, 0x41, 0x00}, // 'I'
    {0x20, 0x40, 0x41, 0x3F, 0x01}, // 'J'
    {0x7F, 0x08, 0x14, 0x22, 0x41}, // 'K'
    {0x7F, 0x40, 0x40, 0x40, 0x40}, // 'L'
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, // 'M'
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, // 'N'
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, // 'O'
    {0x7F, 0x09, 0x09, 0x09, 0x06}, // 'P'
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, // 'Q'
    {0x7F, 0x09, 0x19, 0x29, 0x46}, // 'R'
    {0x46, 0x49, 0x49, 0x49, 0x31}, // 'S'
    {0x01, 0x01, 0x7F, 0x01, 0x01}, // 'T'
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, // 'U'
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, // 'V'
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, // 'W'
    {0x63, 0x14, 0x08, 0x14, 0x63}, // 'X'
    {0x07, 0x08, 0x70, 0x08, 0x07}, // 'Y'
    {0x61, 0x51, 0x49, 0x45, 0x43}, // 'Z'
    {0x00, 0x7F, 0x41, 0x41, 0x00}, // '['
    {0x02, 0x04, 0x08, 0x10, 0x20}, // '\'
    {0x00, 0x41, 0x41, 0x7F, 0x00}, // ']'
    {0x04, 0x02, 0x01, 0x02, 0x04}, // '^'
    {0x40, 0x40, 0x40, 0x40, 0x40}, // '_'
    {0x00, 0x01, 0x02, 0x04, 0x00}, // '`'
    {0x20, 0x54, 0x54, 0x54, 0x78}, // 'a'
    {0x7F, 0x48, 0x44, 0x44, 0x38}, // 'b'
    {0x38, 0x44, 0x44, 0x44, 0x20}, // 'c'
    {0x38, 0x44, 0x44, 0x48, 0x7F}, // 'd'
    {0x38, 0x54, 0x54, 0x54, 0x18}, // 'e'
    {0x08, 0x7E, 0x09, 0x01, 0x02}, // 'f'
    {0x0C, 0x52, 0x52, 0x52, 0x3E}, // 'g'
    {0x7F, 0x08, 0x04, 0x04, 0x78}, // 'h'
    {0x00, 0x44, 0x7D, 0x40, 0x00}, // 'i'
    {0x20, 0x40, 0x44, 0x3D, 0x00}, // 'j'
    {0x7F, 0x10, 0x28, 0x44, 0x00}, // 'k'
    {0x00, 0x41, 0x7F, 0x40, 0x00}, // 'l'
    {0x7C, 0x04, 0x18, 0x04, 0x78}, // 'm'
    {0x7C, 0x08, 0x04, 0x04, 0x78}, // 'n'
    {0x38, 0x44, 0x44, 0x44, 0x38}, // 'o'
    {0x7C, 0x14, 0x14, 0x14, 0x08}, // 'p'
    {0x08, 0x14, 0x14, 0x18, 0x7C}, // 'q'
    {0x7C, 0x08, 0x04, 0x04, 0x08}, // 'r'
    {0x48, 0x54, 0x54, 0x54, 0x20}, // 's'
    {0x04, 0x3F, 0x44, 0x40, 0x20}, // 't'
    {0x3C, 0x40, 0x40, 0x20, 0x7C}, // 'u'
    {0x1C, 0x20, 0x40, 0x20, 0x1C}, // 'v'
    {0x3C, 0x40, 0x30, 0x40, 0x3C}, // 'w'
    {0x44, 0x28, 0x10, 0x28, 0x44}, // 'x'
    {0x0C, 0x50, 0x50, 0x50, 0x3C}, // 'y'
    {0x44, 0x64, 0x54, 0x4C, 0x44}, // 'z'
    {0x00, 0x08, 0x36, 0x41, 0x00}, // '{'
    {0x00, 0x00, 0x7F, 0x00, 0x00}, // '|'
    {0x00, 0x41, 0x36, 0x08, 0x00}, // '}'
    {0x08, 0x04, 0x08, 0x10, 0x08}, // '~'
};

int scaleFor(float fontSize) {
    return std::max(1, static_cast<int>(std::lround(fontSize / 8.0f)));
}

} // namespace

SoftwarePainter::SoftwarePainter(Image& target) : target_(target) {}

void SoftwarePainter::setFillColor(Color c) { state_.fill = c; }
void SoftwarePainter::setStrokeColor(Color c) { state_.stroke = c; }
void SoftwarePainter::setStrokeWidth(float w) { state_.strokeWidth = std::max(0.0f, w); }
void SoftwarePainter::setFontSize(float px) { state_.fontSize = std::max(1.0f, px); }

void SoftwarePainter::fillRect(Rect r) { fillRectColor(r, state_.fill); }

void SoftwarePainter::drawRect(Rect r) {
    const float w = state_.strokeWidth;
    fillRectColor({r.x, r.y, r.width, w}, state_.stroke);
    fillRectColor({r.x, r.bottom() - w, r.width, w}, state_.stroke);
    fillRectColor({r.x, r.y, w, r.height}, state_.stroke);
    fillRectColor({r.right() - w, r.y, w, r.height}, state_.stroke);
}

void SoftwarePainter::fillEllipse(Rect r) {
    const float cx = r.x + r.width / 2.0f;
    const float cy = r.y + r.height / 2.0f;
    const float rx = r.width / 2.0f;
    const float ry = r.height / 2.0f;
    const int x0 = static_cast<int>(std::floor(r.x));
    const int y0 = static_cast<int>(std::floor(r.y));
    const int x1 = static_cast<int>(std::ceil(r.right()));
    const int y1 = static_cast<int>(std::ceil(r.bottom()));
    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            const float dx = (x + 0.5f - cx) / rx;
            const float dy = (y + 0.5f - cy) / ry;
            if (dx * dx + dy * dy <= 1.0f) blendPixel(static_cast<float>(x), static_cast<float>(y), state_.fill);
        }
    }
}

void SoftwarePainter::drawEllipse(Rect r) {
    const float cx = r.x + r.width / 2.0f;
    const float cy = r.y + r.height / 2.0f;
    const float rx = r.width / 2.0f;
    const float ry = r.height / 2.0f;
    const float w = state_.strokeWidth;
    const float rxi = std::max(0.0f, rx - w);
    const float ryi = std::max(0.0f, ry - w);
    const int x0 = static_cast<int>(std::floor(r.x));
    const int y0 = static_cast<int>(std::floor(r.y));
    const int x1 = static_cast<int>(std::ceil(r.right()));
    const int y1 = static_cast<int>(std::ceil(r.bottom()));
    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            const float dx = x + 0.5f - cx;
            const float dy = y + 0.5f - cy;
            const float outer = (dx * dx) / (rx * rx) + (dy * dy) / (ry * ry);
            if (outer > 1.0f) continue;
            const bool insideHole = (rxi > 0.0f && ryi > 0.0f) &&
                ((dx * dx) / (rxi * rxi) + (dy * dy) / (ryi * ryi) < 1.0f);
            if (!insideHole) blendPixel(static_cast<float>(x), static_cast<float>(y), state_.stroke);
        }
    }
}

void SoftwarePainter::drawLine(Point a, Point b) {
    const float length = std::hypot(b.x - a.x, b.y - a.y);
    const int steps = std::max(1, static_cast<int>(std::ceil(length)));
    for (int i = 0; i <= steps; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        blendPixel(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, state_.stroke);
    }
}

void SoftwarePainter::drawText(Point topLeft, std::string_view text) {
    const int s = scaleFor(state_.fontSize);
    float cx = topLeft.x;
    for (char ch : text) {
        drawGlyph(cx, topLeft.y, static_cast<unsigned char>(ch), s, state_.fill);
        cx += 6.0f * s; // 5 columns + 1 column spacing
    }
}

float SoftwarePainter::textWidth(std::string_view text) const {
    return static_cast<float>(text.size()) * 6.0f * static_cast<float>(scaleFor(state_.fontSize));
}

float SoftwarePainter::textHeight() const {
    return 7.0f * static_cast<float>(scaleFor(state_.fontSize));
}

void SoftwarePainter::setClip(Rect r) {
    state_.clip = r;
    state_.hasClip = true;
}

void SoftwarePainter::clearClip() { state_.hasClip = false; }
void SoftwarePainter::translate(Point offset) { state_.offset += offset; }

void SoftwarePainter::save() { stack_.push_back(state_); }

void SoftwarePainter::restore() {
    if (!stack_.empty()) {
        state_ = stack_.back();
        stack_.pop_back();
    }
}

void SoftwarePainter::blendPixel(float lx, float ly, Color src) {
    if (state_.hasClip) {
        if (lx < state_.clip.x || ly < state_.clip.y ||
            lx >= state_.clip.right() || ly >= state_.clip.bottom()) {
            return;
        }
    }
    const int ix = static_cast<int>(std::floor(lx + state_.offset.x));
    const int iy = static_cast<int>(std::floor(ly + state_.offset.y));
    if (ix < 0 || iy < 0 || ix >= target_.width() || iy >= target_.height()) return;
    if (src.a == 0) return;
    if (src.a == 255) {
        target_.setPixel(ix, iy, src);
        return;
    }
    const Color dst = target_.pixelAt(ix, iy);
    const float sa = src.a / 255.0f;
    const float da = dst.a / 255.0f;
    const float oa = sa + da * (1.0f - sa);
    if (oa <= 0.0f) {
        target_.setPixel(ix, iy, Color{0, 0, 0, 0});
        return;
    }
    const auto mix = [&](std::uint8_t s, std::uint8_t d) {
        return static_cast<std::uint8_t>((s * sa + d * da * (1.0f - sa)) / oa);
    };
    target_.setPixel(ix, iy, Color{mix(src.r, dst.r), mix(src.g, dst.g), mix(src.b, dst.b),
                                    static_cast<std::uint8_t>(oa * 255.0f)});
}

void SoftwarePainter::fillRectColor(Rect r, Color c) {
    const int x0 = static_cast<int>(std::floor(r.x));
    const int y0 = static_cast<int>(std::floor(r.y));
    const int x1 = static_cast<int>(std::ceil(r.right()));
    const int y1 = static_cast<int>(std::ceil(r.bottom()));
    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            blendPixel(static_cast<float>(x), static_cast<float>(y), c);
        }
    }
}

void SoftwarePainter::drawGlyph(float x, float y, unsigned char ch, int s, Color c) {
    if (ch < 0x20 || ch > 0x7E) ch = '?';
    const auto& glyph = kFont5x7[ch - 0x20];
    for (int col = 0; col < kGlyphCols; ++col) {
        const std::uint8_t bits = glyph[col];
        for (int row = 0; row < kGlyphRows; ++row) {
            if (bits & (1u << row)) {
                fillRectColor({x + col * s, y + row * s, static_cast<float>(s), static_cast<float>(s)}, c);
            }
        }
    }
}

} // namespace og
