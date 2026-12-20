#include <og/application.hpp>
#include <og/event_loop.hpp>
#include <og/theme/theme.hpp>
#include <og/window.hpp>
#include <og/widgets/basics/button.hpp>
#include <og/widgets/basics/label.hpp>
#include <og/widgets/containers/box.hpp>
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>

int main(int argc, char** argv) {
    og::Application app;

    auto window = std::make_shared<og::Window>("Theme demo");
    window->setSize({240, 160});
    app.addWindow(window);

    auto root = std::make_shared<og::Box>();
    root->layout().direction = og::FlexDirection::Column;
    root->layout().gap = 8;
    window->addChild(root);

    auto label = std::make_shared<og::Label>("Light theme");
    root->addChild(label);

    auto toggle = std::make_shared<og::Button>("Toggle dark");
    root->addChild(toggle);

    auto quit = std::make_shared<og::Button>("Quit");
    root->addChild(quit);

    bool dark = false;
    toggle->clicked.connect([&] {
        dark = !dark;
        window->setTheme(dark ? og::Theme::dark() : og::Theme::light());
        label->setText(dark ? "Dark theme" : "Light theme");
    });
    quit->clicked.connect([&app] { app.quit(0); });
    window->closed.connect([&app] { app.quit(0); });

    root->setGeometry({0, 0, 240, 160});

    const bool selfTest = (argc > 1 && std::string(argv[1]) == "--self-test");
    if (selfTest) {
        window->show(); // headless render in light theme
        window->setTheme(og::Theme::dark());
        window->render();
        // The stacked children only occupy the top ~88px; (5, 155) is background.
        const bool ok = (window->frame().pixelAt(5, 155) == (og::Color{0x1E, 0x1E, 0x1E}));
        std::printf("theme self-test: %s\n", ok ? "OK" : "FAIL");
        return ok ? 0 : 1;
    }

    window->showNative();
    return app.exec();
}
