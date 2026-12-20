#include <og/application.hpp>
#include <og/event_loop.hpp>
#include <og/window.hpp>
#include <og/widgets/basics/label.hpp>
#include <og/widgets/containers/box.hpp>
#include <og/widgets/inputs/line_edit.hpp>
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>

int main(int argc, char** argv) {
    og::Application app;

    auto window = std::make_shared<og::Window>("Input demo");
    window->setSize({280, 120});
    app.addWindow(window);

    auto root = std::make_shared<og::Box>();
    root->layout().direction = og::FlexDirection::Column;
    root->layout().gap = 8;
    window->addChild(root);

    auto label = std::make_shared<og::Label>("Type something...");
    root->addChild(label);

    auto input = std::make_shared<og::LineEdit>();
    root->addChild(input);

    input->textChanged.connect([&] {
        label->setText(input->text().empty() ? "(empty)" : input->text());
    });
    window->closed.connect([&app] { app.quit(0); });

    root->setGeometry({8, 8, 264, 104});

    const bool selfTest = (argc > 1 && std::string(argv[1]) == "--self-test");
    if (selfTest) {
        window->show(); // headless render
        const og::Rect g = input->geometry();
        const og::Point c{g.x + g.width / 2.0f, g.y + g.height / 2.0f};

        og::MouseEvent press(og::Event::Type::MousePress, c, og::MouseButton::Left);
        og::MouseEvent release(og::Event::Type::MouseRelease, c, og::MouseButton::Left);
        window->dispatchMouseEvent(press);
        window->dispatchMouseEvent(release);

        og::KeyEvent e(og::Event::Type::KeyPress, og::Key::None, std::string("hi"));
        window->onKey(e);

        const bool ok = input->text() == "hi";
        std::printf("input self-test: text=%s %s\n", input->text().c_str(),
                    ok ? "OK" : "FAIL");
        return ok ? 0 : 1;
    }

    window->showNative();
    return app.exec();
}
