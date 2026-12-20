#include <og/style/selector.hpp>
#include <cctype>
#include <memory>

namespace og {
namespace {

bool isIdentChar(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-';
}

} // namespace

bool SimpleSelector::matches(const Widget& w) const {
    if (!type.empty() && type != w.typeName()) return false;
    if (!id.empty() && id != w.objectName()) return false;
    if (!klass.empty() && klass != w.styleClass()) return false;
    if (states != WidgetStateNone && (w.state() & states) != states) return false;
    return true;
}

bool Selector::matches(const Widget& w) const {
    if (parts.empty()) return false;
    if (!parts.back().matches(w)) return false;

    // Match earlier parts right-to-left against ancestors.
    std::shared_ptr<Object> anchor = w.parent().lock();
    for (std::size_t i = parts.size() - 1; i > 0; --i) {
        const char comb = combinators[i - 1];
        const SimpleSelector& part = parts[i - 1];

        bool found = false;
        std::shared_ptr<Object> node = anchor;
        while (node) {
            if (auto widget = std::dynamic_pointer_cast<Widget>(node)) {
                if (part.matches(*widget)) {
                    found = true;
                    break;
                }
            }
            if (comb == '>') break; // child combinator: only the direct parent
            node = node->parent().lock();
        }
        if (!found) return false;
        anchor = node->parent().lock();
    }
    return true;
}

Selector parseSelector(std::string_view text) {
    Selector sel;
    std::size_t i = 0;
    const std::size_t n = text.size();

    const auto skipWs = [&]() {
        while (i < n && std::isspace(static_cast<unsigned char>(text[i]))) ++i;
    };

    // Parse one simple selector starting at i; returns false if nothing was
    // consumed (a lone '*' consumes one char and yields a universal selector).
    const auto parseSimple = [&](SimpleSelector& out) -> bool {
        const std::size_t before = i;
        while (i < n) {
            const char c = text[i];
            if (c == '.') {
                ++i;
                const std::size_t b = i;
                while (i < n && isIdentChar(text[i])) ++i;
                out.klass.assign(text.substr(b, i - b));
            } else if (c == '#') {
                ++i;
                const std::size_t b = i;
                while (i < n && isIdentChar(text[i])) ++i;
                out.id.assign(text.substr(b, i - b));
            } else if (c == ':') {
                ++i;
                const std::size_t b = i;
                while (i < n && isIdentChar(text[i])) ++i;
                const std::string state(text.substr(b, i - b));
                if (state == "hover") out.states |= WidgetStateHover;
                else if (state == "pressed") out.states |= WidgetStatePressed;
                else if (state == "disabled") out.states |= WidgetStateDisabled;
                else if (state == "focus") out.states |= WidgetStateFocus;
            } else if (c == '*') {
                ++i; // universal: matches any widget
            } else if (isIdentChar(c)) {
                const std::size_t b = i;
                while (i < n && isIdentChar(text[i])) ++i;
                out.type.assign(text.substr(b, i - b));
            } else {
                break;
            }
        }
        return i != before;
    };

    skipWs();
    if (i >= n) return {};

    SimpleSelector first;
    if (!parseSimple(first)) return {};
    sel.parts.push_back(std::move(first));

    while (true) {
        skipWs();
        if (i >= n) break;
        const char c = text[i];
        if (c == '>') {
            ++i;
            skipWs();
            SimpleSelector part;
            if (!parseSimple(part)) return {};
            sel.combinators.push_back('>');
            sel.parts.push_back(std::move(part));
        } else if (c == '.' || c == '#' || c == ':' || c == '*' || isIdentChar(c)) {
            SimpleSelector part;
            if (!parseSimple(part)) return {};
            sel.combinators.push_back(' '); // descendant
            sel.parts.push_back(std::move(part));
        } else {
            break; // unexpected character
        }
    }
    return sel;
}

} // namespace og
