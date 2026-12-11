#ifndef USER_STUDY_TOOL_TOGGLE_SWITCH_H
#define USER_STUDY_TOOL_TOGGLE_SWITCH_H

#include <QAbstractButton>

// A sliding on/off switch with its text to the right. Behaves like a
// checkable button: use isChecked(), setChecked() and toggled().
class ToggleSwitch : public QAbstractButton {
    Q_OBJECT
public:
    explicit ToggleSwitch(const QString &text, QWidget *parent = nullptr);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *event) override;
    // The whole widget, text included, is clickable.
    bool hitButton(const QPoint &pos) const override { return rect().contains(pos); }
};

#endif // USER_STUDY_TOOL_TOGGLE_SWITCH_H
