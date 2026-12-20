#include <og/application.hpp>
#include <og/event_loop.hpp>
#include <og/window.hpp>
#include <og/widgets/basics/button.hpp>
#include <og/widgets/basics/label.hpp>
#include <chrono>
#include <cstdio>

// A real OS window (Windows via the win32 backend). Unlike hello_world, this
// drives the platform message pump through Application::exec().
int main() {
    og::Application app;

    auto window = std::make_shared<og::Window>("Native Hello");
    window->setSize({320, 200});
    app.addWindow(window);

    auto label = std::make_shared<og::Label>("Hello native!");
    label->setGeometry({20, 20, 200, 20});
    window->addChild(label);

    auto quit = std::make_shared<og::Button>("Quit");
    quit->setGeometry({20, 80, 120, 30});
    window->addChild(quit);

    quit->clicked.connect([&app] { app.quit(0); });
    window->closed.connect([&app] { app.quit(0); });

    window->showNative();

    // Safety net: also quit automatically after a short while.
    app.eventLoop().postDelayed([&app] { app.quit(0); }, std::chrono::seconds(2));

    const int code = app.exec();

    window->render();
    std::printf("native: exit=%d frame=%dx%d\n", code, window->frame().width(),
                window->frame().height());
    return code;
}
