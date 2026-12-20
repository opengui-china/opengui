#include <og/application.hpp>
#include <og/event_loop.hpp>
#include <og/render/painter.hpp>
#include <og/theme/theme.hpp>
#include <og/window.hpp>
#include <og/widgets/basics/label.hpp>
#include <og/widgets/containers/box.hpp>
#include <og/widgets/containers/toolbar.hpp>
#include <og/widgets/dialogs/dialog.hpp>
#include <og/widgets/views/list.hpp>
#include <og/widgets/views/menu.hpp>
#include <og/widgets/views/table.hpp>
#include <og/widgets/views/tree.hpp>
#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <utility>

namespace {

// A flat colored region used to separate the main layout areas. It is a plain
// Widget (no layout): the demo positions children explicitly in layout().
class Panel : public og::Widget {
public:
    og::Color background{0x25, 0x25, 0x26};
    og::Color border{0x3C, 0x3C, 0x3C};
    bool drawBorder = false;

    const char* typeName() const override { return "Panel"; }

protected:
    void paint(og::Painter& p) override {
        const og::Rect r{{0, 0}, size()};
        p.setFillColor(background);
        p.fillRect(r);
        if (drawBorder) {
            p.setStrokeColor(border);
            p.setStrokeWidth(1.0f);
            p.drawRect(r);
        }
    }
};

// A Window that reports geometry changes so the demo can relayout its children.
class StudioWindow : public og::Window {
public:
    using og::Window::Window;
    std::function<void(og::Size)> onLayout;

protected:
    using og::Window::onResize;
    void onResize(og::ResizeEvent&) override {
        if (onLayout) onLayout(size());
    }
};

// The whole "modern" three-pane studio: menu bar, tool bar, navigator tree,
// data grid, recent list, status bar, plus light/dark switching and dialogs.
struct Studio {
    std::shared_ptr<StudioWindow> window;
    std::shared_ptr<og::MenuBar> menubar;
    std::shared_ptr<og::ToolBar> toolbar;
    std::shared_ptr<og::Button> themeButton;

    std::shared_ptr<Panel> sidebar;
    std::shared_ptr<Panel> mainPanel;
    std::shared_ptr<Panel> rightPanel;
    std::shared_ptr<Panel> statusPanel;

    std::shared_ptr<og::Box> sidebarBox;
    std::shared_ptr<og::Box> rightBox;

    std::shared_ptr<og::TreeView> tree;
    std::shared_ptr<og::TableView> table;
    std::shared_ptr<og::ListView> recent;
    std::shared_ptr<og::Label> status;

    std::function<void()> onQuit;
    std::shared_ptr<og::Dialog> dialog;
    bool dark = true;

    Studio() {
        window = std::make_shared<StudioWindow>("OpenGUI Studio");
        window->setSize({900, 600});

        buildMenubar();
        buildToolbar();
        buildPanels();

        auto sw = window;
        sw->onLayout = [this](og::Size s) { layout(s); };
        layout({900, 600});
        applyTheme(true);
        setStatus("Ready");
    }

    void buildMenubar() {
        menubar = std::make_shared<og::MenuBar>();
        window->addChild(menubar);

        auto file = menubar->addMenu("File");
        auto newItem = file->addItem("New");
        file->addItem("Open");
        file->addSeparator();
        auto exitItem = file->addItem("Exit");

        auto view = menubar->addMenu("View");
        auto darkItem = view->addItem("Dark theme");
        auto lightItem = view->addItem("Light theme");

        auto help = menubar->addMenu("Help");
        auto aboutItem = help->addItem("About");

        newItem->triggered.connect([this] { showDialog("New Project", "Create a new project?"); });
        exitItem->triggered.connect([this] { if (onQuit) onQuit(); });
        darkItem->triggered.connect([this] { applyTheme(true); });
        lightItem->triggered.connect([this] { applyTheme(false); });
        aboutItem->triggered.connect([this] {
            showDialog("About OpenGUI Studio", "A modern demo UI built with OpenGUI.");
        });
    }

