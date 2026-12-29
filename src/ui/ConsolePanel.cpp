#include "ConsolePanel.h"

#include <QPlainTextEdit>
#include <QLineEdit>
#include <QVBoxLayout>

ConsolePanel::ConsolePanel(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(2, 2, 2, 2);
    output_ = new QPlainTextEdit(this);
    output_->setReadOnly(true);
    output_->setMaximumBlockCount(4000);
    input_ = new QLineEdit(this);
    input_->setPlaceholderText(QStringLiteral("Enter a GRBL command, e.g. $$"));
    layout->addWidget(output_, 1); layout->addWidget(input_);
    connect(input_, &QLineEdit::returnPressed, this, [this] {
        const QString command = input_->text().trimmed();
        if (command.isEmpty()) return;
        appendLine(QStringLiteral("> %1").arg(command));
        emit commandEntered((command + QLatin1Char('\n')).toUtf8());
        input_->clear();
    });
}
void ConsolePanel::appendLine(const QString& text) { output_->appendPlainText(text); }
