#pragma once
#include <og/render/color.hpp>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace og {

// An in-memory RGBA8 image used as a software render target.
class Image {
public:
    Image() = default;
    Image(int width, int height);
    Image(int width, int height, Color fill);

    int width() const { return width_; }
    int height() const { return height_; }
    bool empty() const { return width_ <= 0 || height_ <= 0; }

    const std::uint8_t* data() const { return pixels_.data(); }
    std::uint8_t* data() { return pixels_.data(); }
    std::size_t byteCount() const { return pixels_.size(); }

    Color pixelAt(int x, int y) const;
    void setPixel(int x, int y, Color c);
    void fill(Color c);
    void clear(); // transparent black

    // Write a binary PPM (P6). PPM has no alpha channel, so the image is
    // composited over an opaque white background first. Kept dependency-free for
    // quick visual inspection and screenshot baselines.
    bool savePpm(const std::string& path) const;

private:
    int width_ = 0;
    int height_ = 0;
    std::vector<std::uint8_t> pixels_; // RGBA, row-major
};

} // namespace og
