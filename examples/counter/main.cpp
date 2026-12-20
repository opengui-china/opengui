#include <og/application.hpp>
#include <og/event_loop.hpp>
#include <og/window.hpp>
#include <og/widgets/basics/button.hpp>
#include <og/widgets/basics/label.hpp>
#include <chrono>
#include <cstdio>
#include <string>

int main() {
    og::Application app;

    auto window = std::make_shared<og::Window>("Counter");
    window->setSize({240, 160});
    app.addWindow(window);

    auto label = std::make_shared<og::Label>("0");
    label->setGeometry({20, 20, 60, 20});
    window->addChild(label);

    auto inc = std::make_shared<og::Button>("+");
    inc->setGeometry({20, 60, 60, 30});
    window->addChild(inc);

    auto dec = std::make_shared<og::Button>("-");
    dec->setGeometry({100, 60, 60, 30});
    window->addChild(dec);

    auto quit = std::make_shared<og::Button>("Quit");
    quit->setGeometry({20, 110, 140, 30});
    window->addChild(quit);

    int count = 0;
    auto refresh = [label, &count] { label->setText(std::to_string(count)); };
    inc->clicked.connect([&] { ++count; refresh(); });
    dec->clicked.connect([&] { --count; refresh(); });
    quit->clicked.connect([&app] { app.quit(0); });

    auto click = [window](og::Point p) {
        og::MouseEvent press(og::Event::Type::MousePress, p, og::MouseButton::Left);
        og::MouseEvent release(og::Event::Type::MouseRelease, p, og::MouseButton::Left);
        window->dispatchMouseEvent(press);
        window->dispatchMouseEvent(release);
    };

    window->show();
    og::EventLoop& loop = app.eventLoop();
    // + three times, - once => count == 2.
    loop.postDelayed([&] {
        click({40, 75});
        click({40, 75});
        click({40, 75});
        click({120, 75});
    }, std::chrono::milliseconds(20));
    loop.postDelayed([&app] { app.quit(0); }, std::chrono::milliseconds(40));

    const int code = app.exec();

    window->render();
    window->frame().savePpm("counter.ppm");
    std::printf("counter: exit=%d count=%d\n", code, count);
    return code;
}
