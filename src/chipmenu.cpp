#include "chipmenu.h"

#include <QAction>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QMenu>
#include <QSettings>
#include <QSignalBlocker>
#include <QToolBar>
#include <QToolButton>
#include <QWidgetAction>

namespace lyra::ui {

namespace {
QString settingKey(const QString &id, const QString &key) {
    return QStringLiteral("toprow/%1/%2").arg(id, key);
}
}  // namespace

ChipMenu::ChipMenu(const QString &id, const QString &title,
                   const QString &chipQss, QToolBar *bar)
    : QObject(bar), id_(id), title_(title),
      qss_(chipQss + QStringLiteral("QToolButton::menu-indicator{image:none;}")),
      bar_(bar) {
    button_ = new QToolButton(bar);
    button_->setObjectName(QStringLiteral("txDspChip"));
    button_->setPopupMode(QToolButton::InstantPopup);
    button_->setToolButtonStyle(Qt::ToolButtonTextOnly);
    button_->setFocusPolicy(Qt::NoFocus);       // the space bar keys the radio
    button_->setCheckable(true);                // only for the lit look
    button_->setStyleSheet(qss_);
    button_->setToolTip(tr("Click a name to open or close it.  Tick On the row "
                           "to give it its own button up here."));
    menu_ = new QMenu(button_);
    button_->setMenu(menu_);
    // A click on the button must not leave it lit by itself.
    connect(menu_, &QMenu::aboutToShow, this, &ChipMenu::refresh);
    connect(menu_, &QMenu::aboutToHide, this, &ChipMenu::refresh);
    bar_->addWidget(button_);
    refresh();
}

void ChipMenu::add(const QString &key, QToolButton *chip, bool onRowByDefault) {
    Item it;
    it.key    = key;
    it.chip   = chip;
    it.onRow  = QSettings().value(settingKey(id_, key), onRowByDefault).toBool();
    chip->setFocusPolicy(Qt::NoFocus);
    it.rowAct = bar_->addWidget(chip);

    auto *line = new QWidget(menu_);
    auto *h = new QHBoxLayout(line);
    h->setContentsMargins(6, 2, 8, 2);
    h->setSpacing(10);
    it.menuBtn = new QToolButton(line);
    it.menuBtn->setCheckable(true);
    it.menuBtn->setChecked(chip->isChecked());
    it.menuBtn->setText(chip->text());
    it.menuBtn->setToolTip(chip->toolTip());
    it.menuBtn->setStyleSheet(qss_);
    it.menuBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    it.menuBtn->setMinimumWidth(130);
    it.tick = new QCheckBox(tr("On the row"), line);
    it.tick->setChecked(it.onRow);
    h->addWidget(it.menuBtn, 1);
    h->addWidget(it.tick);
    auto *wa = new QWidgetAction(menu_);
    wa->setDefaultWidget(line);
    menu_->addAction(wa);
    it.menuAct = wa;

    connect(it.menuBtn, &QToolButton::clicked, this, [this, key]() {
        menu_->close();
        press(key);
    });
    connect(chip, &QToolButton::toggled, this, &ChipMenu::refresh);
    connect(it.tick, &QCheckBox::toggled, this,
            [this, key](bool on) { setOnRow(key, on); });
    items_.append(it);
    refresh();
}

ChipMenu::Item *ChipMenu::find(const QString &key) {
    for (Item &i : items_)
        if (i.key == key) return &i;
    return nullptr;
}

const ChipMenu::Item *ChipMenu::find(const QString &key) const {
    for (const Item &i : items_)
        if (i.key == key) return &i;
    return nullptr;
}

void ChipMenu::setAvailable(const QString &key, bool available) {
    Item *i = find(key);
    if (!i || i->available == available) return;
    i->available = available;
    refresh();
}

bool ChipMenu::available(const QString &key) const {
    const Item *i = find(key);
    return i && i->available;
}

void ChipMenu::press(const QString &key) {
    const Item *i = find(key);
    if (!i || !i->available) return;
    // Not chip->click(): Qt disables a chip that is off the row, and a
    // disabled button ignores click().
    if (QAction *act = i->chip->defaultAction()) act->trigger();
    else                                         i->chip->toggle();
    refresh();
}

void ChipMenu::setOnRow(const QString &key, bool on) {
    Item *i = find(key);
    if (!i || i->onRow == on) return;
    i->onRow = on;
    QSettings().setValue(settingKey(id_, key), on);
    refresh();
}

bool ChipMenu::onRow(const QString &key) const {
    const Item *i = find(key);
    return i && i->onRow;
}

void ChipMenu::refresh() {
    int open = 0;
    for (Item &i : items_) {
        // The toolbar places its widgets by action, so hide the action: a
        // hidden widget alone would come back or leave a gap.
        i.rowAct->setVisible(i.available && i.onRow);
        i.menuAct->setVisible(i.available);
        const bool lit = i.chip->isChecked();
        i.menuBtn->setChecked(lit);
        const QSignalBlocker b(i.tick);
        i.tick->setChecked(i.onRow);
        if (lit && i.available && !i.onRow) ++open;
    }
    button_->setText(open ? QStringLiteral("%1 (%2) ▾").arg(title_).arg(open)
                          : QStringLiteral("%1 ▾").arg(title_));
    button_->setChecked(open > 0);
}

}  // namespace lyra::ui