    void buildToolbar() {
        toolbar = std::make_shared<og::ToolBar>();
        window->addChild(toolbar);

        auto newAction = toolbar->addAction("New");
        auto openAction = toolbar->addAction("Open");
        auto aboutAction = toolbar->addAction("About");
        themeButton = toolbar->addAction("Light");

        newAction->clicked.connect([this] { showDialog("New Project", "Create a new project?"); });
        openAction->clicked.connect([this] { setStatus("Open file dialog (not implemented)"); });
        aboutAction->clicked.connect([this] {
            showDialog("About OpenGUI Studio", "A modern demo UI built with OpenGUI.");
        });
        themeButton->clicked.connect([this] { applyTheme(!dark); });
    }

    void buildPanels() {
        sidebar = std::make_shared<Panel>();
        mainPanel = std::make_shared<Panel>();
        rightPanel = std::make_shared<Panel>();
        statusPanel = std::make_shared<Panel>();
        statusPanel->drawBorder = true;
        window->addChild(sidebar);
        window->addChild(mainPanel);
        window->addChild(rightPanel);
        window->addChild(statusPanel);

        // Sidebar: section title + navigator tree.
        sidebarBox = std::make_shared<og::Box>();
        sidebarBox->layout().direction = og::FlexDirection::Column;
        sidebarBox->layout().gap = 8;
        sidebar->addChild(sidebarBox);
        auto navLabel = std::make_shared<og::Label>("Navigator");
        sidebarBox->addChild(navLabel);

        tree = std::make_shared<og::TreeView>();
        sidebarBox->addChild(tree);
        sidebarBox->layout().item(*tree).grow = 1;

        auto src = tree->addRootItem("src");
        auto core = src->addChild("core");
        core->addChild("window.hpp");
        core->addChild("widget.hpp");
        auto widgets = src->addChild("widgets");
        widgets->addChild("list.hpp");
        widgets->addChild("table.hpp");
        widgets->addChild("tree.hpp");
        widgets->addChild("menu.hpp");
        auto examples = tree->addRootItem("examples");
        examples->addChild("studio.cpp");
        examples->addChild("calculator.cpp");
        auto tests = tree->addRootItem("tests");
        tests->addChild("unit");
        tests->addChild("screenshots");
        tree->expand(src);

        // Main: data grid.
        table = std::make_shared<og::TableView>();
        mainPanel->addChild(table);
        table->setColumnCount(3);
        table->setRowCount(6);
        table->setColumnHeader(0, "Name");
        table->setColumnHeader(1, "Type");
        table->setColumnHeader(2, "Size");
        const char* rows[6][3] = {
            {"window.hpp", "Header", "4.2 KB"},
            {"widget.hpp", "Header", "3.8 KB"},
            {"list.hpp", "Header", "2.1 KB"},
            {"table.hpp", "Header", "2.9 KB"},
            {"tree.hpp", "Header", "3.3 KB"},
            {"menu.hpp", "Header", "3.6 KB"},
        };
        for (int r = 0; r < 6; ++r) {
            for (int c = 0; c < 3; ++c) table->setItem(r, c, rows[r][c]);
        }
        table->setCurrentCell(0, 0);

        // Right: section title + recent files list.
        rightBox = std::make_shared<og::Box>();
        rightBox->layout().direction = og::FlexDirection::Column;
        rightBox->layout().gap = 8;
        rightPanel->addChild(rightBox);
        auto recentLabel = std::make_shared<og::Label>("Recent");
        rightBox->addChild(recentLabel);

        recent = std::make_shared<og::ListView>();
        rightBox->addChild(recent);
        rightBox->layout().item(*recent).grow = 1;
        recent->addItem("examples/studio.cpp");
        recent->addItem("src/window.cpp");
        recent->addItem("src/widgets/views/menu.cpp");
        recent->addItem("tests/unit/menu_test.cpp");
        recent->setCurrent(0);

        // Status bar label.
        status = std::make_shared<og::Label>("");
        statusPanel->addChild(status);

        // Interactions.
        tree->selectionChanged.connect([this] {
            if (auto item = tree->currentItem()) setStatus("Navigator: " + item->text());
        });
        table->currentCellChanged.connect([this] {
            setStatus("Cell: " + std::to_string(table->currentRow()) + "," +
                      std::to_string(table->currentColumn()));
        });
        recent->selectionChanged.connect([this] {
            setStatus("Recent: " + recent->currentText());
        });
    }

