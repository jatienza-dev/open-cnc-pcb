#pragma once

#include <QWidget>

class QPlainTextEdit;
class QLineEdit;
class ConsolePanel final : public QWidget {
    Q_OBJECT
public:
    explicit ConsolePanel(QWidget* parent = nullptr);
public slots:
    void appendLine(const QString& text);
signals:
    void commandEntered(const QByteArray& command);
private:
    QPlainTextEdit* output_;
    QLineEdit* input_;
};
