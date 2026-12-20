#pragma once
#include <og/widget.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace og {

// A single compound selector fragment: an optional type name, id, class and a
// set of required state flags. Empty fields mean "any".
struct SimpleSelector {
    std::string type;   // widget typeName(); empty = any
    std::string id;     // objectName(); empty = any
    std::string klass;  // styleClass(); empty = any
    WidgetStates states = WidgetStateNone; // required states; 0 = any

    bool matches(const Widget& w) const;
};

// A selector is a chain of simple selectors joined by combinators. The LAST
// part is the subject (the widget being matched); earlier parts constrain its
// ancestors. combinators[i] joins parts[i] to parts[i+1]:
//   ' ' = descendant, '>' = direct child.
struct Selector {
    std::vector<SimpleSelector> parts;
    std::vector<char> combinators; // size == parts.size() - 1

    bool matches(const Widget& w) const;
};

// Parse a CSS-subset selector: "Button", ".primary", "#ok", "Button:pressed",
// "Box > Button", "Box Button", "*". Returns a selector with no parts on
// malformed input.
Selector parseSelector(std::string_view text);

} // namespace og
