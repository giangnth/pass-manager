#ifndef SECURELINEEDIT_H
#define SECURELINEEDIT_H

#include <QLineEdit>

namespace UI::Widgets {

class SecureLineEdit : public QLineEdit {
    Q_OBJECT

public:
    explicit SecureLineEdit(QWidget *parent = nullptr);
    ~SecureLineEdit() override;

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void clearMemory();
};

} // namespace UI::Widgets

#endif // SECURELINEEDIT_H
