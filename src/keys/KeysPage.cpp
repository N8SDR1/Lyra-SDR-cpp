// Lyra — Settings → Keyboard page.  See KeysPage.h.

#include "keys/KeysPage.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace lyra::keys {

using lyra::midi::Action;
using lyra::midi::Kind;

KeyBox::KeyBox(QWidget *parent) : QLineEdit(parent) {
    setReadOnly(true);
    setPlaceholderText(tr("Click here, then press the key"));
    setContextMenuPolicy(Qt::NoContextMenu);
}

void KeyBox::setKey(QKeyCombination k) {
    key_ = k;
    setText(keyName(k));
}

bool KeyBox::event(QEvent *e) {
    if (e->type() == QEvent::ShortcutOverride) { e->accept(); return true; }
    if (e->type() == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent *>(e);
        const QKeyCombination k = KeyShortcuts::comboOf(ke);
        const int c = k.key();
        // Tab and Esc keep working the dialog; a modifier alone is not done yet.
        if (c != Qt::Key_Tab && c != Qt::Key_Backtab && c != Qt::Key_Escape
            && c != Qt::Key_Shift && c != Qt::Key_Control && c != Qt::Key_Alt
            && c != Qt::Key_AltGr && c != Qt::Key_Meta) {
            if (!ke->isAutoRepeat()) emit keyPressed(k);
            e->accept();
            return true;
        }
    }
    return QLineEdit::event(e);
}

KeysPage::KeysPage(KeyShortcuts *k, std::function<bool()> spaceIsPtt, QWidget *parent)
    : QWidget(parent), k_(k), spaceIsPtt_(std::move(spaceIsPtt))
{
    auto *root = new QVBoxLayout(this);
    auto *intro = new QLabel(tr(
        "Give any key a job. This also works with shortcut pads that send "
        "keyboard keys. Lyra has to be the window in front."), this);
    intro->setWordWrap(true);
    root->addWidget(intro);
    enable_ = new QCheckBox(tr("Use my keyboard shortcuts"), this);
    enable_->setChecked(k_->enabled());
    root->addWidget(enable_);

    auto *box = new QGroupBox(tr("Shortcuts"), this);
    auto *lay = new QVBoxLayout(box);
    table_ = new QTableWidget(0, 2, box);
    table_->setHorizontalHeaderLabels({tr("Key"), tr("What it does")});
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->verticalHeader()->setVisible(false);
    table_->setColumnWidth(0, 180);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table_->setMinimumHeight(230);
    lay->addWidget(table_);

    auto *form = new QFormLayout;
    key_ = new KeyBox(box);
    key_->setMaximumWidth(260);
    form->addRow(tr("Key:"), key_);
    note_ = new QLabel(box);
    note_->setWordWrap(true);
    note_->setStyleSheet(QStringLiteral("QLabel{color:#efb340;}"));
    form->addRow(QString(), note_);
    action_ = new QComboBox(box);
    action_->setMaxVisibleItems(24);
    for (const Action &a : lyra::midi::actions())
        if (usableAction(a)) action_->addItem(a.name, a.id);
    form->addRow(tr("What it does:"), action_);
    argLabel_ = new QLabel(tr("Setting:"), box);
    arg_ = new QLineEdit(box);
    form->addRow(argLabel_, arg_);
    dirLabel_ = new QLabel(tr("Direction:"), box);
    dir_ = new QComboBox(box);
    dir_->addItem(tr("Up"), false);
    dir_->addItem(tr("Down"), true);
    form->addRow(dirLabel_, dir_);
    valueLabel_ = new QLabel(tr("Set it to:"), box);
    value_ = new QDoubleSpinBox(box);
    form->addRow(valueLabel_, value_);
    lay->addLayout(form);

    auto *row = new QHBoxLayout;
    auto *add = new QPushButton(tr("Add as new"), box);
    update_ = new QPushButton(tr("Save changes to selected"), box);
    remove_ = new QPushButton(tr("Remove selected"), box);
    row->addWidget(add);
    row->addWidget(update_);
    row->addWidget(remove_);
    row->addStretch(1);
    lay->addLayout(row);
    root->addWidget(box);

    auto *fixed = new QLabel(tr(
        "<b>Keys Lyra already uses:</b> Space = transmit (if turned on), "
        "arrows = tune 1 kHz / 10 Hz, F1-F12 = CW macros and voice clips, "
        "Ctrl+1 / Ctrl+2 = RX1 / RX2, Ctrl+L = lock panels, "
        "Ctrl+comma = Settings.<br>"
        "While you type in a text box, only F-keys work as shortcuts."), this);
    fixed->setWordWrap(true);
    fixed->setStyleSheet(QStringLiteral("QLabel{color:#8fa6ba;}"));
    root->addWidget(fixed);
    root->addStretch(1);

    connect(enable_, &QCheckBox::toggled, k_, &KeyShortcuts::setEnabled);
    connect(key_, &KeyBox::keyPressed, this, [this](QKeyCombination c) {
        key_->setKey(c);
        showNote();
    });
    connect(action_, &QComboBox::activated, this, [this](int) {
        arg_->clear();
        syncForm();
        showNote();
    });
    connect(table_, &QTableWidget::itemSelectionChanged, this, [this]() {
        const int r = table_->currentRow();
        const bool ok = r >= 0 && r < k_->shortcuts().size()
                        && !table_->selectedItems().isEmpty();
        update_->setEnabled(ok);
        remove_->setEnabled(ok);
        if (!ok) return;
        const Shortcut s = k_->shortcuts()[r];
        key_->setKey(s.key);
        action_->setCurrentIndex(qMax(0, action_->findData(s.action)));
        syncForm();
        arg_->setText(s.arg);
        dir_->setCurrentIndex(s.down ? 1 : 0);
        value_->setValue(s.value);
        showNote();
    });
    connect(add, &QPushButton::clicked, this, [this]() {
        Shortcut s;
        if (!readForm(-1, &s)) return;
        auto l = k_->shortcuts();
        l.append(s);
        k_->setShortcuts(l);
        refreshTable(int(l.size()) - 1);
    });
    connect(update_, &QPushButton::clicked, this, [this]() {
        const int r = table_->currentRow();
        auto l = k_->shortcuts();
        Shortcut s;
        if (r < 0 || r >= l.size() || !readForm(r, &s)) return;
        l[r] = s;
        k_->setShortcuts(l);
        refreshTable(r);
    });
    connect(remove_, &QPushButton::clicked, this, [this]() {
        const int r = table_->currentRow();
        auto l = k_->shortcuts();
        if (r < 0 || r >= l.size()) return;
        l.removeAt(r);
        k_->setShortcuts(l);
        refreshTable(qMin(r, int(l.size()) - 1));
    });
    refreshTable();
    syncForm();
    showNote();
}

