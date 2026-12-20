#include <og/application.hpp>
#include <og/event_loop.hpp>
#include <og/window.hpp>
#include <og/widgets/basics/button.hpp>
#include <og/widgets/basics/label.hpp>
#include <og/widgets/containers/box.hpp>
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>

namespace {

// Builds a window with a nested flex layout:
//   root (column): [ title | row (grow) | quit ]
//   row  (row)   : [ OK (grow) | Cancel (grow) ]
struct LayoutDemo {
    std::shared_ptr<og::Window> window;
    std::shared_ptr<og::Box> root;
    std::shared_ptr<og::Box> row;
    std::shared_ptr<og::Button> ok;
    std::shared_ptr<og::Button> cancel;
    std::shared_ptr<og::Button> quit;

    LayoutDemo() {
        window = std::make_shared<og::Window>("Flexbox Layout");
        window->setSize({360, 220});

        root = std::make_shared<og::Box>();
        root->layout().direction = og::FlexDirection::Column;
        root->layout().gap = 10;
        window->addChild(root);

        auto title = std::make_shared<og::Label>("Flexbox demo");
        root->addChild(title);

        row = std::make_shared<og::Box>();
        row->layout().direction = og::FlexDirection::Row;
        row->layout().gap = 10;
        root->addChild(row);
        root->layout().item(*row).grow = 1; // row takes the remaining height

        ok = std::make_shared<og::Button>("OK");
        cancel = std::make_shared<og::Button>("Cancel");
        row->addChild(ok);
        row->addChild(cancel);
        row->layout().item(*ok).grow = 1;
        row->layout().item(*cancel).grow = 1;

        quit = std::make_shared<og::Button>("Quit");
        root->addChild(quit);
    }
};

} // namespace

int main(int argc, char** argv) {
    og::Application app;
    LayoutDemo demo;
    app.addWindow(demo.window);
    demo.quit->clicked.connect([&app] { app.quit(0); });
    demo.window->closed.connect([&app] { app.quit(0); });

    const bool selfTest = (argc > 1 && std::string(argv[1]) == "--self-test");
    if (selfTest) {
        // Size the root box after children are added so onResize lays out the
        // whole tree (nested boxes layout their own children recursively).
        demo.root->setGeometry({0, 0, 360, 220});

        const bool ok = (demo.quit->geometry() == og::Rect(0, 192, 360, 28)) &&
                        (demo.ok->geometry() == og::Rect(0, 0, 159, 156)) &&
                        (demo.cancel->geometry() == og::Rect(169, 0, 191, 156));
        std::printf("layout self-test: %s\n", ok ? "OK" : "FAIL");
        return ok ? 0 : 1;
    }

    demo.root->setGeometry({0, 0, 360, 220});
    demo.window->showNative();
    return app.exec();
}
