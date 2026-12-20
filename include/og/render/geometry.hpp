#pragma once

namespace og {

struct Point {
    float x = 0.0f;
    float y = 0.0f;

    constexpr Point() = default;
    constexpr Point(float x_, float y_) : x(x_), y(y_) {}

    constexpr Point operator+(const Point& o) const { return {x + o.x, y + o.y}; }
    constexpr Point operator-(const Point& o) const { return {x - o.x, y - o.y}; }
    constexpr Point& operator+=(const Point& o) { x += o.x; y += o.y; return *this; }
    constexpr Point& operator-=(const Point& o) { x -= o.x; y -= o.y; return *this; }
    constexpr bool operator==(const Point&) const = default;
};

struct Size {
    float width = 0.0f;
    float height = 0.0f;

    constexpr Size() = default;
    constexpr Size(float w, float h) : width(w), height(h) {}

    constexpr bool isEmpty() const { return width <= 0.0f || height <= 0.0f; }
    constexpr bool operator==(const Size&) const = default;
};

struct Rect {
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;

    constexpr Rect() = default;
    constexpr Rect(float x_, float y_, float w_, float h_) : x(x_), y(y_), width(w_), height(h_) {}
    constexpr Rect(const Point& topLeft, const Size& size)
        : x(topLeft.x), y(topLeft.y), width(size.width), height(size.height) {}

    constexpr float right() const { return x + width; }
    constexpr float bottom() const { return y + height; }
    constexpr Point topLeft() const { return {x, y}; }
    constexpr Point topRight() const { return {x + width, y}; }
    constexpr Point bottomLeft() const { return {x, y + height}; }
    constexpr Point bottomRight() const { return {x + width, y + height}; }
    constexpr Size size() const { return {width, height}; }
    constexpr bool isEmpty() const { return width <= 0.0f || height <= 0.0f; }

    constexpr bool contains(const Point& p) const {
        return p.x >= x && p.x <= x + width && p.y >= y && p.y <= y + height;
    }

    constexpr bool intersects(const Rect& o) const {
        return x < o.right() && right() > o.x && y < o.bottom() && bottom() > o.y;
    }

    constexpr Rect intersected(const Rect& o) const {
        const float l = x > o.x ? x : o.x;
        const float t = y > o.y ? y : o.y;
        const float r = right() < o.right() ? right() : o.right();
        const float b = bottom() < o.bottom() ? bottom() : o.bottom();
        if (l >= r || t >= b) return {};
        return {l, t, r - l, b - t};
    }

    constexpr Rect translated(float dx, float dy) const { return {x + dx, y + dy, width, height}; }
    constexpr bool operator==(const Rect&) const = default;
};

} // namespace og
