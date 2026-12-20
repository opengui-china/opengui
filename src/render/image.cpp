#include <og/render/image.hpp>
#include <algorithm>
#include <fstream>

namespace og {

Image::Image(int width, int height) : width_(width), height_(height) {
    if (width_ < 0) width_ = 0;
    if (height_ < 0) height_ = 0;
    pixels_.assign(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_) * 4, 0);
}

Image::Image(int width, int height, Color fill) : Image(width, height) {
    this->fill(fill);
}

Color Image::pixelAt(int x, int y) const {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return {};
    const std::size_t i =
        (static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) + static_cast<std::size_t>(x)) * 4;
    return {pixels_[i], pixels_[i + 1], pixels_[i + 2], pixels_[i + 3]};
}

void Image::setPixel(int x, int y, Color c) {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return;
    const std::size_t i =
        (static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) + static_cast<std::size_t>(x)) * 4;
    pixels_[i] = c.r;
    pixels_[i + 1] = c.g;
    pixels_[i + 2] = c.b;
    pixels_[i + 3] = c.a;
}

void Image::fill(Color c) {
    for (std::size_t i = 0; i + 3 < pixels_.size(); i += 4) {
        pixels_[i] = c.r;
        pixels_[i + 1] = c.g;
        pixels_[i + 2] = c.b;
        pixels_[i + 3] = c.a;
    }
}

void Image::clear() {
    std::fill(pixels_.begin(), pixels_.end(), 0);
}

bool Image::savePpm(const std::string& path) const {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    out << "P6\n" << width_ << " " << height_ << "\n255\n";
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            const Color c = pixelAt(x, y);
            const float alpha = c.a / 255.0f;
            const auto composite = [&](std::uint8_t channel) {
                return static_cast<std::uint8_t>(channel * alpha + 255.0f * (1.0f - alpha));
            };
            out.put(static_cast<char>(composite(c.r)));
            out.put(static_cast<char>(composite(c.g)));
            out.put(static_cast<char>(composite(c.b)));
        }
    }
    return static_cast<bool>(out);
}

} // namespace og
