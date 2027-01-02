// Lyra — a drop-down on the top row that holds a group of chips.
//
// Every chip in the group is listed in the menu with an "On the row" tick.
// Ticked: the chip also has its own place on the row.  Unticked: it is only
// in the menu.  The menu button lights up and counts the open ones that are
// not on the row, so nothing open is out of sight.
#pragma once

#include <QList>
#include <QObject>
#include <QString>

class QAction;
class QCheckBox;
class QMenu;
class QToolBar;
class QToolButton;

namespace lyra::ui {

class ChipMenu : public QObject {
    Q_OBJECT
public:
    // Puts the menu button on the toolbar at once.  `id` names the saved ticks.
    ChipMenu(const QString &id, const QString &title, const QString &chipQss,
             QToolBar *bar);

    // Puts `chip` on the toolbar and in the menu.  `key` must not change:
    // the tick is saved under it.
    void add(const QString &key, QToolButton *chip, bool onRowByDefault = true);

    // False = this radio or session has no use for it: off the row and the
    // menu, whatever the tick says.
    void setAvailable(const QString &key, bool available);
    bool available(const QString &key) const;

    // Opens or closes the panel, on the row or not.
    void press(const QString &key);

    void setOnRow(const QString &key, bool on);
    bool onRow(const QString &key) const;

    // Re-reads the chips.  Call it when a chip is changed with its signals off.
    void refresh();

    QToolButton *button() const { return button_; }
    QMenu       *menu() const { return menu_; }

private:
    struct Item {
        QString      key;
        QToolButton *chip      = nullptr;
        QAction     *rowAct    = nullptr;   // the chip's place on the toolbar
        QAction     *menuAct   = nullptr;   // its line in the menu
        QToolButton *menuBtn   = nullptr;
        QCheckBox   *tick      = nullptr;
        bool         onRow     = true;
        bool         available = true;
    };
    Item       *find(const QString &key);
    const Item *find(const QString &key) const;

    QString      id_;
    QString      title_;
    QString      qss_;
    QToolBar    *bar_    = nullptr;
    QToolButton *button_ = nullptr;
    QMenu       *menu_   = nullptr;
    QList<Item>  items_;
};

}  // namespace lyra::ui