    void layout(og::Size s) {
        const float pad = 8.0f;
        const float gap = 8.0f;
        const float menuH = 24.0f;
        const float toolH = 36.0f;
        const float statusH = 32.0f;

        menubar->setGeometry({0, 0, s.width, menuH});
        toolbar->setGeometry({0, menuH, s.width, toolH});

        const float contentTop = menuH + toolH + gap;
        const float statusTop = s.height - statusH - pad;
        const float contentH = std::max(0.0f, statusTop - gap - contentTop);

        const float sideW = 200.0f;
        const float rightW = 208.0f;
        const float mainX = pad + sideW + gap;
        const float mainW = std::max(0.0f, s.width - 2.0f * pad - sideW - rightW - 2.0f * gap);
        const float rightX = mainX + mainW + gap;

        sidebar->setGeometry({pad, contentTop, sideW, contentH});
        mainPanel->setGeometry({mainX, contentTop, mainW, contentH});
        rightPanel->setGeometry({rightX, contentTop, rightW, contentH});
        statusPanel->setGeometry({pad, statusTop, s.width - 2.0f * pad, statusH});

        const float ipad = 8.0f;
        sidebarBox->setGeometry({ipad, ipad, sideW - 2.0f * ipad, contentH - 2.0f * ipad});
        rightBox->setGeometry({ipad, ipad, rightW - 2.0f * ipad, contentH - 2.0f * ipad});
        table->setGeometry({ipad, ipad, mainW - 2.0f * ipad, contentH - 2.0f * ipad});
        status->setGeometry({ipad, (statusH - 16.0f) / 2.0f, s.width - 2.0f * pad - 2.0f * ipad, 16.0f});
    }

    void applyTheme(bool useDark) {
        dark = useDark;
        window->setTheme(useDark ? og::Theme::dark() : og::Theme::light());
        const og::Color bg = useDark ? og::Color{0x25, 0x25, 0x26}
                                     : og::Color{0xF3, 0xF3, 0xF3};
        const og::Color bd = useDark ? og::Color{0x3C, 0x3C, 0x3C}
                                     : og::Color{0xD0, 0xD0, 0xD0};
        for (auto* panel : {sidebar.get(), mainPanel.get(), rightPanel.get(), statusPanel.get()}) {
            panel->background = bg;
            panel->border = bd;
        }
        if (themeButton) themeButton->setText(useDark ? "Light" : "Dark");
    }

    void setStatus(std::string text) {
        status->setText(std::move(text));
    }

    void showDialog(std::string title, std::string message) {
        dialog = std::make_shared<og::Dialog>(std::move(title));
        dialog->setMessage(std::move(message));
        dialog->accepted.connect([this] { setStatus("Dialog accepted"); });
        dialog->rejected.connect([this] { setStatus("Dialog rejected"); });
        if (window->isNative()) dialog->showNative();
        else dialog->show();
    }
};

} // namespace

int main(int argc, char** argv) {
    og::Application app;
    Studio studio;
    app.addWindow(studio.window);
    studio.onQuit = [&app] { app.quit(0); };
    studio.window->closed.connect([&app] { app.quit(0); });

    const bool selfTest = (argc > 1 && std::string(argv[1]) == "--self-test");
    if (selfTest) {
        studio.window->show();
        const bool ok = (studio.menubar->menus().size() == 3) &&
                        (studio.toolbar->childCount() == 4) &&
                        (studio.tree->rootItems().size() == 3) &&
                        (studio.table->rowCount() == 6) &&
                        (studio.recent->count() == 4);
        studio.applyTheme(false);
        studio.applyTheme(true);
        studio.window->render();
        studio.window->frame().savePpm("studio.ppm");
        std::printf("studio self-test: %s\n", ok ? "OK" : "FAIL");
        return ok ? 0 : 1;
    }

    studio.window->showNative();
    return app.exec();
}
