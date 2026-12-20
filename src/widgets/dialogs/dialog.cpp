#include <og/widgets/dialogs/dialog.hpp>
#include <og/widgets/basics/button.hpp>
#include <og/widgets/basics/label.hpp>
#include <og/widgets/containers/box.hpp>
#include <utility>

namespace og {

Dialog::Dialog() : Dialog(std::string{}) {}

Dialog::Dialog(std::string title) : Window(std::move(title)) {
    setSize({360, 160});
}

void Dialog::buildUi() {
    if (built_) return;
    built_ = true;

    root_ = std::make_shared<Box>();
    root_->layout().direction = FlexDirection::Column;
    root_->layout().gap = 12;
    addChild(root_);

    messageLabel_ = std::make_shared<Label>(message_);
    root_->addChild(messageLabel_);
    root_->layout().item(*messageLabel_).grow = 1;

    auto buttons = std::make_shared<Box>();
    buttons->layout().direction = FlexDirection::Row;
    buttons->layout().justify = FlexJustify::End;
    buttons->layout().gap = 8;
    root_->addChild(buttons);

    rejectButton_ = std::make_shared<Button>(rejectText_);
    rejectButton_->clicked.connect([this] { reject(); });
    buttons->addChild(rejectButton_);

    acceptButton_ = std::make_shared<Button>(acceptText_);
    acceptButton_->clicked.connect([this] { accept(); });
    buttons->addChild(acceptButton_);

    root_->setGeometry(Rect{{0, 0}, size()});
}

void Dialog::setMessage(std::string text) {
    message_ = std::move(text);
    if (messageLabel_) messageLabel_->setText(message_);
}

void Dialog::show() {
    buildUi();
    Window::show();
}

void Dialog::showNative() {
    buildUi();
    Window::showNative();
}

void Dialog::setAcceptText(std::string text) {
    acceptText_ = std::move(text);
    if (acceptButton_) acceptButton_->setText(acceptText_);
}

void Dialog::setRejectText(std::string text) {
    rejectText_ = std::move(text);
    if (rejectButton_) rejectButton_->setText(rejectText_);
}

void Dialog::onResize(ResizeEvent&) {
    if (root_) root_->setGeometry(Rect{{0, 0}, size()});
}

void Dialog::accept() {
    accepted.emit();
    close();
}

void Dialog::reject() {
    rejected.emit();
    close();
}

} // namespace og