bool KeysPage::readForm(int replacing, Shortcut *out)
{
    const QKeyCombination k = key_->key();
    if (k.key() == Qt::Key_unknown && key_->text().isEmpty()) {
        QMessageBox::information(this, tr("Keyboard shortcut"),
            tr("Click in the Key box first, then press the key you want."));
        key_->setFocus();
        return false;
    }
    const QString why = KeyShortcuts::refusal(k, spaceIsPtt_ && spaceIsPtt_());
    if (!why.isEmpty()) {
        QMessageBox::information(this, tr("Keyboard shortcut"), why);
        return false;
    }
    const auto &l = k_->shortcuts();
    for (int i = 0; i < l.size(); ++i)
        if (i != replacing && l[i].key == k) {
            QMessageBox::information(this, tr("Keyboard shortcut"),
                tr("%1 is already in your list. Change or remove that one "
                   "first.").arg(keyName(k)));
            return false;
        }
    out->key    = k;
    out->action = action_->currentData().toString();
    out->arg    = arg_->text().trimmed();
    out->down   = dir_->currentData().toBool();
    out->value  = value_->value();
    return true;
}

void KeysPage::showNote()
{
    QStringList t;
    const QKeyCombination k = key_->key();
    if (!key_->text().isEmpty() || k.key() != Qt::Key_unknown) {
        const QString why = KeyShortcuts::refusal(k, spaceIsPtt_ && spaceIsPtt_());
        const QString now = KeyShortcuts::builtInUse(k);
        if (!why.isEmpty()) t << why;
        else if (!now.isEmpty())
            t << tr("This key normally %1. Your shortcut replaces that.").arg(now);
    }
    const QString a = action_->currentData().toString();
    if (a == QLatin1String("ptt") || a == QLatin1String("mox")
        || a == QLatin1String("tune") || a == QLatin1String("two_tone"))
        t << tr("This key will make the radio transmit.");
    note_->setText(t.join(QStringLiteral("  ")));
    note_->setVisible(!t.isEmpty());
}

void KeysPage::syncForm()
{
    const Action *a = lyra::midi::findAction(action_->currentData().toString());
    if (!a) return;
    const bool hasArg = !a->argHint.isEmpty();
    argLabel_->setVisible(hasArg);
    arg_->setVisible(hasArg);
    arg_->setPlaceholderText(QString(a->argHint).replace(
        QStringLiteral("per click"), tr("per press")));
    const bool wheel = a->kind == Kind::Wheel;
    dirLabel_->setVisible(wheel);
    dir_->setVisible(wheel);
    const bool knob = a->kind == Kind::Knob;
    valueLabel_->setVisible(knob);
    value_->setVisible(knob);
    if (knob) {
        value_->setRange(std::min(a->min, a->max), std::max(a->min, a->max));
        value_->setDecimals(a->id == QLatin1String("zoom") ? 1 : 0);
    }
}

void KeysPage::refreshTable(int select)
{
    {
        const QSignalBlocker b(table_);
        const auto &l = k_->shortcuts();
        table_->setRowCount(int(l.size()));
        for (int r = 0; r < l.size(); ++r) {
            const Shortcut &s = l[r];
            const Action *a = lyra::midi::findAction(s.action);
            QString does = a ? a->name : s.action;
            if (a && a->kind == Kind::Wheel)
                does += QStringLiteral(": ") + (s.down ? tr("down") : tr("up"));
            if (a && a->kind == Kind::Knob)
                does += QStringLiteral(": ") + QString::number(s.value);
            if (!s.arg.isEmpty())
                does += a && a->kind == Kind::Wheel
                            ? QStringLiteral(" (%1)").arg(s.arg)
                            : QStringLiteral(": ") + s.arg;
            table_->setItem(r, 0, new QTableWidgetItem(keyName(s.key)));
            table_->setItem(r, 1, new QTableWidgetItem(does));
        }
        table_->clearSelection();
        table_->setCurrentCell(-1, -1);
    }
    update_->setEnabled(false);
    remove_->setEnabled(false);
    if (select >= 0 && select < table_->rowCount()) table_->selectRow(select);
}

} // namespace lyra::keys
