#pragma once
#include <og/style/property.hpp>
#include <og/style/selector.hpp>
#include <cstddef>
#include <string_view>
#include <vector>

namespace og {

struct StyleRule {
    Selector selector;
    Style declarations;
};

// A list of style rules. resolve() matches every rule against a widget and
// cascades the declarations by specificity, then by source order.
class StyleSheet {
public:
    void addRule(Selector selector, Style declarations);
    void addRule(std::string_view selectorText, Style declarations);

    void clear() { rules_.clear(); }
    std::size_t ruleCount() const { return rules_.size(); }

    // Merged style for `w`; only fields declared by matching rules are set.
    Style resolve(const Widget& w) const;

private:
    std::vector<StyleRule> rules_;
};

} // namespace og
