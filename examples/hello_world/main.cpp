#include <og/application.hpp>
#include <og/event_loop.hpp>
#include <og/window.hpp>
#include <og/widgets/basics/button.hpp>
#include <og/widgets/basics/label.hpp>
#include <chrono>
#include <cstdio>
#include <thread>

int main() {
    og::Application app;

    auto window = std::make_shared<og::Window>("Hello World");
    window->setSize({320, 200});
    app.addWindow(window);

    auto label = std::make_shared<og::Label>("Hello, og!");
    label->setGeometry({20, 20, 200, 20});
    window->addChild(label);

    auto button = std::make_shared<og::Button>("Quit");
    button->setGeometry({20, 80, 120, 30});
    window->addChild(button);

    // Clicking "Quit" ends the application.
    button->clicked.connect([&app] { app.quit(0); });

    // Cross-thread queued delivery: a worker posts an update to the MAIN loop.
    og::EventLoop* mainLoop = &app.eventLoop();
    std::thread worker([mainLoop, label] {
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        mainLoop->post([label] { label->setText("updated from worker"); });
        mainLoop->wakeUp();
    });

    window->show();

    // Headless demo: simulate a click on "Quit" after a short delay.
    mainLoop->postDelayed([window, &app] {
        og::MouseEvent press(og::Event::Type::MousePress, {30, 90}, og::MouseButton::Left);
        og::MouseEvent release(og::Event::Type::MouseRelease, {30, 90}, og::MouseButton::Left);
        window->dispatchMouseEvent(press);
        window->dispatchMouseEvent(release);
    }, std::chrono::milliseconds(60));

    const int code = app.exec();
    worker.join();

    // Save a rendered frame for visual inspection.
    window->render();
    window->frame().savePpm("hello_world.ppm");
    std::printf("hello_world: exit=%d frame=%dx%d\n",
                code, window->frame().width(), window->frame().height());
    return code;
}
