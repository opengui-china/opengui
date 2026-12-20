#include <og/style/stylesheet.hpp>
#include <algorithm>
#include <vector>

namespace og {
namespace {

// CSS-like specificity: (id, class+pseudo-class, type).
struct Specificity {
    int id = 0;
    int klass = 0;
    int type = 0;

    bool operator<(const Specificity& o) const {
        if (id != o.id) return id < o.id;
        if (klass != o.klass) return klass < o.klass;
        return type < o.type;
    }
};

Specificity specificityOf(const Selector& s) {
    Specificity sp;
    for (const auto& part : s.parts) {
        if (!part.id.empty()) ++sp.id;
        if (!part.klass.empty()) ++sp.klass;
        if (part.states != WidgetStateNone) ++sp.klass;
        if (!part.type.empty()) ++sp.type;
    }
    return sp;
}

} // namespace

void StyleSheet::addRule(Selector selector, Style declarations) {
    if (selector.parts.empty()) return;
    rules_.push_back(StyleRule{std::move(selector), std::move(declarations)});
}

void StyleSheet::addRule(std::string_view selectorText, Style declarations) {
    addRule(parseSelector(selectorText), std::move(declarations));
}

Style StyleSheet::resolve(const Widget& w) const {
    struct Match {
        std::size_t index;
        Specificity spec;
    };
    std::vector<Match> matches;
    for (std::size_t i = 0; i < rules_.size(); ++i) {
        if (rules_[i].selector.matches(w)) {
            matches.push_back({i, specificityOf(rules_[i].selector)});
        }
    }

    // Lower specificity first, then earlier source order, so later merges win.
    std::stable_sort(matches.begin(), matches.end(), [](const Match& a, const Match& b) {
        if (b.spec < a.spec) return false;
        if (a.spec < b.spec) return true;
        return a.index < b.index;
    });

    Style result;
    for (const auto& m : matches) {
        result.merge(rules_[m.index].declarations);
    }
    return result;
}

} // namespace og
