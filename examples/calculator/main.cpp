#include <og/application.hpp>
#include <og/event_loop.hpp>
#include <og/render/painter.hpp>
#include <og/window.hpp>
#include <og/widgets/basics/button.hpp>
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

namespace {

// A right-aligned, larger-font readout built on the Painter abstraction.
// The software backend's 5x7 font only covers printable ASCII, so the display
// and button labels stay within that range.
class Display : public og::Widget {
public:
    Display() { setStyleClass("calculator-display"); }

    void setText(std::string text) {
        text_ = std::move(text);
        update();
    }
    const std::string& text() const { return text_; }

protected:
    void paint(og::Painter& p) override {
        const og::Rect r{{0, 0}, size()};
        p.setFillColor({0x20, 0x20, 0x20});
        p.fillRect(r);

        p.setFontSize(24.0f);
        p.setFillColor(og::Color::white());
        const float tw = p.textWidth(text_);
        const float th = p.textHeight();
        const float pad = 8.0f;
        p.drawText({r.right() - tw - pad, r.y + (r.height - th) / 2.0f}, text_);
    }

private:
    std::string text_ = "0";
};

std::string format(double v) {
    if (v == 0.0) return "0";
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.10g", v);
    return buf;
}

// Builds a calculator UI out of og::Button + the custom Display, and keeps a
// tiny left-to-right expression evaluator (no operator precedence, like a
// classic pocket calculator).
class Calculator {
public:
    Calculator() {
        window_ = std::make_shared<og::Window>("Calculator");
        window_->setSize({280, 400});

        display_ = std::make_shared<Display>();
        display_->setGeometry({12, 12, 256, 52});
        window_->addChild(display_);

        addButton("AC", {12, 76, 58, 56});
        addButton("DEL", {78, 76, 58, 56});
        addButton("+/-", {144, 76, 58, 56});
        addButton("/", {210, 76, 58, 56});

        addButton("7", {12, 140, 58, 56});
        addButton("8", {78, 140, 58, 56});
        addButton("9", {144, 140, 58, 56});
        addButton("*", {210, 140, 58, 56});

        addButton("4", {12, 204, 58, 56});
        addButton("5", {78, 204, 58, 56});
        addButton("6", {144, 204, 58, 56});
        addButton("-", {210, 204, 58, 56});

        addButton("1", {12, 268, 58, 56});
        addButton("2", {78, 268, 58, 56});
        addButton("3", {144, 268, 58, 56});
        addButton("+", {210, 268, 58, 56});

        addButton("0", {12, 332, 124, 56});
        addButton(".", {144, 332, 58, 56});
        addButton("=", {210, 332, 58, 56});
    }

    std::shared_ptr<og::Window> window() const { return window_; }
    std::string displayText() const { return display_->text(); }

    // Synthesize a real mouse click on the button with the given label, going
    // through hit-testing and dispatch so the full event path is exercised.
    void pressButton(const std::string& label) {
        const auto it = buttons_.find(label);
        if (it == buttons_.end()) return;
        const og::Rect g = it->second->geometry();
        const og::Point center{g.x + g.width / 2.0f, g.y + g.height / 2.0f};
        og::MouseEvent press(og::Event::Type::MousePress, center, og::MouseButton::Left);
        og::MouseEvent release(og::Event::Type::MouseRelease, center, og::MouseButton::Left);
        window_->dispatchMouseEvent(press);
        window_->dispatchMouseEvent(release);
    }

private:
    void addButton(const std::string& label, og::Rect g) {
        auto button = std::make_shared<og::Button>(label);
        button->setGeometry(g);
        button->clicked.connect([this, label] { onButton(label); });
        window_->addChild(button);
        buttons_[label] = button;
    }

