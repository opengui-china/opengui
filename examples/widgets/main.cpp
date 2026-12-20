#include <og/application.hpp>
#include <og/event_loop.hpp>
#include <og/window.hpp>
#include <og/widgets/basics/label.hpp>
#include <og/widgets/containers/box.hpp>
#include <og/widgets/containers/toolbar.hpp>
#include <og/widgets/dialogs/dialog.hpp>
#include <og/widgets/views/list.hpp>
#include <og/widgets/views/menu.hpp>
#include <og/widgets/views/table.hpp>
#include <og/widgets/views/tree.hpp>
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>

namespace {

// Builds a window exercising every P3 control: MenuBar / ToolBar / ListView /
// TableView / TreeView / Dialog.
struct WidgetsDemo {
    std::shared_ptr<og::Window> window;
    std::shared_ptr<og::Box> root;
    std::shared_ptr<og::MenuBar> menubar;
    std::shared_ptr<og::ToolBar> toolbar;
    std::shared_ptr<og::ListView> list;
    std::shared_ptr<og::TableView> table;
    std::shared_ptr<og::TreeView> tree;
    std::shared_ptr<og::Label> status;
    std::shared_ptr<og::Dialog> dialog;

    WidgetsDemo() {
        window = std::make_shared<og::Window>("opengui widgets");
        window->setSize({760, 480});

        root = std::make_shared<og::Box>();
        root->layout().direction = og::FlexDirection::Column;
        window->addChild(root);

        menubar = std::make_shared<og::MenuBar>();
        auto file = menubar->addMenu("File");
        file->addItem("Open");
        file->addSeparator();
        file->addItem("Exit");
        menubar->addMenu("Edit");
        root->addChild(menubar);

        toolbar = std::make_shared<og::ToolBar>();
        auto about = toolbar->addAction("About");
        toolbar->addAction("Clear");
        root->addChild(toolbar);

        auto content = std::make_shared<og::Box>();
        content->layout().direction = og::FlexDirection::Row;
        content->layout().gap = 8;
        root->addChild(content);
        root->layout().item(*content).grow = 1;

        list = std::make_shared<og::ListView>();
        list->addItem("Red");
        list->addItem("Green");
        list->addItem("Blue");
        list->setCurrent(0);
        content->addChild(list);
        content->layout().item(*list).grow = 1;

        table = std::make_shared<og::TableView>();
        table->setColumnCount(2);
        table->setRowCount(3);
        table->setColumnHeader(0, "Key");
        table->setColumnHeader(1, "Value");
        table->setItem(0, 0, "name");
        table->setItem(0, 1, "og");
        table->setItem(1, 0, "lang");
        table->setItem(1, 1, "C++20");
        table->setCurrentCell(0, 0);
        content->addChild(table);
        content->layout().item(*table).grow = 1;

        tree = std::make_shared<og::TreeView>();
        auto rootItem = tree->addRootItem("Root");
        auto a = rootItem->addChild("A");
        rootItem->addChild("B");
        a->addChild("A1");
        tree->expand(rootItem);
        content->addChild(tree);
        content->layout().item(*tree).grow = 1;

        status = std::make_shared<og::Label>("Ready");
        root->addChild(status);

        list->selectionChanged.connect([this] {
            status->setText("list: " + list->currentText());
        });
        table->currentCellChanged.connect([this] {
            status->setText("cell: " + std::to_string(table->currentRow()) + "," +
                            std::to_string(table->currentColumn()));
        });
        about->clicked.connect([this] { openDialog(); });

        root->setGeometry(og::Rect{{0, 0}, window->size()});
    }

    void openDialog() {
        dialog = std::make_shared<og::Dialog>("About");
        dialog->setMessage("opengui P3 controls demo");
        dialog->accepted.connect([this] { status->setText("dialog: accepted"); });
        dialog->rejected.connect([this] { status->setText("dialog: rejected"); });
        if (window->isNative()) dialog->showNative();
        else dialog->show();
    }
};

} // namespace

int main(int argc, char** argv) {
    og::Application app;
    WidgetsDemo demo;
    app.addWindow(demo.window);
    demo.window->closed.connect([&app] { app.quit(0); });

    const bool selfTest = (argc > 1 && std::string(argv[1]) == "--self-test");
    if (selfTest) {
        demo.window->show();

        const bool ok = (demo.list->count() == 3) &&
                        (demo.table->columnCount() == 2) &&
                        (demo.table->rowCount() == 3) &&
                        (demo.tree->rootItems().size() == 1) &&
                        (demo.menubar->menus().size() == 2) &&
                        (demo.toolbar->childCount() == 2);

        // Dialog accept path.
        int accepted = 0;
        demo.openDialog();
        demo.dialog->accepted.connect([&] { ++accepted; });
        demo.dialog->accept();
        const bool dialogOk = (accepted == 1);

        demo.window->render();
        demo.window->frame().savePpm("widgets.ppm");

        std::printf("widgets self-test: %s dialog=%s\n",
                    ok ? "OK" : "FAIL", dialogOk ? "OK" : "FAIL");
        return (ok && dialogOk) ? 0 : 1;
    }

    demo.window->showNative();
    return app.exec();
}
