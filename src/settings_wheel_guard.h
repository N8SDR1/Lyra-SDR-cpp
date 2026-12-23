// Lyra — keeps the mouse wheel from changing settings by accident.
//
// Scrolling a Settings page carries the pointer across drop-downs, number
// boxes and sliders, and Qt lets each of them take the wheel.  With this
// guard installed on the application, inside <root> (and dialogs opened
// from it):
//   * a closed drop-down never changes with the wheel (its open list still
//     scrolls normally)
//   * number boxes and sliders use the wheel only after they were clicked
//   * otherwise the wheel scrolls the page
//
// No Q_OBJECT: it has no signals or slots.

#pragma once

#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QEvent>
#include <QObject>
#include <QScrollBar>
#include <QWidget>

namespace lyra::ui {

class SettingsWheelGuard : public QObject {
public:
    explicit SettingsWheelGuard(QWidget *root)
        : QObject(root), root_(root) {}

protected:
    bool eventFilter(QObject *o, QEvent *e) override
    {
        const bool wheel = e->type() == QEvent::Wheel;
        if ((!wheel && e->type() != QEvent::Polish) || !o->isWidgetType())
            return false;
        auto *w = static_cast<QWidget *>(o);

        const bool combo = qobject_cast<QComboBox *>(w) != nullptr;
        const bool value = qobject_cast<QAbstractSpinBox *>(w)
            || (qobject_cast<QAbstractSlider *>(w)
                && !qobject_cast<QScrollBar *>(w));
        if ((!combo && !value) || !insideRoot(w))
            return false;

        if (!wheel) {
            // By default the wheel alone gives a number box the focus, before
            // any filter runs.  Only a click or Tab may select it here.
            if (w->focusPolicy() == Qt::WheelFocus)
                w->setFocusPolicy(Qt::StrongFocus);
            return false;
        }
        if (value && w->hasFocus())
            return false;
        // Unaccepted: Qt offers the wheel to the parent, so the page under
        // the pointer scrolls.
        e->ignore();
        return true;
    }

private:
    bool insideRoot(const QWidget *w) const
    {
        for (; w; w = w->parentWidget())
            if (w == root_)
                return true;
        return false;
    }

    QWidget *root_;
};

} // namespace lyra::ui
