// Lyra — Settings → MIDI page.  See MidiPage.h.

#include "midi/MidiPage.h"

#include "midi/MidiController.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

namespace lyra::midi {

MidiPage::MidiPage(MidiController *c, QWidget *parent) : QWidget(parent), c_(c)
{
    auto *root = new QVBoxLayout(this);

    // Controller
    auto *devBox = new QGroupBox(tr("MIDI controller"), this);
    auto *devLay = new QVBoxLayout(devBox);
    enable_ = new QCheckBox(tr("Use a MIDI controller"), devBox);
    enable_->setChecked(c_->enabled());
    devLay->addWidget(enable_);
    auto *devRow = new QHBoxLayout;
    device_ = new QComboBox(devBox);
    device_->setMinimumWidth(260);
    auto *refresh = new QPushButton(tr("Refresh"), devBox);
    status_ = new QLabel(devBox);
    devRow->addWidget(device_);
    devRow->addWidget(refresh);
    devRow->addWidget(status_, 1);
    devLay->addLayout(devRow);
    auto *lights = new QCheckBox(tr("Light the controller's own buttons while their function is on"), devBox);
    lights->setChecked(c_->lights());
    lights->setToolTip(tr("For controllers with lights in their buttons. Lyra sends each "
                          "button's own message back to the controller: "
                          "on = 127, off = 0. Most controllers light up that way. "
                          "Switch it off if yours starts to act strangely."));
    connect(lights, &QCheckBox::toggled, c_, &MidiController::setLights);
    devLay->addWidget(lights);
    auto *note = new QLabel(tr(
        "Only one program can use the controller at a time, so close any other "
        "MIDI program first. If the controller is unplugged while one of its "
        "buttons is transmitting, Lyra drops transmit."), devBox);
    note->setWordWrap(true);
    note->setStyleSheet(QStringLiteral("QLabel{color:#8fa6ba;}"));
    devLay->addWidget(note);
    root->addWidget(devBox);

    // Controls
    auto *mapBox = new QGroupBox(tr("Controls"), this);
    auto *mapLay = new QVBoxLayout(mapBox);
    table_ = new QTableWidget(0, 5, mapBox);
    table_->setHorizontalHeaderLabels({tr("Control"), tr("Type"), tr("Channel"),
                                       tr("Number"), tr("What it does")});
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->verticalHeader()->setVisible(false);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    table_->setMinimumHeight(230);
    mapLay->addWidget(table_);

    auto *form = new QFormLayout;
    learn_ = new QPushButton(tr("Learn"), mapBox);
    learn_->setCheckable(true);
    learn_->setToolTip(tr("Click, then move or press the control you want to set up."));
    type_ = new QComboBox(mapBox);
    type_->addItem(tr("Any"), QStringLiteral("any"));
    type_->addItem(tr("Knob / wheel (CC)"), QStringLiteral("cc"));
    type_->addItem(tr("Button (Note)"), QStringLiteral("note"));
    channel_ = new QComboBox(mapBox);
    channel_->addItem(tr("Any channel"), -1);
    for (int i = 0; i < 16; ++i) channel_->addItem(tr("Channel %1").arg(i + 1), i);
    number_ = new QSpinBox(mapBox);
    number_->setRange(0, 127);
    number_->setPrefix(QStringLiteral("#"));
    auto *ctlRow = new QHBoxLayout;
    ctlRow->addWidget(learn_);
    ctlRow->addWidget(type_);
    ctlRow->addWidget(channel_);
    ctlRow->addWidget(number_);
    ctlRow->addStretch(1);
    form->addRow(tr("Control:"), ctlRow);

    label_ = new QLineEdit(mapBox);
    label_->setPlaceholderText(tr("Your name for this control (optional)"));
    form->addRow(tr("Name:"), label_);

    action_ = new QComboBox(mapBox);
    action_->setMaxVisibleItems(24);
    for (const Action &a : lyra::midi::actions()) action_->addItem(a.name, a.id);
    form->addRow(tr("What it does:"), action_);

    argLabel_ = new QLabel(tr("Setting:"), mapBox);
    arg_ = new QLineEdit(mapBox);
    form->addRow(argLabel_, arg_);

    rangeLabel_ = new QLabel(tr("Range:"), mapBox);
    range_ = new QWidget(mapBox);
    auto *rl = new QHBoxLayout(range_);
    rl->setContentsMargins(0, 0, 0, 0);
    min_ = new QDoubleSpinBox(range_);
    max_ = new QDoubleSpinBox(range_);
    for (auto *s : {min_, max_}) {
        s->setRange(-99999, 99999);
        s->setDecimals(0);
    }
    min_->setPrefix(tr("Min "));
    max_->setPrefix(tr("Max "));
    range_->setToolTip(tr("Swap the two numbers to reverse a knob."));
    rl->addWidget(min_);
    rl->addWidget(max_);
    rl->addStretch(1);
    form->addRow(rangeLabel_, range_);

    wheelLabel_ = new QLabel(tr("Wheel:"), mapBox);
    wheel_ = new QWidget(mapBox);
    auto *wl = new QHBoxLayout(wheel_);
    wl->setContentsMargins(0, 0, 0, 0);
    mode_ = new QComboBox(wheel_);
    mode_->addItem(tr("Sends 1 / 127 (most wheels)"), QStringLiteral("twos"));
    mode_->addItem(tr("Sends 65 / 63"), QStringLiteral("offset"));
    mode_->addItem(tr("Sends 1 / 65"), QStringLiteral("signmag"));
    mode_->setToolTip(tr("If a wheel only tunes one way, try another setting. "
                         "The monitor below shows the values it sends."));
    fast_ = new QCheckBox(tr("Tune faster when spun faster"), wheel_);
    wl->addWidget(mode_);
    wl->addWidget(fast_);
    wl->addStretch(1);
    form->addRow(wheelLabel_, wheel_);
    mapLay->addLayout(form);

    auto *btnRow = new QHBoxLayout;
    auto *add = new QPushButton(tr("Add as new"), mapBox);
    update_ = new QPushButton(tr("Save changes to selected"), mapBox);
    remove_ = new QPushButton(tr("Remove selected"), mapBox);
    auto *layouts = new QPushButton(tr("Layouts"), mapBox);
    auto *menu = new QMenu(layouts);
    menu->addAction(tr("Load CTR2-Max"), this, [this]() {
        QFile f(QStringLiteral(":/data/midi/ctr2-max.json"));
        if (f.open(QIODevice::ReadOnly)) loadFile(f.readAll(), QString());
    });
    menu->addAction(tr("Load Hercules DJControl Compact (starter)"), this, [this]() {
        QFile f(QStringLiteral(":/data/midi/hercules-djcontrol-compact.json"));
        if (f.open(QIODevice::ReadOnly)) loadFile(f.readAll(), QString());
    });
    menu->addSeparator();
    menu->addAction(tr("Import from file…"), this, [this]() {
        const QString p = QFileDialog::getOpenFileName(
            this, tr("Import MIDI layout"), QString(), tr("MIDI layouts (*.json)"));
        if (p.isEmpty()) return;
        QFile f(p);
        if (!f.open(QIODevice::ReadOnly)) {
            QMessageBox::warning(this, tr("Import"),
                tr("The file could not be opened: %1").arg(f.errorString()));
            return;
        }
        loadFile(f.readAll(), QFileInfo(p).completeBaseName());
    });
    menu->addAction(tr("Export to file…"), this, &MidiPage::exportFile);
    layouts->setMenu(menu);
    btnRow->addWidget(add);
    btnRow->addWidget(update_);
    btnRow->addWidget(remove_);
    btnRow->addStretch(1);
    btnRow->addWidget(layouts);
    mapLay->addLayout(btnRow);
    root->addWidget(mapBox);

    // Live monitor
    auto *logBox = new QGroupBox(tr("Monitor: what the controller is sending"), this);
    auto *logLay = new QVBoxLayout(logBox);
    log_ = new QPlainTextEdit(logBox);
    log_->setReadOnly(true);
    log_->setMaximumBlockCount(200);
    log_->setFixedHeight(130);
    logLay->addWidget(log_);
    root->addWidget(logBox);

    auto *credit = new QLabel(tr(
        "MIDI support is based on TciMidi by Anthony, KG4WQP. "
        "Lyra reads TciMidi mapping files."), this);
    credit->setStyleSheet(QStringLiteral("QLabel{color:#8fa6ba;}"));
    root->addWidget(credit);
    root->addStretch(1);

    connect(enable_, &QCheckBox::toggled, this, [this](bool on) {
        // First use with one controller plugged in: just use it.
        if (on && c_->device().isEmpty() && device_->currentIndex() >= 0)
            c_->setDevice(device_->currentData().toString());
        c_->setEnabled(on);
    });
    connect(device_, &QComboBox::activated, this, [this](int i) {
        c_->setDevice(device_->itemData(i).toString());
    });
    connect(refresh, &QPushButton::clicked, c_, &MidiController::scan);
    connect(c_, &MidiController::devicesFound, this, &MidiPage::refreshDevices);
    connect(c_, &MidiController::changed, this, &MidiPage::refreshStatus);
    connect(c_, &MidiController::message, this, [this](const QString &t) {
        if (isVisible()) log_->appendPlainText(t);
    });
    connect(c_, &MidiController::learned, this,
            [this](const QString &type, int ch, int num, int) {
        setLearn(false);
        type_->setCurrentIndex(type_->findData(type));
        channel_->setCurrentIndex(channel_->findData(ch));
        number_->setValue(num);
    });
    connect(learn_, &QPushButton::clicked, this, [this](bool on) { setLearn(on); });
    connect(action_, &QComboBox::activated, this, [this](int) {
        const Action *a = findAction(action_->currentData().toString());
        if (a) { min_->setValue(a->min); max_->setValue(a->max); }
        arg_->clear();
        syncForm();
    });
    connect(arg_, &QLineEdit::textChanged, this, &MidiPage::syncForm);
    connect(table_, &QTableWidget::itemSelectionChanged, this, [this]() {
        const int r = table_->currentRow();
        const bool ok = r >= 0 && r < c_->mappings().size()
                        && !table_->selectedItems().isEmpty();
        update_->setEnabled(ok);
        remove_->setEnabled(ok);
        if (ok) showMapping(c_->mappings()[r]);
    });
    connect(add, &QPushButton::clicked, this, [this]() {
        auto m = c_->mappings();
        m.append(formMapping());
        c_->setMappings(m);
        refreshTable(int(m.size()) - 1);
    });
    connect(update_, &QPushButton::clicked, this, [this]() {
        auto m = c_->mappings();
        const int r = table_->currentRow();
        if (r < 0 || r >= m.size()) return;
        m[r] = formMapping();
        c_->setMappings(m);
        refreshTable(r);
    });
    connect(remove_, &QPushButton::clicked, this, [this]() {
        auto m = c_->mappings();
        const int r = table_->currentRow();
        if (r < 0 || r >= m.size()) return;
        m.removeAt(r);
        c_->setMappings(m);
        refreshTable(qMin(r, int(m.size()) - 1));
    });

    refreshDevices();
    c_->scan();
    refreshTable();
    showMapping(Mapping{});
}

void MidiPage::hideEvent(QHideEvent *e)
{
    setLearn(false);
    QWidget::hideEvent(e);
}

void MidiPage::setLearn(bool on)
{
    if (on && !c_->isOpen()) {
        QMessageBox::information(this, tr("Learn"),
            tr("Connect a controller first: tick \"Use a MIDI controller\" and "
               "choose it from the list."));
        on = false;
    }
    learn_->setChecked(on);
    learn_->setText(on ? tr("Move or press a control…") : tr("Learn"));
    c_->setLearning(on);
}

void MidiPage::refreshDevices()
{
    const QSignalBlocker b(device_);
    device_->clear();
    const QStringList &found = c_->found();
    for (const QString &n : found)
        if (!n.isEmpty() && device_->findData(n) < 0) device_->addItem(n, n);
    const QString saved = c_->device();
    if (!saved.isEmpty() && device_->findData(saved) < 0)
        device_->addItem(c_->scanned() ? tr("%1 (not connected)").arg(saved) : saved, saved);
    device_->setCurrentIndex(saved.isEmpty() ? (device_->count() ? 0 : -1)
                                             : device_->findData(saved));
    device_->setPlaceholderText(c_->scanned() ? tr("No MIDI controller found")
                                              : tr("Looking for MIDI controllers…"));
    refreshStatus();
}

void MidiPage::refreshStatus()
{
    status_->setText(c_->statusText());
    status_->setStyleSheet(c_->isOpen() ? QStringLiteral("QLabel{color:#4caf50;}")
                                        : QStringLiteral("QLabel{color:#efb340;}"));
    const QSignalBlocker b(enable_);
    enable_->setChecked(c_->enabled());
}

void MidiPage::refreshTable(int select)
{
    {
        const QSignalBlocker b(table_);
        const auto &maps = c_->mappings();
        table_->setRowCount(int(maps.size()));
        for (int r = 0; r < maps.size(); ++r) {
            const Mapping &m = maps[r];
            const Action *a = findAction(m.action);
            QString does = a ? a->name : m.action;
            if (a && !a->argHint.isEmpty() && !m.arg.isEmpty())
                does += QStringLiteral(": ") + m.arg;
            const QString type = m.type == QLatin1String("cc") ? tr("CC")
                : m.type == QLatin1String("note") ? tr("Note") : tr("Any");
            const QStringList cells = {
                m.label, type,
                m.channel < 0 ? tr("Any") : QString::number(m.channel + 1),
                QString::number(m.number), does};
            for (int col = 0; col < cells.size(); ++col)
                table_->setItem(r, col, new QTableWidgetItem(cells[col]));
        }
        table_->clearSelection();
        table_->setCurrentCell(-1, -1);
    }
    update_->setEnabled(false);
    remove_->setEnabled(false);
    if (select >= 0 && select < table_->rowCount()) table_->selectRow(select);
}

void MidiPage::showMapping(const Mapping &m)
{
    label_->setText(m.label);
    type_->setCurrentIndex(qMax(0, type_->findData(m.type)));
    channel_->setCurrentIndex(qMax(0, channel_->findData(m.channel)));
    number_->setValue(m.number);
    action_->setCurrentIndex(qMax(0, action_->findData(m.action)));
    arg_->setText(m.arg);
    min_->setValue(m.min);
    max_->setValue(m.max);
    mode_->setCurrentIndex(qMax(0, mode_->findData(m.mode)));
    fast_->setChecked(m.fast);
    syncForm();
}

Mapping MidiPage::formMapping() const
{
    Mapping m;
    m.label   = label_->text().trimmed();
    m.type    = type_->currentData().toString();
    m.channel = channel_->currentData().toInt();
    m.number  = number_->value();
    m.action  = action_->currentData().toString();
    m.arg     = arg_->text().trimmed();
    m.min     = min_->value();
    m.max     = max_->value();
    m.mode    = mode_->currentData().toString();
    m.fast    = fast_->isChecked();
    return m;
}

void MidiPage::syncForm()
{
    const Action *a = findAction(action_->currentData().toString());
    if (!a) return;
    const bool hasArg = !a->argHint.isEmpty();
    argLabel_->setVisible(hasArg);
    arg_->setVisible(hasArg);
    arg_->setPlaceholderText(a->argHint);
    const bool range = (a->kind == Kind::Knob)
        || (a->id == QLatin1String("raw") && arg_->text().contains(QLatin1String("{s}")));
    rangeLabel_->setVisible(range);
    range_->setVisible(range);
    const bool wheel = a->kind == Kind::Wheel;
    wheelLabel_->setVisible(wheel);
    wheel_->setVisible(wheel);
}

void MidiPage::loadFile(const QByteArray &json, const QString &fallbackName)
{
    const MappingFile f = parseMappingFile(json);
    if (!f.error.isEmpty()) {
        QMessageBox::warning(this, tr("MIDI layout"), f.error);
        return;
    }
    QString text = tr("Load \"%1\" (%2 controls)?")
        .arg(f.name.isEmpty() ? fallbackName : f.name).arg(f.mappings.size());
    if (!f.author.isEmpty()) text += QStringLiteral("\n") + tr("By %1").arg(f.author);
    if (!f.notes.isEmpty())  text += QStringLiteral("\n\n") + f.notes;
    if (!f.skipped.isEmpty())
        text += QStringLiteral("\n\n") + tr("Skipped: %1").arg(
            f.skipped.mid(0, 5).join(QStringLiteral("; ")));
    // A shared file can carry commands that transmit: say so before loading.
    int keys = 0;
    for (const Mapping &m : f.mappings)
        if (m.action == QLatin1String("ptt") || m.action == QLatin1String("mox")
            || m.action == QLatin1String("tune")
            || m.arg.startsWith(QLatin1String("trx:"), Qt::CaseInsensitive)
            || m.arg.startsWith(QLatin1String("tune:"), Qt::CaseInsensitive))
            ++keys;
    if (keys)
        text += QStringLiteral("\n\n")
             + tr("%1 of these controls can make the radio transmit.").arg(keys);
    if (!c_->mappings().isEmpty())
        text += QStringLiteral("\n\n")
             + tr("This replaces the %1 controls you have now.").arg(c_->mappings().size());
    if (QMessageBox::question(this, tr("MIDI layout"), text,
                              QMessageBox::Yes | QMessageBox::Cancel)
        != QMessageBox::Yes)
        return;
    c_->setMappings(f.mappings);
    refreshTable();
}

void MidiPage::exportFile()
{
    const QString p = QFileDialog::getSaveFileName(
        this, tr("Export MIDI layout"), QStringLiteral("Lyra MIDI layout.json"),
        tr("MIDI layouts (*.json)"));
    if (p.isEmpty()) return;
    QSaveFile f(p);
    const QByteArray json =
        writeMappingFile(c_->mappings(), QFileInfo(p).completeBaseName());
    if (!f.open(QIODevice::WriteOnly) || f.write(json) != json.size() || !f.commit())
        QMessageBox::warning(this, tr("Export"),
            tr("The file could not be saved: %1").arg(f.errorString()));
}

} // namespace lyra::midi