    void onButton(const std::string& label) {
        if (label == "AC") {
            current_ = "0";
            accumulator_ = 0.0;
            op_ = 0;
            fresh_ = true;
        } else if (label == "DEL") {
            if (fresh_) return;
            current_.pop_back();
            if (current_.empty() || current_ == "-") current_ = "0";
        } else if (label == "+/-") {
            if (current_ == "0") return;
            if (current_[0] == '-') current_.erase(0, 1);
            else current_ = "-" + current_;
        } else if (label == "/" || label == "*" || label == "-" || label == "+") {
            applyOperator(label[0]);
        } else if (label == "=") {
            equals();
        } else if (label == ".") {
            if (fresh_) {
                current_ = "0.";
                fresh_ = false;
            } else if (current_.find('.') == std::string::npos) {
                current_ += '.';
            }
        } else { // digits "0".."9"
            if (fresh_) {
                current_ = std::string(1, label[0]);
                fresh_ = false;
            } else if (current_ == "0") {
                current_ = std::string(1, label[0]);
            } else {
                current_ += label[0];
            }
        }
        display_->setText(current_);
    }

    void applyOperator(char op) {
        if (op_) {
            if (!fresh_) {
                double out = 0.0;
                if (!compute(accumulator_, toNumber(current_), op_, out)) {
                    error();
                    return;
                }
                accumulator_ = out;
                current_ = format(accumulator_);
            }
            // else: replace the pending operator without evaluating
        } else {
            accumulator_ = toNumber(current_);
        }
        op_ = op;
        fresh_ = true;
        display_->setText(current_);
    }

    void equals() {
        if (op_) {
            double out = 0.0;
            if (!compute(accumulator_, toNumber(current_), op_, out)) {
                error();
                return;
            }
            accumulator_ = out;
            op_ = 0;
        } else {
            accumulator_ = toNumber(current_);
        }
        current_ = format(accumulator_);
        fresh_ = true;
        display_->setText(current_);
    }

    void error() {
        current_ = "Error";
        accumulator_ = 0.0;
        op_ = 0;
        fresh_ = true;
        display_->setText(current_);
    }

    static double toNumber(const std::string& s) { return std::stod(s); }

    static bool compute(double a, double b, char op, double& out) {
        if (op == '/' && b == 0.0) return false;
        switch (op) {
            case '+': out = a + b; break;
            case '-': out = a - b; break;
            case '*': out = a * b; break;
            case '/': out = a / b; break;
            default: out = b; break;
        }
        return true;
    }

    std::shared_ptr<og::Window> window_;
    std::shared_ptr<Display> display_;
    std::unordered_map<std::string, std::shared_ptr<og::Button>> buttons_;

    std::string current_ = "0";
    double accumulator_ = 0.0;
    char op_ = 0;
    bool fresh_ = true;
};

} // namespace

int main(int argc, char** argv) {
    og::Application app;
    Calculator calc;
    app.addWindow(calc.window());
    calc.window()->closed.connect([&app] { app.quit(0); });

    const bool selfTest = (argc > 1 && std::string(argv[1]) == "--self-test");
    if (selfTest) {
        // Headless run: drive the UI through synthesized clicks and check the
        // readout. 5 + 3 * 2 = 16 (left-to-right, no precedence).
        calc.window()->show();
        og::EventLoop& loop = app.eventLoop();
        loop.postDelayed([&] {
            for (const char* key : {"5", "+", "3", "*", "2", "="}) calc.pressButton(key);
            const std::string expected = "16";
            const std::string got = calc.displayText();
            std::printf("calculator self-test: display=%s expected=%s %s\n",
                        got.c_str(), expected.c_str(), got == expected ? "OK" : "FAIL");
            app.quit(got == expected ? 0 : 1);
        }, std::chrono::milliseconds(10));
        return app.exec();
    }

    const bool nativeSelfTest = (argc > 1 && std::string(argv[1]) == "--native-self-test");
    if (nativeSelfTest) {
        // Real OS window: same scripted clicks, but through the native loop so
        // update() -> render() -> present() to the screen is exercised too.
        calc.window()->showNative();
        og::EventLoop& loop = app.eventLoop();
        loop.postDelayed([&] {
            for (const char* key : {"9", "/", "3", "="}) calc.pressButton(key);
            const std::string expected = "3";
            const std::string got = calc.displayText();
            std::printf("calculator native self-test: display=%s expected=%s %s\n",
                        got.c_str(), expected.c_str(), got == expected ? "OK" : "FAIL");
            app.quit(got == expected ? 0 : 1);
        }, std::chrono::milliseconds(300));
        loop.postDelayed([&] { app.quit(1); }, std::chrono::seconds(3));
        return app.exec();
    }

    calc.window()->showNative();
    return app.exec();
}
