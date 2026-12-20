#pragma once
#include <og/signal.hpp>
#include <og/window.hpp>
#include <memory>
#include <string>

namespace og {

class Box;
class Button;
class Label;

// A top-level dialog window with a message and accept/reject buttons. It is
// non-modal: connect to accepted()/rejected() to observe the user's choice.
class Dialog : public Window {
public:
    Dialog();
    explicit Dialog(std::string title);

    void setMessage(std::string text);
    const std::string& message() const { return message_; }

    void setAcceptText(std::string text);
    void setRejectText(std::string text);

    Signal<> accepted;
    Signal<> rejected;

    void accept();
    void reject();

    // Building the UI needs shared_from_this(), so it is deferred until the
    // dialog is shown rather than done in the constructor.
    void show() override;
    void showNative() override;

    const char* typeName() const override { return "Dialog"; }

protected:
    using Window::onResize; // keep the NativeWindow::Delegate overload visible
    void onResize(ResizeEvent& e) override;

private:
    void buildUi();

    std::shared_ptr<Box> root_;
    std::shared_ptr<Label> messageLabel_;
    std::shared_ptr<Button> acceptButton_;
    std::shared_ptr<Button> rejectButton_;

    std::string message_;
    std::string acceptText_ = "OK";
    std::string rejectText_ = "Cancel";
    bool built_ = false;
};

} // namespace og
