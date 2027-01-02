// Lyra — QMainWindow dock shell.  See mainwindow.h.

#include "mainwindow.h"

#include "backup.h"
#include "bands.h"
#include "bandplan.h"
#include "statusbus.h"
#include "timesync.h"
#include "bandmemory.h"
#include "agcmemory.h"
#include "genslots.h"
#include "xvtrslots.h"
#include "time_stations.h"
#include "memorystore.h"
#include "eibistore.h"
#include "spotstore.h"
#include "spothole_feeder.h"
#include "dxcluster_feeder.h"
// TX-rip Phase 1 (Q2): tci_mic_source.h removed; the TciMicSource type
// is being ripped along with the rest of the TX DSP subsystem and
// rebuilt from empty files per docs/TX_ARCHITECTURAL_MAPPING.md §10.3.
#include "tci_server.h"
#include "tci/TciTxBridge.h"
#include "midi/MidiController.h"
#include "keys/KeyShortcuts.h"
#include "desk_link.h"
#include "desk_session.h"
#include "cat/SerialPtt.h"
#include "cat/SerialCwKey.h" // #171 serial CW key input
#include "cat/CatServer.h"
#include "metermodel.h"
#include "tunermemory.h"
#include "profile/ProfileManager.h"  // complete type for setContextProperty(QObject*)
#include "rig/RigScope.h"
#include "profile/CompanionLauncher.h" // #193 launch digital app on explicit profile pick
#include "appsstore.h"
#include "webreceivers.h"
#include "kiwidialog.h"
#include "eqmodel.h"                  // complete type for new EqModel + context property
#include "speechmodel.h"              // complete type for new SpeechModel + context property
#include "combinatormodel.h"          // complete type for new CombinatorModel + context property
#include "platemodel.h"               // complete type for new PlateModel + context property
#include "profileui.h"                // native Save-Profile dialog (front panel)
#include "wdsp_engine.h"
#include "help.h"
#include "helphint.h"
#include "helpcard.h"
#include "helpdialog.h"
#include "logdialog.h"
#include "hl2_discovery.h"
#include "hl2_stream.h"
#include "freqdisplay.h"
#include "rig/RigRegistry.h"   // multi-rig — the Rig menu (switch active rig)
#include "wdsp_engine.h"
#include "prefs.h"
#include "CwMacroModel.h"
#include "tx/ClipBank.h"
#include "tx/ClipRecorder.h"         // #89 C1 — recorder() mic-record tap feed
#include "tx/ClipRecorderPlayer.h"   // #89 B1 — player() seams (KeyFn/BlockedFn/fillBlock)
#include "recorder/RecorderEngine.h" // #201 — session recorder engine
#include "playerdialog.h"              // recording player
#include "recorder/SessionConverter.h" // #201 — offline MP4 converter
#include <QCheckBox>
#include <QImage>                    // #201 — panadapter snapshot grab
#include "tx/VoiceKeyer.h"
#include "wire/CMaster.h"             // SendpTxClip
#include "wire/P2RxBridge.h"          // Saturn / ANAN G2 Protocol 2 RX path
#include "wire/RadioNet.h"            // prn — refuse Start until create_rnet
#include "hardware/ActiveFrontEndModel.h"
#include "settingsdialog.h"
#include "qrv/QrvClient.h"
#include "qrv/QrvPanel.h"
#include "qrv/QrvProtocol.h"
#include "dockdragcontroller.h"
#include "audioscopepanel.h"
#include "chipmenu.h"
#include "swrsweeppanel.h"
#include "powercurvebox.h"
#include "drivewatts.h"
#include "panelrack.h"
#include "usb_bcd.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QShowEvent>
#include <QDebug>
#include <QEvent>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QDockWidget>
#include <QGridLayout>
#include <QGuiApplication>
#include <QScreen>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QSizeGrip>
#include <QVBoxLayout>
#include <QMenu>
#include <QMenuBar>
#include <QKeyEvent>
#include <QAbstractItemView>
#include <QComboBox>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QTextEdit>
#include <QGuiApplication>
#include <QInputMethodQueryEvent>
#include <QMessageBox>
#include <QInputDialog>
#include <QUuid>
#include <QCursor>
#include <QPixmap>
#include <QQmlContext>
#include <QQuickWidget>
#include <QQuickWindow>   // frameSwapped — crash-guard first-frame sentinel clear
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QScreen>
#include <vector>
#include <QRandomGenerator>
#include <QSettings>
#include <QVariant>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <algorithm>
#include <cmath>
#include <QStyle>
#include <QToolBar>
#include <QStatusBar>
#include <QToolButton>
#include <QDateTime>
#include <QElapsedTimer>
#include <QThreadPool>

#include <atomic>
#include <QTimer>
#include <QPointer>
#include <QWindow>
#ifdef Q_OS_WIN
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#endif
#include <QDesktopServices>
#include <QPushButton>
#include <QUrl>
#include <QFileDialog>
#include <QStandardPaths>
#include <QProcess>
#include <QCoreApplication>

#include "updatechecker.h"
#include "wxservice.h"
#include "wxindicator.h"
#include "solarservice.h"
#include "solarpanel.h"
#include "ncdxffollow.h"

#include <QApplication>
#include <QDialog>
#include <QSystemTrayIcon>
#include <QWidgetAction>

#include <memory>
#include <utility>

namespace lyra::ui {

// The Audio Scope's copy of the audio.  Static: the audio threads may still be
// calling when the window goes.
static lyra::dsp::AudioScopeFeed s_scopeFeed;

namespace {
// Standard feature set for an UNlocked dock: drag, float, close.
constexpr QDockWidget::DockWidgetFeatures kUnlockedFeatures =
    QDockWidget::DockWidgetMovable |
    QDockWidget::DockWidgetFloatable |
    QDockWidget::DockWidgetClosable;

// A clearly-visible bottom-right resize handle for floating panels.  The
// native QSizeGrip paints faint diagonal lines that disappear on the dark
// theme, so we draw our own cyan corner and resize the top-level window
// directly on drag (works for a floating QDockWidget = a top-level window).
class ResizeGrip : public QWidget {
public:
    explicit ResizeGrip(QWidget *parent = nullptr) : QWidget(parent) {
        setFixedSize(20, 20);
        setCursor(Qt::SizeFDiagCursor);
        setToolTip(QObject::tr("Drag to resize this panel"));
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor(0x00, 0xe5, 0xff), 2.0));
        const int w = width(), h = height();
        for (int i = 0; i < 3; ++i) {
            const int o = 5 + i * 5;
            p.drawLine(w - o, h - 3, w - 3, h - o);
        }
    }
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton) {
            dragging_  = true;
            startG_    = e->globalPosition().toPoint();
            startSize_ = window()->size();
            e->accept();
        }
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if (!dragging_) return;
        const QPoint d = e->globalPosition().toPoint() - startG_;
        QWidget *top = window();
        top->resize(qMax(top->minimumWidth(),  startSize_.width()  + d.x()),
                    qMax(top->minimumHeight(), startSize_.height() + d.y()));
        e->accept();
    }
    void mouseReleaseEvent(QMouseEvent *) override { dragging_ = false; }
private:
    bool   dragging_ = false;
    QPoint startG_;
    QSize  startSize_;
};

// Compact "move" cursor for the draggable dock title bars.  The stock
// Qt::SizeAllCursor uses the OS scheme's full-size four-arrow (chunky); we
// paint our own ~20 px glyph (white core + dark halo so it reads on any
// background) so it's a touch smaller and on-theme.  Built once, shared.
inline const QCursor &moveCursor() {
    static const QCursor c = [] {
        constexpr int s = 20;
        QPixmap pm(s, s);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        const int cx = s / 2, cy = s / 2, a = 7, h = 3;
        auto glyph = [&](const QColor &col, double w) {
            p.setPen(QPen(col, w, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawLine(cx, cy - a, cx, cy + a);          // vertical
            p.drawLine(cx - a, cy, cx + a, cy);          // horizontal
            p.drawLine(cx, cy - a, cx - h, cy - a + h);  // up arrowhead
            p.drawLine(cx, cy - a, cx + h, cy - a + h);
            p.drawLine(cx, cy + a, cx - h, cy + a - h);  // down
            p.drawLine(cx, cy + a, cx + h, cy + a - h);
            p.drawLine(cx - a, cy, cx - a + h, cy - h);  // left
            p.drawLine(cx - a, cy, cx - a + h, cy + h);
            p.drawLine(cx + a, cy, cx + a - h, cy - h);  // right
            p.drawLine(cx + a, cy, cx + a - h, cy + h);
        };
        glyph(QColor(10, 16, 22), 3.4);   // dark halo
        glyph(Qt::white, 1.5);            // white core
        p.end();
        return QCursor(pm, cx, cy);
    }();
    return c;
}

// Panels that are hidden-by-default floating tool windows summoned by the
// header chip-strip (TX DSP rack + RX EQ + CW console/decoder) — NOT part of
// the always-visible main layout.  A layout recall / reset must NOT force
// these visible; their saved (usually hidden) state from restoreState()
// governs, so the operator's closed rack panels stay closed.
inline bool isChipSummonedPanel(const QString &objectName) {
    return objectName == QLatin1String("txspeech")
        || objectName == QLatin1String("txeq")
        || objectName == QLatin1String("txcombinator")
        || objectName == QLatin1String("txplate")
        || objectName == QLatin1String("rxeq")
        || objectName == QLatin1String("audioscope")
        || objectName == QLatin1String("swrsweep")
        || objectName == QLatin1String("cwconsole")
        || objectName == QLatin1String("cwdecoder")
        || objectName == QLatin1String("voicekeyer")
        || objectName == QLatin1String("tuner")
        || objectName == QLatin1String("freqcal")
        || objectName == QLatin1String("recorder")
        || objectName == QLatin1String("ps")
        || objectName == QLatin1String("ampview")
        || objectName == QLatin1String("diversity")
        || objectName == QLatin1String("qrv");
}

// Qt restoreState() will not *hide* a dock that is already visible
// (QTBUG-44935). Named-slot recall from factory therefore left
// Profiles / Display open even though the saved slot had closed them.
QVariantMap captureMainDockVis(
        const QHash<QString, QDockWidget *> &docks) {
    QVariantMap m;
    for (auto it = docks.cbegin(); it != docks.cend(); ++it) {
        QDockWidget *d = it.value();
        if (!d || isChipSummonedPanel(it.key()))
            continue;
        m.insert(it.key(), d->isVisible());
    }
    return m;
}

void hideMainDocksForRestore(const QHash<QString, QDockWidget *> &docks) {
    for (auto it = docks.cbegin(); it != docks.cend(); ++it) {
        QDockWidget *d = it.value();
        if (!d || isChipSummonedPanel(it.key()))
            continue;
        d->hide();
    }
}

void applyMainDockVis(const QHash<QString, QDockWidget *> &docks,
                      const QVariantMap &vis) {
    if (vis.isEmpty())
        return;
    for (auto it = vis.cbegin(); it != vis.cend(); ++it) {
        if (isChipSummonedPanel(it.key()))
            continue;
        QDockWidget *d = docks.value(it.key());
        if (!d)
            continue;
        d->setVisible(it.value().toBool());
    }
}

// Diagnostic: LYRA_TEST_SIZE=WxH opens the window at exactly that LOGICAL size.
// Qt lays panels out in logical pixels, so a 1366x768 window on any dev machine
// reproduces, number for number, what a minimum-spec operator sees full-screen —
// the dev box's own resolution and DPI scaling drop out.
//
// While it is set the session is READ-ONLY with respect to layout: saveLayout()
// and flushLayoutToSettings() both bail out.  Without that, closing the test
// window would write the squeezed arrangement over the operator's real
// ui/geometry + ui/windowState — and because the dev build shares
// HKCU\Software\N8SDR\Lyra-cpp with the installed one, it would take their
// installed layout down with it.  The diagnostic must not inflict the very
// injury it exists to measure.
//
// Returns an invalid QSize when unset or unparseable, which disables all of it.
inline QSize testWindowSize() {
    static const QSize sz = []() -> QSize {
        const QString v = QString::fromLatin1(qgetenv("LYRA_TEST_SIZE"))
                              .trimmed().toLower();
        if (v.isEmpty()) return {};
        const QStringList wh = v.split(QLatin1Char('x'), Qt::SkipEmptyParts);
        if (wh.size() != 2) return {};
        bool okW = false, okH = false;
        const int w = wh.at(0).toInt(&okW);
        const int h = wh.at(1).toInt(&okH);
        if (!okW || !okH || w < 320 || h < 240) return {};
        return QSize(w, h);
    }();
    return sz;
}

// Safe boot (--safe / LYRA_SAFE, set in main()): a GUARANTEED, NON-DESTRUCTIVE
// way in.  If the operator's saved layout is itself what crashes the restore,
// replaying it under safe boot would defeat the hatch — so restoreLayout() comes
// up in the factory arrangement for this session, and (exactly like the
// LYRA_TEST_SIZE diagnostic) the layout store is READ-ONLY: saveLayout() bails,
// so the operator's real slot is left untouched and restores normally on their
// next NORMAL launch.  Distinct from the ui/uiSafeReset crash-recovery path,
// which deliberately PURGES a slot proven bad by repeated crashes.
inline bool safeBootLayout() {
    return qEnvironmentVariableIsSet("LYRA_SAFE");
}

// A floating chip dock loses its frame the moment it is hidden: the next
// show comes back at the size hint, wherever Qt drops it. Remember the last
// on-screen position and size while the window is still floating, and put
// that frame back on the next show. Reads happen on Move/Resize/Hide, before
// Qt folds the float back into the dock area.
class FloatingDockMemory : public QObject {
public:
    FloatingDockMemory(QDockWidget *dock, const QString &settingsKey,
                       const bool *layoutRestoring, QObject *parent)
        : QObject(parent), dock_(dock), key_(settingsKey),
          layoutRestoring_(layoutRestoring), debounce_(this) {
        QSettings s;
        pos_ = s.value(key_ + QStringLiteral("/pos")).toPoint();
        size_ = s.value(key_ + QStringLiteral("/size")).toSize();
        have_ = size_.isValid() && size_.width() >= 160 && size_.height() >= 40;
        dock_->installEventFilter(this);
        debounce_.setSingleShot(true);
        debounce_.setInterval(150);
        connect(&debounce_, &QTimer::timeout, this, [this]() { persist(); });
        connect(dock_, &QDockWidget::visibilityChanged, this, [this](bool vis) {
            if (!vis)
                return;
            // Qt resizes a float back to its size hint before this signal.
            // tracking_ stays false across that, so the hint cannot replace
            // the frame we stored on the way down.
            if (!layoutBusy() && have_)
                armRecall();
            else
                QTimer::singleShot(80, this, [this]() {
                    tracking_ = dock_->isVisible();
                });
        });
    }

protected:
    bool eventFilter(QObject *o, QEvent *e) override {
        if (o != dock_ || recalling_ || !tracking_)
            return QObject::eventFilter(o, e);
        const bool live = dock_->isFloating()
                          && (dock_->isVisible() || e->type() == QEvent::Hide);
        if (live && (e->type() == QEvent::Move || e->type() == QEvent::Resize
                     || e->type() == QEvent::Hide)) {
            const QSize sz = dock_->size();
            if (sz.width() >= 160 && sz.height() >= 40) {
                pos_ = dock_->pos();
                size_ = sz;
                have_ = true;
                if (e->type() == QEvent::Hide) {
                    tracking_ = false;
                    persist();
                } else if (!layoutBusy()) {
                    debounce_.start();
                }
            } else if (e->type() == QEvent::Hide) {
                tracking_ = false;
            }
        }
        return QObject::eventFilter(o, e);
    }

private:
    bool layoutBusy() const {
        return (layoutRestoring_ && *layoutRestoring_)
               || safeBootLayout()
               || testWindowSize().isValid();
    }

    void persist() {
        if (!have_ || layoutBusy())
            return;
        QSettings s;
        s.setValue(key_ + QStringLiteral("/pos"), pos_);
        s.setValue(key_ + QStringLiteral("/size"), size_);
    }

    void armRecall() {
        if (!have_ || layoutBusy())
            return;
        recalling_ = true;
        QTimer::singleShot(0, this, [this]() { apply(); });
        QTimer::singleShot(60, this, [this]() {
            apply();
            recalling_ = false;
            tracking_ = dock_->isVisible();
        });
    }

    void apply() {
        if (!have_ || !dock_->isVisible())
            return;
        if (!dock_->isFloating())
            dock_->setFloating(true);
        dock_->resize(size_);
        dock_->move(clampPos(pos_, size_));
    }

    static QPoint clampPos(QPoint p, const QSize &sz) {
        QScreen *scr = QGuiApplication::screenAt(p + QPoint(sz.width() / 2, 24));
        if (!scr)
            scr = QGuiApplication::primaryScreen();
        if (!scr)
            return p;
        const QRect a = scr->availableGeometry();
        const QRect frame(p, sz);
        if (a.intersects(frame.adjusted(0, 0, -sz.width() + 80, -sz.height() + 48)))
            return p;
        return a.topLeft() + QPoint(48, 48);
    }

    QDockWidget *dock_ = nullptr;
    QString key_;
    const bool *layoutRestoring_ = nullptr;
    QTimer debounce_;
    QPoint pos_;
    QSize size_;
    bool have_ = false;
    bool recalling_ = false;
    bool tracking_ = false;
};

// The session layout is stored per DISPLAY SETUP, not in one global slot.
//
// A dock layout is only meaningful on the screen it was built for: panel widths
// SUM across a dock row, so the arrangement that fits a 2560-wide desktop cannot
// fit a 1366-wide laptop, and Qt will happily crush the panels to make it "fit".
// With a single global slot, closing that crushed session overwrites the good
// desktop arrangement and it is gone for good — one RDP session, one docking-
// station unplug, one resolution change, and the operator has lost a layout they
// spent an evening building.  That is the bug this key exists to make impossible.
//
// The key identifies the SETUP (every attached screen's available size, sorted),
// not the window, so it is known at startup before anything is restored, and it
// is stable across a reboot.  Each setup gets its own geometry + dock state +
// panadapter split + undo history, and no setup can write over another's.
//
// Under LYRA_TEST_SIZE the key is the test size instead, so the diagnostic looks
// like a fresh minimum-spec machine (falling back to the factory layout when
// that setup has never been seen) rather than the dev box's own arrangement.
inline QString layoutSlotKey() {
    if (const QSize ts = testWindowSize(); ts.isValid())
        return QStringLiteral("%1x%2").arg(ts.width()).arg(ts.height());
    QStringList parts;
    const auto screens = QGuiApplication::screens();
    parts.reserve(screens.size());
    for (const QScreen *sc : screens) {
        // geometry(), NOT availableGeometry() — the latter shrinks when the
        // taskbar is shown, so auto-hiding it would look like a brand-new
        // display setup and drop the operator into the factory layout.  Screen
        // resolution is the stable identity; the taskbar is not.
        const QSize g = sc->geometry().size();
        parts << QStringLiteral("%1x%2").arg(g.width()).arg(g.height());
    }
    parts.sort();   // screen enumeration order is not stable; the set is
    return parts.isEmpty() ? QStringLiteral("unknown") : parts.join(QLatin1Char('_'));
}

// QSettings prefix for this setup's session layout, e.g. "session/2560x1400/".
inline QString layoutSlotPrefix() {
    return QStringLiteral("session/") + layoutSlotKey() + QLatin1Char('/');
}

// Remove every persisted window-layout key so a crash-recovery launch can come
// up in the factory arrangement: this display's whole session slot subtree
// (geometry / windowState / panadapterSplit / named slots / undo), the legacy
// single-slot keys (which restoreLayout() would otherwise re-migrate into the
// slot and re-crash on), the user-default-layout keys, and the grouped-panel
// rack windows.  Non-layout settings — station, radio, DSP/TX profiles,
// calibration, colours — are deliberately left untouched.
inline void purgeSavedLayoutKeys() {
    QSettings s;
    s.beginGroup(QStringLiteral("session/") + layoutSlotKey());
    s.remove(QString());   // empty key clears every key in the current group
    s.endGroup();
    for (const char *k :
         {"ui/geometry", "ui/windowState", "ui/panadapterSplit",
          "ui/userGeometry", "ui/userWindowState", "ui/userPanadapterSplit"})
        s.remove(QLatin1String(k));
    s.remove(QStringLiteral("panelRack"));   // grouped-panel rack windows subtree
    s.sync();
}

// Global tooltip gate — swallows QWidget tooltip events app-wide when the
// operator turns tooltips off (Settings → Visuals).  QML ToolTips gate
// themselves on Prefs.tooltipsEnabled; this covers the QtWidgets side
// (Settings dialog, menus) so the one toggle is genuinely global.
class TooltipGate : public QObject {
public:
    explicit TooltipGate(Prefs *p, QObject *parent)
        : QObject(parent), prefs_(p) {}
    bool eventFilter(QObject *o, QEvent *e) override {
        if (e->type() == QEvent::ToolTip && prefs_ && !prefs_->tooltipsEnabled())
            return true;   // consume → no tooltip shown
        return QObject::eventFilter(o, e);
    }
private:
    Prefs *prefs_;
};

// Drop-down lists (QML ComboBox / Menu with popupType Window) open as small
// separate native windows.  Field reports: after picking from one, the mouse
// wheel sometimes stops working until the operator clicks another program
// and comes back (and once, a Mode drop-down stayed "open" but invisible).
// The signature is focus left on a list window that has already closed.
// When such a window hides and nothing visible has focus, hand focus back
// to Lyra's main window — but only while Lyra is still the program in use
// (never pull Lyra in front of an app the operator switched to).  A normal
// close (focus already back on a visible window, e.g. the Settings dialog)
// is left alone.
class PopupFocusGuard : public QObject {
public:
    explicit PopupFocusGuard(QWidget *mainWin, QObject *parent)
        : QObject(parent), mainWin_(mainWin) {}
    bool eventFilter(QObject *o, QEvent *e) override {
        if (e->type() == QEvent::Hide) {
            if (auto *w = qobject_cast<QWindow *>(o); w && isListWindow(w)) {
                QPointer<QWindow> closed(w);
                QPointer<QWidget> mw(mainWin_);
                QTimer::singleShot(0, this, [closed, mw]() {
                    if (!mw || !lyraIsForeground()) return;
                    QWindow *fw = QGuiApplication::focusWindow();
                    const bool stale = !fw || !fw->isVisible()
                                    || (closed && fw == closed.data());
                    if (!stale) return;
                    qInfo("[ui] a drop-down list closed without returning "
                          "focus; focus given back to the main window");
                    mw->activateWindow();
                });
            }
        }
        return QObject::eventFilter(o, e);
    }
private:
    static bool isListWindow(const QWindow *w) {
        return w->type() == Qt::Popup
            || QByteArray(w->metaObject()->className()).contains("Popup");
    }
    static bool lyraIsForeground() {
#ifdef Q_OS_WIN
        HWND fg = ::GetForegroundWindow();
        if (!fg) return false;
        DWORD pid = 0;
        ::GetWindowThreadProcessId(fg, &pid);
        return pid == ::GetCurrentProcessId();
#else
        return QGuiApplication::applicationState() == Qt::ApplicationActive;
#endif
    }
    QWidget *mainWin_;
};

int protocolHintForIp(lyra::ipc::HL2Discovery *disc, const QString &ip) {
    if (ip.isEmpty()) return 0;
    if (disc) {
        const auto saved = disc->savedRadio();
        if (saved.value(QStringLiteral("ip")).toString() == ip)
            return saved.value(QStringLiteral("protocol"), 1).toInt();
    }
    for (const auto &r : lyra::rig::registry::rigs()) {
        if (r.lastIp == ip)
            return lyra::rig::capabilitiesFor(r.family).protocol;
    }
    return 0;
}

} // namespace

MainWindow::MainWindow(QObject *discovery, QObject *stream,
                       QObject *wdsp, QObject *wdspEngine,
                       Prefs *prefs, lyra::wx::WxService *wx,
                       lyra::profile::ProfileManager *profiles,
                       QWidget *parent)
    : QMainWindow(parent),
      discovery_(discovery), stream_(stream),
      wdsp_(wdsp), wdspEngine_(wdspEngine), prefs_(prefs), wx_(wx),
      profiles_(profiles) {
    setWindowTitle(QStringLiteral(
        "Lyra — v" LYRA_VERSION " " LYRA_VERSION_NAME " (C++23 / Qt 6)"));
    // A side-by-side test build (own settings key) says so in the title.
    if (QCoreApplication::applicationName() != QLatin1String("Lyra-cpp"))
        setWindowTitle(windowTitle() + QStringLiteral("  [")
                       + QCoreApplication::applicationName()
                       + QStringLiteral("]"));
    setObjectName(QStringLiteral("LyraMainWindow"));
    resize(1100, 760);

    // Global tooltip gate (Settings → Visuals → Show tooltips).  Swallows
    // QWidget tooltip events app-wide when disabled; QML ToolTips honour
    // the same Prefs flag via their visible bindings.
    qApp->installEventFilter(new TooltipGate(prefs_, this));
    // Give focus back after a drop-down list window closes (wheel reports).
    qApp->installEventFilter(new PopupFocusGuard(this, this));

    // App-wide key preview for space-bar PTT (Thetis KeyPreview equivalent).
    // MainWindow::eventFilter sees Key_Space BEFORE the focused control, so a
    // Mode/Step combo or a band button can no longer swallow it (Pierre
    // HS0ZRT: space sometimes popped the Mode dropdown instead of keying).
    qApp->installEventFilter(this);

    // Protocol 2 (Saturn / ANAN G2) RX bridge — session thread + IQ →
    // router-0 feed.  Constructed up front (cheap: one idle thread)
    // so the Settings Hardware tab can offer Open on P2 rows; the
    // wire only comes up when the operator opens a P2 radio.
    p2Bridge_ = new lyra::wire::P2RxBridge(
        qobject_cast<lyra::ipc::HL2Stream *>(stream_),
        qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_), this);
    frontEnd_ = new lyra::hardware::ActiveFrontEndModel(
        qobject_cast<lyra::ipc::HL2Stream *>(stream_), p2Bridge_, this);
    connect(p2Bridge_, &lyra::wire::P2RxBridge::runningChanged,
            this, [this]() { updateConnState(); });
    // The bridge's OWN diagnostics (hardware-profile resolution, the
    // audio-route choice, refusals, ...) were never connected to
    // anything — unlike P2Session's logLine (relayed through qInfo()
    // inside P2RxBridge's own constructor), these silently went
    // nowhere, including out of the in-app diagnostic log viewer.
    // Same relay pattern as the session's.
    connect(p2Bridge_, &lyra::wire::P2RxBridge::logLine,
            this, [](const QString &l) { qInfo().noquote() << l; });

    // Rig identity: every discovery reply finds-or-creates the per-MAC
    // RigRegistry entry (family from protocol + board name) and
    // refreshes lastIp — MAC is the stable identity, so DHCP moves
    // update, never fork, a rig.  Model/antenna/audio-route defaults
    // are seeded lazily on first P2 open (P2RxBridge::open), not here.
    if (auto *disc = qobject_cast<lyra::ipc::HL2Discovery *>(discovery_)) {
        connect(disc, &lyra::ipc::HL2Discovery::radioFound, this,
                [](const QString &ip, const QString &mac,
                   const QString &board, int, int, bool, int,
                   int protocol) {
                    lyra::rig::registry::ensureRig(
                        mac,
                        lyra::rig::registry::familyForDiscovery(protocol, board),
                        QString(), ip);
                });
    }

    // Full QDockWidget feature set: nested + tabbed docks, animated,
    // grouped-drag handle — the panel-arranging UX the operator wants.
    setDockOptions(QMainWindow::AnimatedDocks |
                   QMainWindow::AllowNestedDocks |
                   QMainWindow::AllowTabbedDocks |
                   QMainWindow::GroupedDragging);

    // Make the resize affordances grabbable on the dark theme.  The default
    // QMainWindow dock separators are ~3 px and unstyled (invisible here), so
    // operators were "hunting an invisible line" to resize docked panels —
    // widen them to 6 px with a cyan hover.  Scoped sub-control selectors
    // only (separator + the tabified-dock tab bar); nothing else is themed by
    // QSS so the palette-based look is untouched.
    setStyleSheet(QStringLiteral(
        "QMainWindow::separator{background:#0d141b;width:6px;height:6px;}"
        "QMainWindow::separator:hover{background:#00e5ff;}"
        "QTabBar::tab{background:#0d141b;color:#9fb3c8;"
        "padding:3px 12px;border:1px solid #1b2a36;border-bottom:none;}"
        "QTabBar::tab:selected{color:#00e5ff;border-color:#00e5ff;}"
        "QTabBar::tab:hover{color:#7ff7ff;}"));

    // Help bridge — exposed to every QML panel's "?" badge.  Created
    // before any makeQuick() so it can be set as a context property.
    help_ = new Help(this);
    connect(help_, &Help::guideRequested, this, &MainWindow::showHelp);
    connect(help_, &Help::settingsRequested,
            this, &MainWindow::openSettingsTopic);

    // Amateur band table — exposed to QML for the Band panel.
    bands_ = new Bands(this);

    // Band-plan data (sub-band segments / edges / landmarks per region)
    // — exposed to QML for the panadapter's top-strip overlay.  Reads
    // the region + layer toggles from Prefs.
    bandPlan_ = new BandPlan(prefs_, this);

    // Transient status messages (out-of-band advisory, "Tuned to …").
    // QML posts via the `Status` context property; C++ posts via show().
    statusBus_ = new StatusBus(this);
    statusBar()->setStyleSheet(QStringLiteral(
        "QStatusBar{background:#0c141c;color:#cdd9e5;}"
        "QStatusBar::item{border:0;}"));
    statusBar()->setSizeGripEnabled(false);
    connect(statusBus_, &StatusBus::message, this,
            [this](const QString &t, int ms) {
                statusBar()->showMessage(t, ms);
            });

    // TX-0c-pa-debug — HL2 telemetry strip on the right of the status
    // bar.  Permanent widget so transient `showMessage` (on the left)
    // never displaces it.  T/V are RX-anytime useful; PA current is
    // the LOAD-BEARING bench observable for B-pa first-RF bench + the
    // §15.20/§15.24-C kill-test (PA bias must drop within N sec of
    // taskkill).  At-rest text uses "—" so the strip always reads as
    // intentional UI even pre-Start (telemetry getters return NaN).
    hl2TelemLabel_ = new QLabel(this);
    hl2TelemLabel_->setText(tr("HL2: T —  V —  PA —"));
    hl2TelemLabel_->setStyleSheet(QStringLiteral(
        "QLabel{color:#8fa6ba;font-family:Consolas,Menlo,monospace;"
        "padding:0 8px;}"));
    hl2TelemLabel_->setToolTip(tr(
        "HL2 telemetry: temperature, supply voltage, PA bias current.  "
        "PA turns red ≥50 mA — when red, the gateware is producing RF.  "
        "Kill-test (§15.20): taskkill /F /IM lyra.exe mid-key; PA must "
        "drop to zero within ~13 sec (gateware EP2 watchdog)."));
    statusBar()->addPermanentWidget(hl2TelemLabel_);

    // ── Session recorder (#201) — engine + always-visible "● REC" chip ──
    // The engine is headless; the audio feed + Recorder control panel land in
    // a later stage.  The live "● REC hh:mm:ss" safety indicator is built on
    // the header toolbar (between the RX DSP and Options groups) so it's in
    // plain view while recording — see the toolbar section below.  Here we
    // create the engine, wire snapshots/errors, and expose it to QML.
    recorder_ = new lyra::recorder::RecorderEngine(this);
    connect(recorder_, &lyra::recorder::RecorderEngine::error, this,
            [this](const QString &m) { statusBar()->showMessage(m, 8000); });
    connect(recorder_, &lyra::recorder::RecorderEngine::clipSaved, this,
            [this](const QString &, double sec) {
                const int s = int(sec + 0.5);
                statusBar()->showMessage(
                    tr("Saved the last %1:%2 of receive audio. Play it from "
                       "the Recorder panel.")
                        .arg(s / 60).arg(s % 60, 2, 10, QLatin1Char('0')), 8000);
            });
    connect(recorder_, &lyra::recorder::RecorderEngine::snapshotDue, this,
            [this] { captureRecorderSnapshot(); }, Qt::QueuedConnection);
    // Panel ⚙ shortcut → open Settings → Recording.
    connect(recorder_, &lyra::recorder::RecorderEngine::settingsRequested, this,
            [this] { openSettingsTopic(QStringLiteral("recorder")); });
    connect(recorder_, &lyra::recorder::RecorderEngine::playerRequested, this,
            &MainWindow::openPlayer);
    // Supply the engine the CURRENT (freqHz, mode) at start time so the session
    // folder + manifest are stamped without the engine reaching into the radio.
    recorder_->setContextProvider([this]() -> QPair<qint64, QString> {
        const qint64 f = stream_ ? stream_->property("rx1FreqHz").toLongLong() : 0;
        return qMakePair(f, prefs_ ? prefs_->mode() : QString());
    });
    // Refuse to record while the radio is stopped (would just capture silence).
    recorder_->setCanRecordProbe([this]() -> bool {
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
            if (st->isRunning()) return true;
        if (p2Bridge_ && p2Bridge_->isRunning()) return true;
        return stream_ && stream_->property("running").toBool();
    });

    // #201 Stage 5 — offline MP4 converter.  Runs a below-normal-priority
    // ffmpeg as a separate process; the TX ⇄ convert mutual lock-out is
    // enforced here (probe = don't start while keyed; lockout = block keying
    // while converting) via HL2Stream, keeping the engine decoupled.
    converter_ = new lyra::recorder::SessionConverter(this);
    if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
        converter_->setTxActiveProbe([st] { return st->moxActive(); });
        converter_->setTxLockout([st](bool on) { st->setConvertLockout(on); });
    }
    recorder_->setInUseProbe([this](const QString &dir) {
        return converter_->busy()
               && QDir(converter_->convertingDir()) == QDir(dir);
    });
    connect(recorder_, &lyra::recorder::RecorderEngine::oldSessionsRemoved, this,
            [this](int n) {
                statusBar()->showMessage(
                    tr("Storage limit: %n oldest recording(s) moved to the "
                       "Recycle Bin.", "", n), 8000);
            });
    connect(converter_, &lyra::recorder::SessionConverter::finished, this,
            [this](const QString &, const QString &out) {
                statusBar()->showMessage(tr("Saved %1").arg(out), 8000);
            });
    connect(converter_, &lyra::recorder::SessionConverter::error, this,
            [this](const QString &m) { statusBar()->showMessage(m, 8000); });

    if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
        connect(st, &lyra::ipc::HL2Stream::statsChanged, this,
                &MainWindow::refreshHl2TelemetryStrip);
        // Initial paint (will show — until first stats tick).
        refreshHl2TelemetryStrip();
    }

    // PC clock-drift check (NCDXF beacon timing is UTC-locked).  On-demand
    // via the header clock right-click menu; result drives the ⚠ on the
    // UTC clock + an advisory dialog.
    timeSync_ = new TimeSync(this);
    connect(timeSync_, &TimeSync::result, this,
            [this](double, const QString &srv, int sev, const QString &sum) {
        driftSeverity_ = sev;
        QString body = tr("Network time (%1):\n%2").arg(srv, sum);
        if (sev == TimeSync::Warn)
            body += tr("\n\nYour clock is drifting. NCDXF beacon markers and "
                       "Follow may show the wrong station near the 10-second "
                       "slot boundaries.");
        else if (sev == TimeSync::Bad)
            body += tr("\n\nYour clock is significantly off — NCDXF beacon "
                       "tracking will identify the wrong stations. Right-click "
                       "the clock and choose \"Sync time\".");
        statusBus_->show(sum, 5000);
        QMessageBox::information(this, tr("PC clock drift"), body);
    });
    connect(timeSync_, &TimeSync::failed, this, [this](const QString &why) {
        statusBus_->show(why, 5000);
        QMessageBox::warning(this, tr("PC clock drift"), why);
    });
    connect(timeSync_, &TimeSync::resyncDone, this,
            [this](bool ok, const QString &msg) {
        statusBus_->show(msg, 5000);
        if (ok) QTimer::singleShot(1500, this,
                                   [this]() { timeSync_->checkDrift(); });
        else QMessageBox::warning(this, tr("Sync time"), msg);
    });

    // Per-band memory: restores each band's mode + panadapter/waterfall dB
    // ranges as you move across band edges (saved live while on a band).
    bandMemory_ = new BandMemory(
        prefs_, qobject_cast<lyra::ipc::HL2Stream *>(stream_), this);

    // GEN1/2/3 general-coverage slots (shortwave / MW quick-tune).
    gen_ = new GenSlots(
        prefs_, qobject_cast<lyra::ipc::HL2Stream *>(stream_), this);

    xvtr_ = new XvtrSlots(
        qobject_cast<lyra::ipc::HL2Stream *>(stream_), prefs_, this);
    xvtr_->setAttApply([this](int db) {
        if (p2Bridge_)
            p2Bridge_->setRxAttenuationDb(db);
    });
    xvtr_->reapplyStoredGain();

    // HF time-station TIME cycle (TIME button on the GEN row).
    time_ = new TimeStations(
        prefs_, qobject_cast<lyra::ipc::HL2Stream *>(stream_), this);

    // Frequency memory bank (Mem button + Settings → Bands → Memory).
    memory_ = new MemoryStore(
        prefs_, qobject_cast<lyra::ipc::HL2Stream *>(stream_), this);

    // EiBi shortwave-broadcaster overlay (Settings → Bands → SW Database).
    eibi_ = new EibiStore(prefs_, bands_, this);

    // RX signal-strength meter (Horizon Arc / Plasma Bar panel).
    // Source = WDSP RXA_S_PK (in-passband), standard HF S-unit scale.
    meter_ = new MeterModel(qobject_cast<lyra::ipc::HL2Stream *>(stream_),
                            qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_),
                            this);
    // P2 telemetry: PA volts/current read from the Saturn bridge
    // (hardware-profile-converted) whenever it is the live wire path.
    meter_->setP2Bridge(p2Bridge_);

    // Auto AGC-T (latching) floor source: the engine's re-track timer anchors
    // the knee to the same measured noise floor the on-screen S-meter reports.
    // meter_ outlives the engine's use of the lambda (both parented to this).
    if (auto *we = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_)) {
        MeterModel *m = meter_;
        auto *p2 = p2Bridge_;
        // Floor source is rig-aware (checked live so it flips when the operator
        // switches radios): P2/Brick anchors to the engine's robust spectrum-
        // percentile floor (deskHPSDR reference) — an in-passband carrier can't
        // drag it, which is what made Auto collapse gain on the Brick.  HL2 (P1)
        // keeps the meter-floor anchor untouched (it works there).
        we->setAgcFloorProvider([m, we, p2]() {
            return (p2 && p2->isRunning())
                 ? we->spectrumFloorRawDbFs()
                 : m->noiseFloorWdspRawDbFs();
        });
    }

    // AGC per band and mode (optional).  After bandMemory_, so on a band
    // change that band's mode is already in place when this looks.
    if (auto *we = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_)) {
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        AgcMemoryLinks l;
        l.key = [this, st]() -> QString {
            if (!st || (desk_ && desk_->attached()) || lyra::deskApplyQuiet())
                return {};
            const QString band = st->bandIdFor(st->rx1FreqHz());
            return lyra::rig::scope::rigKey(QStringLiteral("agc_mem/"))
                 + (band.isEmpty() ? QStringLiteral("other") : band)
                 + QLatin1Char('/')
                 + lyra::profile::ProfileManager::modeFamily(prefs_->mode());
        };
        l.speed          = [we]() { return we->agcMode(); };
        l.setSpeed       = [we](const QString &m) { we->setAgcMode(m); };
        l.thresholdDb    = [we]() { return we->agcThreshDb(); };
        l.setThresholdDb = [we](double db) { we->setAgcThreshDb(db); };
        l.autoOn         = [we]() { return we->autoAgcThresh(); };
        l.setAutoOn      = [we](bool on) { we->setAutoAgcThresh(on); };
        l.offsetDb       = [we]() { return we->autoAgcMarginDb(); };
        l.setOffsetDb    = [we](double db) { we->setAutoAgcMarginDb(db); };
        l.setManualThresholdDb = [we](double db) { we->setManualAgcThreshDb(db); };
        // Ahead of the memory, so a recalled offset already sees the hold.
        if (st)
            connect(st, &lyra::ipc::HL2Stream::rx1FreqChanged, we,
                    [we, st, last = qint64(st->rx1FreqHz())]() mutable {
                const qint64 hz = st->rx1FreqHz();
                if (std::abs(hz - last) >= 100000) we->holdAutoAgc();
                last = hz;
            });
        agcMemory_ = new AgcMemory(std::move(l), this);
        connect(prefs_, &Prefs::modeChanged, agcMemory_, &AgcMemory::onPlaceChanged);
        if (st)
            connect(st, &lyra::ipc::HL2Stream::rx1FreqChanged,
                    agcMemory_, &AgcMemory::onPlaceChanged);
        for (auto sig : {&lyra::dsp::WdspEngine::agcModeChanged,
                         &lyra::dsp::WdspEngine::autoAgcThreshChanged,
                         &lyra::dsp::WdspEngine::autoAgcMarginDbChanged})
            connect(we, sig, agcMemory_, &AgcMemory::onAgcChanged);
        connect(we, &lyra::dsp::WdspEngine::agcThreshDbChanged, agcMemory_,
                [this, we]() {
            if (!we->autoAgcThresh()) agcMemory_->onAgcChanged();
        });
    }

    // Tuner panel — manual-ATU tuning memory (tracks the dial vs stored
    // Input/Output/Inductor points per antenna).  Pure UI + QSettings.
    tuner_ = new TunerMemory(qobject_cast<lyra::ipc::HL2Stream *>(stream_), this);

    // #50 TX parametric EQ model (drives EqPanel.qml, "Eq" context property).
    // Routes the TX mic rack through eqModel_->engine() (CMaster TX hook).
    eqModel_ = new EqModel(EqModel::Side::Tx, this);
    // TX-rack standalone persistence (bug fix 2026-07-17).  The TX EQ (and the
    // speech / combinator / plate stages below) are #49 profile fields, but —
    // unlike the RX EQ further down and EVERY Prefs-backed field (bandwidth,
    // mode, gains …) — they had NO independent QSettings persistence.  So on
    // restart the Prefs fields restored while the TX rack reset to flat/default,
    // leaving the active profile HALF-applied and the "● modified" light falsely
    // lit (live flat EQ != the active profile's stored curve).  Field report
    // (John S Williams): saved AM 9K profile, restart -> bandwidth restores, TX
    // EQ reverts flat, orange on; re-loading the profile fixes it.  Mirror the
    // RX EQ idiom: restore the live TX rack from QSettings at construction +
    // persist on every edit, so the rack survives restart exactly like the
    // bandwidth does.  A profile load still overwrites the rack as a unit (and
    // writes back here), and the startup default-apply (main.cpp) still wins
    // when a default profile is set.
    {
        QSettings s;
        const QString js = s.value(QStringLiteral("txeq/state")).toString();
        if (!js.isEmpty()) {
            const auto doc = QJsonDocument::fromJson(js.toUtf8());
            if (doc.isObject()) eqModel_->loadState(doc.object());
        }
        auto save = [this]() {
            if (lyra::deskApplyQuiet()) return;
            QSettings st;
            st.setValue(QStringLiteral("txeq/state"),
                        QString::fromUtf8(QJsonDocument(eqModel_->saveState())
                                              .toJson(QJsonDocument::Compact)));
        };
        connect(eqModel_, &EqModel::bandsChanged, this, save);
        connect(eqModel_, &EqModel::bypassChanged, this, save);
        connect(eqModel_, &EqModel::makeupDbChanged, this, save);
    }

    // #176 CW macro bank (drives CwConsolePanel.qml, "CwMacros" context
    // property + the F1-F12 global accelerators in keyPressEvent).  Owns the
    // macros + the "current contact" row + token expansion + send-via-keyer.
    cwMacros_ = new CwMacroModel(
        prefs_, qobject_cast<lyra::ipc::HL2Stream *>(stream_), this);

    // #89 Voice keyer (Build 1) — the clip bank (Clips) + the panel controller
    // (VoiceKeyer) behind VoiceKeyerPanel.qml + the voice-mode F1-F12 keys.
    // Management (import / rename / gain / F-key / delete / folder) is live now;
    // Transmit / Review / Record light up when B1 wires the injector into the
    // live mic funnel (voiceKeyer_->setLive(true)).
    clipBank_   = new lyra::tx::ClipBank(this);
    voiceKeyer_ = new lyra::tx::VoiceKeyer(clipBank_, this);

    // Voice keyer on the air.  Clips join the transmit audio right after the
    // mic source is chosen, on every radio and mic, so they run the normal
    // chain with ALC and PureSignal.  Nothing keys until the operator turns
    // Enable TX on (default off) AND starts a clip.
    if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
        auto *player = voiceKeyer_->player();
        using PttSource = lyra::ipc::HL2Stream::PttSource;
        // Own-key discipline, same as VOX.  The clip can end on the audio
        // thread, so the key moves on the stream's own thread, and only while
        // it is still the keyer's.
        player->setKeyFn([st](bool on) {
            QMetaObject::invokeMethod(st, [st, on]() {
                if (on || st->pttSource() == PttSource::Keyer)
                    st->requestMox(on, PttSource::Keyer);
            });
        });
        // Never key over, and never drop, somebody else's key.
        player->setBlockedFn([st]() {
            return st->moxActive() && st->pttSource() != PttSource::Keyer;
        });
        player->setOnAirFn([st]() { return st->moxActive(); });
        voiceKeyer_->setKeyWantedFn([st]() { return st->keyRequested(); });
        voiceKeyer_->setMicGainDbFn([st]() { return st->micGainDb(); });
        voiceKeyer_->setModeOkFn([this]() {
            const QString m = prefs_ ? prefs_->mode().toUpper() : QString();
            return m == QLatin1String("USB") || m == QLatin1String("LSB")
                || m == QLatin1String("AM") || m == QLatin1String("SAM")
                || m == QLatin1String("DSB") || m == QLatin1String("FM");
        });
        // Both live as long as the program; the hook is a plain function.
        static lyra::tx::ClipRecorderPlayer *s_player;
        static lyra::tx::ClipRecorder *s_recorder;
        s_player   = player;
        s_recorder = voiceKeyer_->recorder();
        lyra::wire::SendpTxClip([](int n, double *buf) -> int {
            s_recorder->feedMicPairs(buf, n);       // no-op unless recording
            if (!s_player->active()) return 0;      // no lock when idle
            const bool plain = s_player->activeBypassDsp();
            return s_player->fillBlock(n, buf) ? (plain ? 2 : 1) : 0;
        });
        connect(qApp, &QCoreApplication::aboutToQuit, this,
                [] { lyra::wire::SendpTxClip(nullptr); });
    }

    // #201 session recorder + #89 RX-clip tap: post-RX-DSP "what you heard".
    // Must live on WdspEngine regardless of Protocol 1 vs 2 — gating this
    // behind HL2Stream left Protocol 2 with empty WAVs (and a silent tap
    // if the stream object is not an HL2Stream).
    if (auto *we = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_)) {
        auto *clipRec = voiceKeyer_ ? voiceKeyer_->recorder() : nullptr;
        auto *sessionRec = recorder_;
        we->setRxRecordTap(
            [clipRec, sessionRec, we](const double *audio, int n) {
                // Audio Scope: a copy with the AF gain taken back out, so its
                // levels do not follow the volume.
                if (s_scopeFeed.on())
                    s_scopeFeed.feedRx(audio, n, std::pow(10.0, -we->afGainDb() / 20.0));
                if (clipRec) clipRec->feedRxStereoDup(audio, n);
                // While the operator's own overs are being recorded they take
                // the place of whatever the receiver hears during transmit.
                if (sessionRec && !we->txRecordKeyed())
                    sessionRec->feedAudioDoubles(audio, n, 2);
            });
        if (sessionRec) {
            using lyra::recorder::RecorderEngine;
            we->setTxRecordTap([sessionRec](const double *mono, int n) {
                sessionRec->feedTxMono(mono, n);
            });
            auto sync = [we, sessionRec]() {
                we->setTxRecordOn(sessionRec->isRecording()
                                  && sessionRec->recordTxOn());
            };
            connect(sessionRec, &RecorderEngine::recordingChanged, we, sync);
            connect(sessionRec, &RecorderEngine::recordTxOnChanged, we, sync);
        }
        we->setTxScopeTap([](const double *mono, int n) { s_scopeFeed.feedTx(mono, n); });
        // Mic gain for the recorder's AM / FM audio and the quick TX monitor.
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
            we->setTxRecordMicGainDb(st->micGainDb());
            connect(st, &lyra::ipc::HL2Stream::micGainDbChanged, we,
                    &lyra::dsp::WdspEngine::setTxRecordMicGainDb);
        }
        // The tap is after the AF gain; the session recorder takes it back
        // out so the recorded level follows its own trim, not the AF slider.
        if (sessionRec) {
            sessionRec->setAfGainDb(we->afGainDb());
            connect(we, &lyra::dsp::WdspEngine::afGainChanged, sessionRec,
                    [we, sessionRec]() { sessionRec->setAfGainDb(we->afGainDb()); });
        }
    }

    // #59 RX parametric EQ model (drives RxEqPanel.qml, "RxEq" context
    // property).  The RX twin of the TX EQ — same engine, shaped on the
    // post-RXA receive audio instead of the mic.  R-2 wired
    // WdspEngine::setRxEqEngine to run engine()+analyzer() at the top of
    // dispatchAudioFrame (pre-tap; auto-bypassed in DIGU/DIGL; manual ON/OFF
    // any mode).  Persists standalone (QSettings "rxeq/*"), NOT in the TX
    // Profile (#49) — it's an RX listening setting like the RX bandwidth.
    rxEqModel_ = new EqModel(EqModel::Side::Rx, this);
    if (auto *we = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_))
        we->setRxEqEngine(rxEqModel_->engine(), rxEqModel_->analyzer());
    {
        // Restore the saved RX EQ chain (bypass + makeup + all bands).
        QSettings s;
        const QString js = s.value(QStringLiteral("rxeq/state")).toString();
        if (!js.isEmpty()) {
            const auto doc = QJsonDocument::fromJson(js.toUtf8());
            if (doc.isObject()) rxEqModel_->loadState(doc.object());
        }
        // Persist on every edit (band / bypass / makeup).  Display-only
        // analyzer options are excluded by saveState(), as on the TX side.
        auto save = [this]() {
            QSettings st;
            st.setValue(QStringLiteral("rxeq/state"),
                        QString::fromUtf8(QJsonDocument(rxEqModel_->saveState())
                                              .toJson(QJsonDocument::Compact)));
        };
        connect(rxEqModel_, &EqModel::bandsChanged, this, save);
        connect(rxEqModel_, &EqModel::bypassChanged, this, save);
        connect(rxEqModel_, &EqModel::makeupDbChanged, this, save);
    }

    // #88 speech-rack model (drives SpeechPanel.qml) — Auto-AGC + De-esser,
    // pre-EQ in the mic rack (wired via SendpTxSpeechProcessor in main.cpp).
    speechModel_ = new SpeechModel(this);
    // Standalone persistence (see the TX EQ note above) — survive restart.
    {
        QSettings s;
        const QString js = s.value(QStringLiteral("txspeech/state")).toString();
        if (!js.isEmpty()) {
            const auto doc = QJsonDocument::fromJson(js.toUtf8());
            if (doc.isObject()) speechModel_->loadState(doc.object());
        }
        connect(speechModel_, &SpeechModel::changed, this, [this]() {
            if (lyra::deskApplyQuiet()) return;
            QSettings st;
            st.setValue(QStringLiteral("txspeech/state"),
                        QString::fromUtf8(QJsonDocument(speechModel_->saveState())
                                              .toJson(QJsonDocument::Compact)));
        });
    }

    // #51 combinator model (drives CombinatorPanel.qml) — 5-band multiband
    // comp + SBC, after the EQ in the mic rack.  Wire-INERT until Stage 3
    // routes the rack through it (SendpTxCombinatorProcessor).
    combinatorModel_ = new CombinatorModel(this);
    // Standalone persistence (see the TX EQ note above) — survive restart.
    // Only the real state edits persist (bypass / params); metersChanged is a
    // poll tick and selectedBandChanged is UI-only, so neither is wired.
    {
        QSettings s;
        const QString js = s.value(QStringLiteral("txcombinator/state")).toString();
        if (!js.isEmpty()) {
            const auto doc = QJsonDocument::fromJson(js.toUtf8());
            if (doc.isObject()) combinatorModel_->loadState(doc.object());
        }
        auto save = [this]() {
            if (lyra::deskApplyQuiet()) return;
            QSettings st;
            st.setValue(QStringLiteral("txcombinator/state"),
                        QString::fromUtf8(QJsonDocument(combinatorModel_->saveState())
                                              .toJson(QJsonDocument::Compact)));
        };
        connect(combinatorModel_, &CombinatorModel::bypassChanged, this, save);
        connect(combinatorModel_, &CombinatorModel::paramsChanged, this, save);
    }

    // #52 plate-reverb model (drives PlatePanel.qml) — last native rack
    // stage, after the Combinator.  Wire-INERT until Stage 3 registers
    // SendpTxPlateProcessor.
    plateModel_ = new PlateModel(this);
    // Standalone persistence (see the TX EQ note above) — survive restart.
    {
        QSettings s;
        const QString js = s.value(QStringLiteral("txplate/state")).toString();
        if (!js.isEmpty()) {
            const auto doc = QJsonDocument::fromJson(js.toUtf8());
            if (doc.isObject()) plateModel_->loadState(doc.object());
        }
        auto save = [this]() {
            if (lyra::deskApplyQuiet()) return;
            QSettings st;
            st.setValue(QStringLiteral("txplate/state"),
                        QString::fromUtf8(QJsonDocument(plateModel_->saveState())
                                              .toJson(QJsonDocument::Compact)));
        };
        connect(plateModel_, &PlateModel::bypassChanged, this, save);
        connect(plateModel_, &PlateModel::paramsChanged, this, save);
    }

    // DX-cluster spots (pushed over TCI; drawn on the panadapter).
    spots_ = new SpotStore(prefs_, qobject_cast<lyra::ipc::HL2Stream *>(stream_),
                           qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_), this);
    // SpotHole REST feeder — a standalone DX-spot source (no SDRLogger+ /
    // cluster node needed) that pours into the same SpotStore bus.
    spotHole_ = new SpotHoleFeeder(spots_, prefs_,
                                   qobject_cast<lyra::ipc::HL2Stream *>(stream_), this);
    // DX-cluster telnet feeder — operator-chosen node into the same bus.
    dxCluster_ = new DxClusterFeeder(spots_, prefs_, this);
    // Toast when the operator's own callsign gets spotted (opt-in, with a
    // cooldown set in Settings → Network).  Tray balloon + status line.
    connect(spots_, &SpotStore::ownCallSpotted, this,
            [this](const QString &call, const QString &mode, qint64 hz,
                   const QString &text) {
        const QString mhz = QString::number(hz / 1.0e6, 'f', 3);
        const QString body = tr("%1 spotted on %2 MHz %3%4")
                                 .arg(call, mhz, mode,
                                      text.isEmpty() ? QString()
                                                     : QStringLiteral(" — ") + text);
        if (!tray_) { tray_ = new QSystemTrayIcon(windowIcon(), this); tray_->show(); }
        tray_->showMessage(tr("You've been spotted!"), body,
                           QSystemTrayIcon::Information, 8000);
        if (statusBus_) statusBus_->show(tr("★ ") + body, 8000);
        // Light the header badge (before the clocks) for a couple of minutes.
        if (spottedBadge_) {
            spottedBadge_->setText(tr("★ Spotted!"));
            spottedBadge_->setStyleSheet(
                QStringLiteral("QLabel{color:%1;font-weight:bold;}")
                    .arg(spots_ ? spots_->highlightColor()
                                : QStringLiteral("#ff4081")));
            spottedBadge_->setToolTip(body);
            if (spottedClearTimer_) spottedClearTimer_->start();
        }
    });

    // TCI server — lets loggers/cluster apps drive + read Lyra over a
    // WebSocket (Settings → Network).  START may open a stopped radio;
    // STOP must not close it or drop MOX (clients send STOP on silent
    // TCI RX audio during TX).
    tci_ = new TciServer(prefs_, qobject_cast<lyra::ipc::HL2Stream *>(stream_),
                         qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_),
                         spots_, this);
    // The TCI rx_channel_sensors S-meter broadcast reads its dBm from the
    // MeterModel (created above) so the wire matches the on-screen meter's
    // single calibration.  MeterModel outlives TciServer (both parented to
    // this window), so the raw pointer is safe for the app lifetime.
    tci_->setMeterModel(meter_);
    // Lyra ↔ SDRLogger+ Combo link: the TCI server shares the CW Console
    // contact row (CwMacros, created above) with a linked logger.  Same
    // lifetime story — both parented to this window.
    tci_->setCwMacros(cwMacros_);
    desk_ = new DeskLink(this);
    tci_->setDeskLink(desk_);
    desk_->setRxTap([this](const qint16 *pcm, int n) {
        if (tci_) tci_->offerDeskRx(pcm, n);
    });
    desk_->setMicSink([this](const qint16 *pcm, int n) {
        if (!pcm || n <= 0 || !tci_ || !tci_->deskOwnsVoice()) return;
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        if (!st || !st->moxActive()) return;
        // The laptop applies its own mic gain before packing MIC1.
        // These samples enter the modulator at unity. The host Mic
        // slider, Leveler, and Drive stay on the rack after this.
        std::vector<float> mono(static_cast<size_t>(n));
        for (int i = 0; i < n; ++i) {
            const float s = pcm[i] / 32768.0f;
            mono[static_cast<size_t>(i)] = std::clamp(s, -1.0f, 1.0f);
        }
        lyra::tci::TciTxBridge::instance().pushMono(mono);
    });
    connect(desk_, &DeskLink::statusMessage, this,
            [this](const QString &msg) {
                if (!msg.isEmpty()) statusBar()->showMessage(msg, 6000);
            });
    connect(desk_, &DeskLink::changed, this, &MainWindow::updateConnState);
    if (auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_)) {
        rx->setDeskAudioTap([this](const double *lr, int nframes) {
            if (desk_) desk_->offerRxAudio(lr, nframes);
        });
        auto syncDeskLevel = [this, rx]() {
            if (!desk_ || !desk_->attached() || desk_->isHost()) return;
            desk_->setPlayPos(rx->volume());
            desk_->setPlayMuted(rx->muted());
            desk_->setPlayPosRx2(rx->volumeRx2());
            desk_->setPlayMutedRx2(rx->mutedRx2());
            desk_->setSidetoneHz(rx->cwPitchHz());
        };
        connect(rx, &lyra::dsp::WdspEngine::volumeChanged, this, syncDeskLevel);
        connect(rx, &lyra::dsp::WdspEngine::mutedChanged, this, syncDeskLevel);
        connect(rx, &lyra::dsp::WdspEngine::volumeRx2Changed, this, syncDeskLevel);
        connect(rx, &lyra::dsp::WdspEngine::mutedRx2Changed, this, syncDeskLevel);
        connect(rx, &lyra::dsp::WdspEngine::cwPitchChanged, this, syncDeskLevel);
        connect(rx, &lyra::dsp::WdspEngine::cwPitchChanged, this, [this, rx]() {
            // Host only. The desk applies this pitch; it does not send
            // its own number back.
            if (desk_ && desk_->attached() && desk_->isHost())
                desk_->sendPitch(rx->cwPitchHz());
        });
        connect(desk_, &DeskLink::changed, this, syncDeskLevel);
        desk_->setSpectrumSource([this](float *dst, int maxN, int *center, int *span) {
            auto *engine = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
            auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
            if (!engine || !st || !center || !span) return 0;
            *center = int(st->rx1FreqHz());
            return engine->copyHostSpectrumForDesk(dst, maxN, span);
        });
        desk_->setRx2SpectrumSource([this](float *dst, int maxN, int *center, int *span) {
            auto *engine = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
            auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
            if (!engine || !st || !center || !span) return 0;
            *center = int(st->rx2FreqHz());
            return engine->copyRx2SpectrumCache(dst, maxN, span);
        });
        connect(desk_, &DeskLink::spectrumFrame, this, [this](int span) {
            if (auto *engine = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_))
                engine->postDeskSpectrum(desk_->spectrumDb(),
                                         desk_->spectrumCount(), span);
        });
        connect(desk_, &DeskLink::spectrumRx2Frame, this, [this](int span) {
            if (auto *engine = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_))
                engine->postDeskSpectrumRx2(desk_->spectrumRx2Db(),
                                            desk_->spectrumRx2Count(), span);
        });
        desk_->setCwAudioTap([this](const qint16 *left, const qint16 *right, int n) {
            auto *engine = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
            auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
            if (!engine || !left || n <= 0) return;
            const qint16 *pcm = left;
            if (right && st && st->subEnabled() && st->focusedRx() == 2)
                pcm = right;
            engine->feedRemoteCwAudio(pcm, n);
        });
    }
    connect(desk_, &DeskLink::remoteFreq, this, [this](quint32 hz) {
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
            st->setRx1FreqHz(hz);
    });
    connect(desk_, &DeskLink::remotePitch, this, [this](int hz) {
        // The freq line is the DDS. The host VFO shows DDS + this pitch
        // in CWU/CWL. Apply it here so the desk LED and spectrum marker
        // use the same offset. The host keeps its own pitch.
        if (!desk_ || desk_->isHost()) return;
        if (auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_))
            rx->setCwPitchHz(hz);
    });
    connect(desk_, &DeskLink::remoteMode, this, [this](const QString &mode) {
        if (prefs_) prefs_->setMode(mode);
    });
    connect(desk_, &DeskLink::remoteBandwidth, this, [this](int hz) {
        if (!prefs_) return;
        if (desk_ && desk_->isHost()) {
            if (prefs_->rxBandwidth() != hz) noteDeskFilters();
            lyra::setDeskApplyQuiet(true);
            prefs_->setRxBandwidth(hz);
            lyra::setDeskApplyQuiet(false);
            return;
        }
        prefs_->setRxBandwidth(hz);
    });
    connect(desk_, &DeskLink::remoteRit, this, [this](bool on, int offset) {
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        if (!st) return;
        if (desk_ && desk_->isHost()) {
            if (st->ritEnabled() != on) noteDeskRx();
            lyra::setDeskApplyQuiet(true);
            st->setRitEnabled(on);
            lyra::setDeskApplyQuiet(false);
            st->setRitOffsetHz(offset);
            return;
        }
        st->setRitEnabled(on);
        st->setRitOffsetHz(offset);
    });
    connect(desk_, &DeskLink::remoteSplit, this, [this](bool on) {
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
            st->setSplitEnabled(on);
    });
    connect(desk_, &DeskLink::remoteAgc, this, [this](const QString &mode) {
        auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
        if (!rx) return;
        const QString m = mode.toLower();
        if (desk_ && desk_->isHost()) {
            if (rx->agcMode() == m) return;
            noteDeskRx();
            lyra::setDeskApplyQuiet(true);
            rx->setAgcMode(m);
            lyra::setDeskApplyQuiet(false);
            return;
        }
        rx->setAgcMode(m);
    });
    connect(desk_, &DeskLink::remoteNr, this, [this](bool on) {
        auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
        if (!rx) return;
        if (desk_ && desk_->isHost()) {
            if (rx->nrEnabled() == on) return;
            noteDeskRx();
            lyra::setDeskApplyQuiet(true);
            rx->setNrEnabled(on);
            lyra::setDeskApplyQuiet(false);
            return;
        }
        rx->setNrEnabled(on);
    });
    connect(desk_, &DeskLink::remoteNnr, this, [this](bool on) {
        auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
        if (!rx) return;
        if (desk_ && desk_->isHost()) {
            if (rx->nnrEnabled() == on) return;
            noteDeskRx();
            lyra::setDeskApplyQuiet(true);
            rx->setNnrEnabled(on);
            lyra::setDeskApplyQuiet(false);
            return;
        }
        rx->setNnrEnabled(on);
    });
    connect(desk_, &DeskLink::remoteNb, this, [this](bool on, double strength) {
        auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
        if (!rx) return;
        if (desk_ && desk_->isHost()) {
            const bool same = rx->nbEnabled() == on
                && std::lround(rx->nbStrength() * 1000.0)
                       == std::lround(strength * 1000.0);
            if (same) return;
            noteDeskRx();
            lyra::setDeskApplyQuiet(true);
            rx->setNbEnabled(on);
            rx->setNbStrength(strength);
            lyra::setDeskApplyQuiet(false);
            return;
        }
        rx->setNbEnabled(on);
        rx->setNbStrength(strength);
    });
    connect(desk_, &DeskLink::remoteBin, this, [this](bool on, double depth) {
        if (auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_)) {
            rx->setBinEnabled(on);
            rx->setBinDepth(depth);
        }
    });
    connect(desk_, &DeskLink::remoteAnf, this, [this](bool on) {
        auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
        if (!rx) return;
        if (desk_ && desk_->isHost()) {
            if (rx->anfEnabled() == on) return;
            noteDeskRx();
            lyra::setDeskApplyQuiet(true);
            rx->setAnfEnabled(on);
            lyra::setDeskApplyQuiet(false);
            return;
        }
        rx->setAnfEnabled(on);
    });
    connect(desk_, &DeskLink::remoteLms, this, [this](bool on, double strength) {
        auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
        if (!rx) return;
        if (desk_ && desk_->isHost()) {
            const bool same = rx->lmsEnabled() == on
                && std::lround(rx->lmsStrength() * 1000.0)
                       == std::lround(strength * 1000.0);
            if (same) return;
            noteDeskRx();
            lyra::setDeskApplyQuiet(true);
            rx->setLmsEnabled(on);
            rx->setLmsStrength(strength);
            lyra::setDeskApplyQuiet(false);
            return;
        }
        rx->setLmsEnabled(on);
        rx->setLmsStrength(strength);
    });
    connect(desk_, &DeskLink::remoteApf, this, [this](bool on, double gainDb) {
        auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
        if (!rx) return;
        if (desk_ && desk_->isHost()) {
            const bool same = rx->apfEnabled() == on
                && std::lround(rx->apfGainDb() * 10.0)
                       == std::lround(gainDb * 10.0);
            if (same) return;
            noteDeskRx();
            lyra::setDeskApplyQuiet(true);
            rx->setApfEnabled(on);
            rx->setApfGainDb(gainDb);
            lyra::setDeskApplyQuiet(false);
            return;
        }
        rx->setApfEnabled(on);
        rx->setApfGainDb(gainDb);
    });
    connect(desk_, &DeskLink::remoteTxBandwidth, this, [this](int hz) {
        if (!prefs_) return;
        if (desk_ && desk_->isHost()) {
            if (prefs_->txBandwidth() != hz) noteDeskFilters();
            lyra::setDeskApplyQuiet(true);
            prefs_->setTxBandwidth(hz);
            lyra::setDeskApplyQuiet(false);
            return;
        }
        prefs_->setTxBandwidth(hz);
    });
    connect(desk_, &DeskLink::remoteTxLow, this, [this](int hz) {
        if (!prefs_) return;
        if (desk_ && desk_->isHost()) {
            if (prefs_->txFilterLow() != hz) noteDeskFilters();
            lyra::setDeskApplyQuiet(true);
            prefs_->setTxFilterLow(hz);
            lyra::setDeskApplyQuiet(false);
            return;
        }
        prefs_->setTxFilterLow(hz);
    });
    connect(desk_, &DeskLink::remoteRxLow, this, [this](int hz) {
        if (!prefs_) return;
        if (desk_ && desk_->isHost()) {
            if (prefs_->filterLow() != hz) noteDeskFilters();
            lyra::setDeskApplyQuiet(true);
            prefs_->setFilterLow(hz);
            lyra::setDeskApplyQuiet(false);
            return;
        }
        prefs_->setFilterLow(hz);
    });
    connect(desk_, &DeskLink::remoteDeskProfile, this, [this](const QByteArray &json) {
        applyDeskProfile(json);
    });
    connect(desk_, &DeskLink::remotePs, this,
            [this](int live, int fb, int att, int correcting, int cal, int fsm,
                   int d0, int d1, int spr) {
        if (!desk_ || desk_->isHost()) return;
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
            st->postDeskPureSignal(live != 0, fb, att, correcting != 0,
                                   cal, fsm, d0, d1, spr);
    });
    connect(desk_, &DeskLink::remotePsPlot, this, [this](const QByteArray &raw) {
        if (!desk_ || desk_->isHost()) return;
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        if (!st || raw.size() != 64 * 4 * 2) return;
        const auto unpack = [&raw](int off) {
            QVariantList out;
            const auto *p = reinterpret_cast<const qint16 *>(raw.constData() + off);
            out.reserve(64);
            for (int i = 0; i < 64; ++i)
                out.append(double(p[i]) / 1000.0);
            return out;
        };
        st->postDeskPsPlot(unpack(0), unpack(128), unpack(256), unpack(384));
    });
    // Desk asked to start the host radio (Reconnect radio).  Receive only:
    // Start never keys the transmitter.  Ignored while a radio is running
    // or a connect attempt is already in progress.
    connect(desk_, &DeskLink::remoteReconnect, this, [this]() {
        if (!desk_ || !desk_->isHost() || radioRunning()) return;
        if (connWatchdog_ && connWatchdog_->isActive()) return;
        statusBar()->showMessage(
            tr("Remote desk asked to reconnect the radio…"), 8000);
        onStartStop();
    });
    connect(desk_, &DeskLink::remotePsReset, this, [this]() {
        if (!desk_ || !desk_->isHost()) return;
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
            st->resetPureSignal();
    });
    connect(desk_, &DeskLink::remotePsArm, this, [this](bool on) {
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        if (!st || !desk_ || !desk_->isHost()) return;
        if (on) {
            const bool radioUp = st->isRunning()
                || (p2Bridge_ && p2Bridge_->isRunning());
            if (st->txInhibit() || !radioUp
                || st->psDigitalLockout()) {
                deskPsMs_ = 0;
                pushDeskPs();
                return;
            }
        }
        st->setPsArmed(on);
        deskPsMs_ = 0;
        pushDeskPs();
    });
    connect(desk_, &DeskLink::sessionEnded, this, [this](bool wasHost) {
        if (wasHost) {
            restoreDeskSession();
            // The desk key path can latch the Brick TX transport. That
            // latch is in memory and survives Drop / Detach. Re-prime
            // once the unkey has finished so the shack can key locally.
            QTimer::singleShot(500, this, [this]() {
                if (p2Bridge_)
                    p2Bridge_->recoverLocalTx();
            });
            return;
        }
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
            st->clearDeskPureSignal();
            st->refreshDualAdcFromSettings();
            st->setSuppressLocalTxBadge(false);
        }
        if (auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_))
            rx->clearDeskSpectrumRx2();
        if (desk_) desk_->setLocalSidetone(false);
    });
    connect(desk_, &DeskLink::remoteRadioHealth, this,
            [this](int) { updateConnState(); });
    connect(desk_, &DeskLink::remoteRig, this, [this](int protocol, const QString &) {
        if (frontEnd_) frontEnd_->setDeskProtocol(protocol);
        if (p2Bridge_ && protocol != 2 && !p2Bridge_->isRunning())
            p2Bridge_->postDeskAntenna(false, 0, 0, {});
        updateConnState();
    });
    connect(desk_, &DeskLink::remoteAntenna, this,
            [this](bool alex, int count, int mask, int trx, int rx,
                   const QString &ext) {
        if (!p2Bridge_) return;
        if (p2Bridge_->isRunning()) {
            if (!alex) return;
            p2Bridge_->setTrxAntenna(trx);
            p2Bridge_->setRxInput(rx);
            return;
        }
        p2Bridge_->postDeskAntenna(alex, count, mask, ext);
        if (!alex) return;
        p2Bridge_->setTrxAntenna(trx);
        p2Bridge_->setRxInput(rx);
    });
    connect(desk_, &DeskLink::remoteBandAntenna, this,
            [this](const QString &band, int ant, int rx) {
        if (!p2Bridge_) return;
        p2Bridge_->setAntennaForBand(band, ant);
        p2Bridge_->setRxInputForBand(band, rx);
    });
    connect(desk_, &DeskLink::remoteSub, this, [this](bool on) {
        if (desk_ && !desk_->isHost() && !on) {
            if (auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_))
                rx->clearDeskSpectrumRx2();
        }
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
            st->setSubEnabled(on);
    });
    connect(desk_, &DeskLink::remoteAdc, this, [this](int n) {
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        if (!st || !desk_ || desk_->isHost()) return;
        if (n <= 0) st->refreshDualAdcFromSettings();
        else st->setDualAdc(n > 1);
    });
    connect(desk_, &DeskLink::remoteRx2, this, [this](quint32 hz) {
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
            st->setRx2FreqHz(hz);
    });
    auto deskTxLimit = [this]() {
        const QString mode = prefs_ ? prefs_->mode().toUpper() : QString();
        if (mode == QLatin1String("CWU") || mode == QLatin1String("CWL")
            || mode == QLatin1String("CW"))
            return 150;
        return 200;
    };
    auto deskTxRefuse = [this, deskTxLimit]() -> QString {
        if (!desk_ || !desk_->voiceHeld()) return QStringLiteral("voice");
        if (tci_ && tci_->browserOwnsVoice()) return QStringLiteral("busy");
        const QString mode = prefs_ ? prefs_->mode().toUpper() : QString();
        if (mode == QLatin1String("DIGU") || mode == QLatin1String("DIGL")
            || mode == QLatin1String("DRM"))
            return QStringLiteral("mode");
        const int rtt = desk_->rttMs();
        if (rtt < 0 || rtt >= deskTxLimit()) return QStringLiteral("rtt");
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
            if (st->txInhibit()) return QStringLiteral("inhibit");
        }
        return {};
    };
    auto unkeyDesk = [this]() {
        if (desk_) {
            if (desk_->digitalWanted()) {
                desk_->setDigitalWanted(false);
                desk_->sendDigitalState(false);
            }
            desk_->setKeying(false);
        }
        if (tci_) tci_->releaseDeskDigitalInput();
        if (deskCwLatched_) {
            deskCwLatched_ = false;
            if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
                st->applyRemoteCw(false, false);
        }
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
            st->setTuneEnabled(false);
            st->setTwoToneEnabled(false);
            st->requestMox(false);
        }
    };
    connect(desk_, &DeskLink::voiceRequested, this, [this, deskTxLimit]() {
        if (!desk_ || !desk_->isHost()) return;
        if (tci_ && tci_->browserOwnsVoice()) {
            desk_->sendVoiceDeny(QStringLiteral("busy"));
            return;
        }
        if (!prefs_ || !prefs_->remotePasswordSet()) {
            desk_->sendVoiceDeny(QStringLiteral("no_password"));
            return;
        }
        if (desk_->rttMs() < 0 || desk_->rttMs() >= deskTxLimit()) {
            desk_->sendVoiceDeny(QStringLiteral("rtt"));
            return;
        }
        QString word;
        int sec = 0;
        if (!desk_->voiceGateOpen(&word, &sec)) {
            desk_->sendVoiceHold(word, sec);
            return;
        }
        QByteArray nonce(32, 0);
        auto *rng = QRandomGenerator::system();
        for (int i = 0; i < nonce.size(); ++i)
            nonce[i] = char(rng->generate() & 0xff);
        QByteArray salt;
        int iters = 0;
        prefs_->remotePasswordChallenge(&salt, &iters);
        desk_->sendVoiceChallenge(nonce, salt, iters);
    });
    connect(desk_, &DeskLink::voiceProof, this, [this](const QByteArray &mac) {
        if (!desk_ || !prefs_) return;
        const QByteArray nonce = desk_->takeVoiceNonce();
        if (nonce.isEmpty() || !prefs_->remoteVoiceProofMatches(nonce, mac)) {
            desk_->noteVoiceFail();
            return;
        }
        if (tci_ && !tci_->setDeskOwnsVoice(true)) {
            desk_->sendVoiceDeny(QStringLiteral("busy"));
            return;
        }
        desk_->noteVoiceGrant();
    });
    connect(desk_, &DeskLink::voiceEnded, this, [this]() {
        if (desk_) {
            desk_->setDigitalWanted(false);
            desk_->dropVoiceHold();
            desk_->setKeying(false);
        }
        if (tci_) tci_->setDeskOwnsVoice(false);
        if (tci_) tci_->releaseDeskDigitalInput();
        if (deskCwLatched_) {
            deskCwLatched_ = false;
            if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
                st->applyRemoteCw(false, false);
        }
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
            st->setTuneEnabled(false);
            st->setTwoToneEnabled(false);
            st->requestMox(false);
        }
        restoreDeskSession();
    });
    connect(desk_, &DeskLink::forceUnkey, this, unkeyDesk);
    connect(desk_, &DeskLink::remoteMox, this, [this, deskTxRefuse](bool on) {
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        if (!st || !desk_) return;
        if (!on) {
            if (!desk_->keying()) return;
            desk_->setKeying(false);
            st->setTuneEnabled(false);
            st->setTwoToneEnabled(false);
            st->requestMox(false);
            return;
        }
        const QString why = deskTxRefuse();
        if (!why.isEmpty()) {
            if (why != QLatin1String("voice"))
                desk_->sendVoiceDeny(why);
            desk_->sendMox(st->moxActive(), false);
            return;
        }
        desk_->setKeying(true);
        // Voice power is the Drive slider. Drop a leftover Tune-only
        // override so this key cannot go out at the Tune level, or at
        // 0 if that override was cleared without rewriting the slider.
        if (!st->tuneEnabled())
            st->setTuneDriveOverride(-1);
        st->keyedBy(QStringLiteral("Remote"));
        st->requestMox(true);
    });
    connect(desk_, &DeskLink::remoteTune, this, [this, deskTxRefuse](bool on) {
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        if (!st || !desk_) return;
        if (!on) {
            if (!desk_->keying() && !st->tuneEnabled()) return;
            desk_->setKeying(false);
            st->setTuneEnabled(false);
            st->setTwoToneEnabled(false);
            st->requestMox(false);
            return;
        }
        const QString why = deskTxRefuse();
        if (!why.isEmpty()) {
            if (why != QLatin1String("voice"))
                desk_->sendVoiceDeny(why);
            return;
        }
        desk_->setKeying(true);
        st->setTuneEnabled(true);
        st->keyedBy(QStringLiteral("Remote"));
        st->requestMox(true);
    });
    connect(desk_, &DeskLink::remoteTwoTone, this, [this, deskTxRefuse](bool on) {
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        if (!st || !desk_) return;
        if (!on) {
            if (!desk_->keying() && !st->twoToneEnabled()) return;
            desk_->setKeying(false);
            st->setTwoToneEnabled(false);
            st->requestMox(false);
            return;
        }
        const QString why = deskTxRefuse();
        if (!why.isEmpty()) {
            if (why != QLatin1String("voice"))
                desk_->sendVoiceDeny(why);
            desk_->sendTwoToneOn(false);
            return;
        }
        desk_->setKeying(true);
        st->setTwoToneEnabled(true);
        st->keyedBy(QStringLiteral("Remote"));
        st->requestMox(true);
    });
    connect(desk_, &DeskLink::remoteDigital, this, [this, deskTxLimit](bool on) {
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        if (!st || !desk_) return;
        if (!on) {
            desk_->setDigitalWanted(false);
            if (tci_) tci_->releaseDeskDigitalInput();
            if (!desk_->keying()) return;
            desk_->setKeying(false);
            st->setTuneEnabled(false);
            st->setTwoToneEnabled(false);
            st->requestMox(false);
            return;
        }
        // Same voice, busy, RTT, and inhibit gates as MOX. The DIGU
        // block stays on the laptop microphone. Digital audio uses
        // deskTxLimit: 150 ms in CW/CWU/CWL, 200 ms otherwise.
        QString why;
        if (!desk_->voiceHeld())
            why = QStringLiteral("voice");
        else if (tci_ && tci_->browserOwnsVoice())
            why = QStringLiteral("busy");
        else if (desk_->rttMs() < 0 || desk_->rttMs() >= deskTxLimit())
            why = QStringLiteral("rtt");
        else if (st->txInhibit())
            why = QStringLiteral("inhibit");
        if (!why.isEmpty()) {
            if (why != QLatin1String("voice"))
                desk_->sendVoiceDeny(why);
            desk_->sendDigitalState(false);
            return;
        }
        desk_->setDigitalWanted(true);
        desk_->setKeying(true);
        if (tci_) tci_->armDeskDigitalInput();
        if (!st->tuneEnabled())
            st->setTuneDriveOverride(-1);
        st->keyedBy(QStringLiteral("Remote"));
        st->requestMox(true);
        if (st->moxActive())
            desk_->sendDigitalState(true);
    });
    connect(desk_, &DeskLink::remoteCwEdge, this, [this, deskTxRefuse](bool key, bool ptt) {
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        if (!st || !desk_ || !desk_->isHost()) return;
        auto dropDeskCw = [this, st]() {
            if (!deskCwLatched_) return;
            deskCwLatched_ = false;
            st->applyRemoteCw(false, false);
        };
        if (!key && !ptt) {
            dropDeskCw();
            return;
        }
        const QString mode = prefs_ ? prefs_->mode().toUpper() : QString();
        const bool cw = mode == QLatin1String("CW")
                        || mode == QLatin1String("CWU")
                        || mode == QLatin1String("CWL");
        if (!cw) {
            dropDeskCw();
            return;
        }
        const QString why = deskTxRefuse();
        if (!why.isEmpty()) {
            dropDeskCw();
            if (why != QLatin1String("voice"))
                desk_->sendVoiceDeny(why);
            return;
        }
        st->applyRemoteCw(key, ptt);
        deskCwLatched_ = key || ptt;
    });
    connect(desk_, &DeskLink::changed, this, [this, deskTxLimit]() {
        if (!desk_ || !desk_->isHost()) return;
        const int rtt = desk_->rttMs();
        if (rtt >= deskTxLimit() && deskCwLatched_) {
            deskCwLatched_ = false;
            if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
                st->applyRemoteCw(false, false);
        }
        if (!desk_->keying()) return;
        if (rtt >= deskTxLimit()) {
            if (desk_->digitalWanted()) {
                desk_->setDigitalWanted(false);
                desk_->sendDigitalState(false);
                if (tci_) tci_->releaseDeskDigitalInput();
            }
            desk_->setKeying(false);
            if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
                st->setTuneEnabled(false);
                st->setTwoToneEnabled(false);
                st->requestMox(false);
            }
            desk_->sendVoiceDeny(QStringLiteral("rtt"));
        }
    });
    connect(desk_, &DeskLink::remoteFrontEnd, this, [this](int value, bool autoOn, int adc) {
        if (!frontEnd_) return;
        frontEnd_->setValue(value);
        frontEnd_->setAutoEnabled(autoOn);
        if (frontEnd_->p2Active()) frontEnd_->setAdcIndex(adc);
    });
    connect(desk_, &DeskLink::remoteSquelch, this, [this](bool on, double th) {
        auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
        if (!rx) return;
        if (desk_ && desk_->isHost()) {
            const bool same = rx->squelchEnabled() == on
                && std::lround(rx->squelchThreshold() * 1000.0)
                       == std::lround(th * 1000.0);
            if (same) return;
            noteDeskRx();
            lyra::setDeskApplyQuiet(true);
            rx->setSquelchEnabled(on);
            rx->setSquelchThreshold(th);
            lyra::setDeskApplyQuiet(false);
            return;
        }
        rx->setSquelchEnabled(on);
        rx->setSquelchThreshold(th);
    });
    connect(desk_, &DeskLink::remoteDrive, this, [this](int level) {
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
            st->setTxDriveLevel(level);
    });
    connect(desk_, &DeskLink::remoteTuneDrive, this,
            [this](int mode, int tunePct, int fixedPct) {
        if (!prefs_ || !desk_) return;
        if (desk_->isHost()) {
            const bool differ = prefs_->tuneDriveMode() != mode
                || prefs_->tuneDrivePct() != tunePct
                || prefs_->fixedTuneDrivePct() != fixedPct;
            if (differ && !deskUndoTuneDrive_) {
                deskUndoTuneMode_ = prefs_->tuneDriveMode();
                deskUndoTunePct_ = prefs_->tuneDrivePct();
                deskUndoFixedTune_ = prefs_->fixedTuneDrivePct();
                deskUndoTuneDrive_ = true;
            }
            lyra::setDeskApplyQuiet(true);
            prefs_->setTuneDriveMode(mode);
            prefs_->setTuneDrivePct(tunePct);
            prefs_->setFixedTuneDrivePct(fixedPct);
            lyra::setDeskApplyQuiet(false);
            auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
            if (!st || !st->tuneEnabled()) return;
            int pct = -1;
            if (mode == lyra::ui::Prefs::TuneDriveTune) pct = tunePct;
            else if (mode == lyra::ui::Prefs::TuneDriveFixed) pct = fixedPct;
            if (pct < 0)
                st->setTuneDriveOverride(-1);
            else
                st->setTuneDriveOverride(std::clamp(
                    int(std::lround(pct * 255.0 / 100.0)), 0, 255));
            return;
        }
        prefs_->setTuneDriveMode(mode);
        prefs_->setTuneDrivePct(tunePct);
        prefs_->setFixedTuneDrivePct(fixedPct);
    });
    connect(desk_, &DeskLink::remoteMeters, this, [this](double dbm, double fwd, double rev) {
        if (auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_))
            rx->postDeskMeter(dbm);
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
            st->postDeskPower(fwd, rev);
    });
    connect(desk_, &DeskLink::peerReady, this, [this]() {
        if (!desk_ || !desk_->isHost()) return;
        radioHealthSent_ = -1;   // new peer — send the current radio health
        pushRadioHealth();
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
        // Pitch before the DDS, so the desk's first carrier paint
        // already uses the host offset.
        if (rx) desk_->sendPitch(rx->cwPitchHz());
        if (st) desk_->sendTune(st->rx1FreqHz());
        if (prefs_) {
            desk_->sendTuneDrive(prefs_->tuneDriveMode(),
                                 prefs_->tuneDrivePct(),
                                 prefs_->fixedTuneDrivePct());
            desk_->sendMode(prefs_->mode());
            desk_->sendBandwidth(prefs_->rxBandwidth());
            desk_->sendTxBandwidth(prefs_->txBandwidth());
            desk_->sendTxLow(prefs_->txFilterLow());
            desk_->sendRxLow(prefs_->filterLow());
        }
        if (st) {
            desk_->sendAdcCount(st->dualAdc() ? 2 : 1);
            desk_->setSendRx2Audio(st->subEnabled());
            desk_->setSendRx2Spectrum(st->subEnabled() && st->dualAdc());
            desk_->sendRit(st->ritEnabled(), st->ritOffsetHz());
            desk_->sendSplit(st->splitEnabled());
            desk_->sendSub(st->subEnabled());
            desk_->sendRx2(st->rx2FreqHz());
            desk_->sendDrive(st->txDriveLevel());
            desk_->sendMox(st->moxActive(), false);
            desk_->sendTuneOn(st->tuneEnabled());
            desk_->sendTwoToneOn(st->twoToneEnabled());
        }
        if (rx) {
            desk_->sendAgc(rx->agcMode());
            desk_->sendNr(rx->nrEnabled());
            desk_->sendNnr(rx->nnrEnabled());
            desk_->sendNb(rx->nbEnabled(), rx->nbStrength());
            desk_->sendBin(rx->binEnabled(), rx->binDepth());
            desk_->sendAnf(rx->anfEnabled());
            desk_->sendLms(rx->lmsEnabled(), rx->lmsStrength());
            desk_->sendApf(rx->apfEnabled(), rx->apfGainDb());
            desk_->sendSquelch(rx->squelchEnabled(), rx->squelchThreshold());
        }
        if (p2Bridge_ && p2Bridge_->isRunning()) {
            const QString label = p2Bridge_->modelLabel().isEmpty()
                ? QStringLiteral("Protocol 2") : p2Bridge_->modelLabel();
            desk_->sendRig(2, label);
            desk_->sendFrontEnd(p2Bridge_->rxAttenuationDb(),
                                p2Bridge_->autoStep(), p2Bridge_->ddcAdc());
            if (p2Bridge_->hasAlexAntennaSelect())
                desk_->sendAntenna(true, p2Bridge_->trxAntennaCount(),
                                   p2Bridge_->rxJackMask(),
                                   p2Bridge_->trxAntenna(),
                                   p2Bridge_->rxInput(),
                                   p2Bridge_->rxExt1Label());
            else
                desk_->sendAntenna(false, 0, 0, 1, 0, {});
        } else if (st && st->isRunning()) {
            const auto rp = lyra::rig::registry::rig(
                lyra::rig::registry::activeRigId());
            const QString label = rp.label.isEmpty()
                ? lyra::rig::capabilitiesFor(rp.family).familyName : rp.label;
            desk_->sendRig(1, label.isEmpty() ? QStringLiteral("Protocol 1") : label);
            desk_->sendFrontEnd(st->lnaGainDb(), st->autoLna(), 0);
            desk_->sendAntenna(false, 0, 0, 1, 0, {});
        } else {
            desk_->sendRig(0, {});
            desk_->sendAntenna(false, 0, 0, 1, 0, {});
        }
        deskPsMs_ = 0;
        deskPlotMs_ = 0;
        pushDeskPs();
        pushDeskPlot();
    });
    connect(desk_, &DeskLink::metersTick, this, [this]() {
        if (!desk_ || !desk_->isHost()) return;
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
        const double dbm = meter_ ? meter_->rxSMeterDbm()
                                  : (rx ? rx->sMeterDbm() : -200.0);
        const double fwd = st ? st->fwdPowerCalW() : 0.0;
        const double rev = st ? st->revPowerW() : 0.0;
        desk_->sendMeters(dbm, fwd, rev);
    });
    if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
        connect(st, &lyra::ipc::HL2Stream::rx1FreqChanged, this, [this, st]() {
            if (desk_ && desk_->attached())
                desk_->sendTune(st->rx1FreqHz());
        });
        connect(st, &lyra::ipc::HL2Stream::ritChanged, this, [this, st]() {
            if (desk_ && desk_->attached())
                desk_->sendRit(st->ritEnabled(), st->ritOffsetHz());
        });
        connect(st, &lyra::ipc::HL2Stream::splitEnabledChanged, this, [this, st]() {
            if (desk_ && desk_->attached())
                desk_->sendSplit(st->splitEnabled());
        });
        connect(st, &lyra::ipc::HL2Stream::txDriveLevelChanged, this,
                [this, st](int) {
            if (desk_ && desk_->attached())
                desk_->sendDrive(st->txDriveLevel());
        });
    }
    if (prefs_) {
        connect(prefs_, &Prefs::modeChanged, this, [this]() {
            if (desk_ && desk_->attached())
                desk_->sendMode(prefs_->mode());
        });
        auto pushTuneDrive = [this]() {
            if (!desk_ || !desk_->attached() || !prefs_) return;
            desk_->sendTuneDrive(prefs_->tuneDriveMode(),
                                 prefs_->tuneDrivePct(),
                                 prefs_->fixedTuneDrivePct());
        };
        connect(prefs_, &Prefs::tuneDriveModeChanged, this, pushTuneDrive);
        connect(prefs_, &Prefs::tuneDrivePctChanged, this, pushTuneDrive);
        connect(prefs_, &Prefs::fixedTuneDrivePctChanged, this, pushTuneDrive);
        connect(prefs_, &Prefs::rxBandwidthChanged, this, [this]() {
            if (desk_ && desk_->attached())
                desk_->sendBandwidth(prefs_->rxBandwidth());
        });
        connect(prefs_, &Prefs::txBandwidthChanged, this, [this]() {
            if (desk_ && desk_->attached())
                desk_->sendTxBandwidth(prefs_->txBandwidth());
        });
        connect(prefs_, &Prefs::txFilterLowChanged, this, [this]() {
            if (desk_ && desk_->attached())
                desk_->sendTxLow(prefs_->txFilterLow());
        });
        connect(prefs_, &Prefs::filterLowChanged, this, [this]() {
            if (desk_ && desk_->attached())
                desk_->sendRxLow(prefs_->filterLow());
        });
    }
    if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
        const auto push = [this]() { pushDeskPs(); };
        connect(st, &lyra::ipc::HL2Stream::psLiveArmedChanged, this, push);
        connect(st, &lyra::ipc::HL2Stream::psFeedbackLevelChanged, this, push);
        connect(st, &lyra::ipc::HL2Stream::psAutoAttDbChanged, this, push);
        connect(st, &lyra::ipc::HL2Stream::psCorrectingChanged, this, push);
        connect(st, &lyra::ipc::HL2Stream::psCalCountChanged, this, push);
        connect(st, &lyra::ipc::HL2Stream::psFsmStateChanged, this, push);
        connect(st, &lyra::ipc::HL2Stream::psAmpPlotChanged, this, [this]() {
            pushDeskPlot();
        });
    }
    if (auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_)) {
        connect(rx, &lyra::dsp::WdspEngine::agcModeChanged, this, [this, rx]() {
            if (desk_ && desk_->attached())
                desk_->sendAgc(rx->agcMode());
        });
        connect(rx, &lyra::dsp::WdspEngine::nrChanged, this, [this, rx]() {
            if (desk_ && desk_->attached()) {
                desk_->sendNr(rx->nrEnabled());
                desk_->sendNnr(rx->nnrEnabled());
            }
        });
        connect(rx, &lyra::dsp::WdspEngine::nbChanged, this, [this, rx]() {
            if (desk_ && desk_->attached())
                desk_->sendNb(rx->nbEnabled(), rx->nbStrength());
        });
        connect(rx, &lyra::dsp::WdspEngine::binChanged, this, [this, rx]() {
            if (desk_ && desk_->attached())
                desk_->sendBin(rx->binEnabled(), rx->binDepth());
        });
        connect(rx, &lyra::dsp::WdspEngine::anfChanged, this, [this, rx]() {
            if (desk_ && desk_->attached())
                desk_->sendAnf(rx->anfEnabled());
        });
        connect(rx, &lyra::dsp::WdspEngine::lmsChanged, this, [this, rx]() {
            if (desk_ && desk_->attached())
                desk_->sendLms(rx->lmsEnabled(), rx->lmsStrength());
        });
        connect(rx, &lyra::dsp::WdspEngine::apfChanged, this, [this, rx]() {
            if (desk_ && desk_->attached())
                desk_->sendApf(rx->apfEnabled(), rx->apfGainDb());
        });
        connect(rx, &lyra::dsp::WdspEngine::squelchChanged, this, [this, rx]() {
            if (desk_ && desk_->attached())
                desk_->sendSquelch(rx->squelchEnabled(), rx->squelchThreshold());
        });
    }
    auto pushDeskRig = [this]() {
        if (!desk_ || !desk_->attached() || !desk_->isHost()) return;
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        if (p2Bridge_ && p2Bridge_->isRunning()) {
            const QString label = p2Bridge_->modelLabel().isEmpty()
                ? QStringLiteral("Protocol 2") : p2Bridge_->modelLabel();
            desk_->sendRig(2, label);
            desk_->sendFrontEnd(p2Bridge_->rxAttenuationDb(),
                                p2Bridge_->autoStep(), p2Bridge_->ddcAdc());
            if (p2Bridge_->hasAlexAntennaSelect())
                desk_->sendAntenna(true, p2Bridge_->trxAntennaCount(),
                                   p2Bridge_->rxJackMask(),
                                   p2Bridge_->trxAntenna(),
                                   p2Bridge_->rxInput(),
                                   p2Bridge_->rxExt1Label());
            else
                desk_->sendAntenna(false, 0, 0, 1, 0, {});
        } else if (st && st->isRunning()) {
            const auto rp = lyra::rig::registry::rig(
                lyra::rig::registry::activeRigId());
            const QString label = rp.label.isEmpty()
                ? lyra::rig::capabilitiesFor(rp.family).familyName : rp.label;
            desk_->sendRig(1, label.isEmpty() ? QStringLiteral("Protocol 1") : label);
            desk_->sendFrontEnd(st->lnaGainDb(), st->autoLna(), 0);
            desk_->sendAntenna(false, 0, 0, 1, 0, {});
        } else {
            desk_->sendRig(0, {});
            desk_->sendAntenna(false, 0, 0, 1, 0, {});
        }
    };
    if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
        st->setCwEdgeHook([this](bool key, bool ptt) {
            QMetaObject::invokeMethod(this, [this, key, ptt]() {
                if (!desk_ || !desk_->attached() || desk_->isHost()) return;
                desk_->sendCwEdge(key, ptt);
            }, Qt::QueuedConnection);
        });
        connect(st, &lyra::ipc::HL2Stream::txTimeoutFired, this, [this]() {
            if (!desk_ || !desk_->isHost() || !deskCwLatched_) return;
            deskCwLatched_ = false;
            if (auto *s = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
                s->applyRemoteCw(false, false);
        });
        connect(st, &lyra::ipc::HL2Stream::txInhibitChanged, this, [this](bool on) {
            if (!on || !desk_ || !desk_->isHost() || !deskCwLatched_) return;
            deskCwLatched_ = false;
            if (auto *s = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
                s->applyRemoteCw(false, false);
        });
        connect(st, &lyra::ipc::HL2Stream::runningChanged, this, pushDeskRig);
        connect(st, &lyra::ipc::HL2Stream::subEnabledChanged, this, [this, st]() {
            if (!desk_ || !desk_->attached()) return;
            if (desk_->isHost()) {
                desk_->sendAdcCount(st->dualAdc() ? 2 : 1);
                desk_->setSendRx2Audio(st->subEnabled());
                desk_->setSendRx2Spectrum(st->subEnabled() && st->dualAdc());
            }
            desk_->sendSub(st->subEnabled());
        });
        connect(st, &lyra::ipc::HL2Stream::dualAdcChanged, this, [this, st]() {
            if (!desk_ || !desk_->attached() || !desk_->isHost()) return;
            desk_->sendAdcCount(st->dualAdc() ? 2 : 1);
            desk_->setSendRx2Spectrum(st->subEnabled() && st->dualAdc());
        });
        connect(st, &lyra::ipc::HL2Stream::rx2FreqChanged, this, [this, st]() {
            if (desk_ && desk_->attached()) desk_->sendRx2(st->rx2FreqHz());
        });
        // Keyed with Enable PA off: the radio clicks but makes no real power,
        // which looks like a dead radio.  Say so; transmit is not touched.
        connect(st, &lyra::ipc::HL2Stream::moxActiveChanged, this, [this, st](bool on) {
            if (!on || st->paEnabled()) return;
            if (!st->isRunning() && !(p2Bridge_ && p2Bridge_->isRunning())) return;
            statusBar()->showMessage(
                tr("Enable PA is off: no real power out. Turn it on in "
                   "Settings > Hardware > Transmit."), 10000);
            qWarning("[tx] keyed with Enable PA off, no real power out");
        });
        connect(st, &lyra::ipc::HL2Stream::moxActiveChanged, this, [this, st](bool on) {
            if (!desk_ || !desk_->attached() || !desk_->isHost()) return;
            if (!on) {
                const bool dig = desk_->digitalWanted();
                desk_->setKeying(false);
                if (dig) {
                    desk_->setDigitalWanted(false);
                    desk_->sendDigitalState(false);
                    if (tci_) tci_->releaseDeskDigitalInput();
                }
            } else if (desk_->digitalWanted()) {
                desk_->sendDigitalState(true);
            }
            desk_->sendMox(on, on && desk_->keying());
        });
        connect(st, &lyra::ipc::HL2Stream::tuneEnabledChanged, this, [this, st](bool on) {
            if (!desk_ || !desk_->attached() || !desk_->isHost()) return;
            if (!on && !st->moxActive())
                desk_->setKeying(false);
            desk_->sendTuneOn(on);
        });
        connect(st, &lyra::ipc::HL2Stream::twoToneEnabledChanged, this, [this, st](bool on) {
            if (!desk_ || !desk_->attached() || !desk_->isHost()) return;
            if (!on && !st->moxActive())
                desk_->setKeying(false);
            desk_->sendTwoToneOn(on);
        });
        connect(st, &lyra::ipc::HL2Stream::lnaGainChanged, this, [this, st]() {
            if (!desk_ || !desk_->attached()) return;
            if (desk_->isHost()) {
                if ((p2Bridge_ && p2Bridge_->isRunning()) || !st->isRunning()) return;
                desk_->sendFrontEnd(st->lnaGainDb(), st->autoLna(), 0);
                return;
            }
            if (frontEnd_ && !frontEnd_->p2Active())
                desk_->sendFrontEnd(frontEnd_->value(), frontEnd_->autoEnabled(), 0);
        });
        connect(st, &lyra::ipc::HL2Stream::autoLnaChanged, this, [this, st]() {
            if (!desk_ || !desk_->attached()) return;
            if (desk_->isHost()) {
                if ((p2Bridge_ && p2Bridge_->isRunning()) || !st->isRunning()) return;
                desk_->sendFrontEnd(st->lnaGainDb(), st->autoLna(), 0);
                return;
            }
            if (frontEnd_ && !frontEnd_->p2Active())
                desk_->sendFrontEnd(frontEnd_->value(), frontEnd_->autoEnabled(), 0);
        });
    }
    if (p2Bridge_) {
        connect(p2Bridge_, &lyra::wire::P2RxBridge::runningChanged, this, pushDeskRig);
        connect(p2Bridge_, &lyra::wire::P2RxBridge::frontEndChanged, this, [this]() {
            if (!desk_ || !desk_->attached() || !p2Bridge_) return;
            if (desk_->isHost()) {
                if (!p2Bridge_->isRunning()) return;
                desk_->sendFrontEnd(p2Bridge_->rxAttenuationDb(),
                                    p2Bridge_->autoStep(), p2Bridge_->ddcAdc());
                if (p2Bridge_->hasAlexAntennaSelect())
                    desk_->sendAntenna(true, p2Bridge_->trxAntennaCount(),
                                       p2Bridge_->rxJackMask(),
                                       p2Bridge_->trxAntenna(),
                                       p2Bridge_->rxInput(),
                                       p2Bridge_->rxExt1Label());
                return;
            }
            if (frontEnd_ && frontEnd_->p2Active()) {
                desk_->sendFrontEnd(frontEnd_->value(), frontEnd_->autoEnabled(),
                                    frontEnd_->adcIndex());
                if (desk_->hostProtocol() == 2 && p2Bridge_->hasAlexAntennaSelect())
                    desk_->sendAntenna(true, p2Bridge_->trxAntennaCount(),
                                       p2Bridge_->rxJackMask(),
                                       p2Bridge_->trxAntenna(),
                                       p2Bridge_->rxInput(),
                                       p2Bridge_->rxExt1Label());
            }
        });
        connect(p2Bridge_, &lyra::wire::P2RxBridge::bandAntennaEdited, this,
                [this](const QString &band, int ant, int rx) {
            if (!desk_ || !desk_->attached() || !p2Bridge_) return;
            if (desk_->isHost()) {
                if (p2Bridge_->isRunning())
                    desk_->sendBandAntenna(band, ant, rx);
                return;
            }
            if (desk_->hostProtocol() == 2)
                desk_->sendBandAntenna(band, ant, rx);
        });
    }
    connect(tci_, &TciServer::remoteLockChanged, this,
            [this](const QString &text) {
                if (!text.isEmpty())
                    statusBar()->showMessage(
                        text, Prefs::kRemoteLockoutSec * 1000);
                updateTciStatus();
            });
    // Serial PTT input — a digital app (WSJT-X / VarAC / fldigi) asserts
    // RTS/DTR on a (virtual) COM port → crosses to our CTS/DSR → keys Lyra
    // (which keys the rig downstream).  Default-OFF; configured in
    // Settings → CAT / Serial.  See docs/architecture/com_port_design.md.
    serialPtt_ = new lyra::cat::SerialPtt(
        qobject_cast<lyra::ipc::HL2Stream *>(stream_), this);
    connect(serialPtt_, &lyra::cat::SerialPtt::statusMessage, this,
            [this](const QString &msg) { statusBar()->showMessage(msg, 4000); });

    // #171 — serial CW key input: a straight key / bug / external keyer's KEY
    // output wired to a COM port's CTS/DSR → keys Lyra's CW (host drives cwx).
    // Default-OFF; configured in Settings → CW.  (The HL2 KEY jack stays the
    // lower-jitter route for a paddle — gateware iambic.)
    serialCwKey_ = new lyra::cat::SerialCwKey(
        qobject_cast<lyra::ipc::HL2Stream *>(stream_), this);
    connect(serialCwKey_, &lyra::cat::SerialCwKey::statusMessage, this,
            [this](const QString &msg) { statusBar()->showMessage(msg, 4000); });

    // Kenwood CAT serial servers (logger / digital-mode rig control over
    // virtual COM ports).  Several independent instances so different apps
    // each get their own CAT port to Lyra.  PS1/PS0 drive the connect flow
    // like TciServer.  Three instances → two even columns in Settings
    // (Serial PTT + CAT 1 left, CAT 2 + CAT 3 right).
    for (int i = 1; i <= 3; ++i) {
        auto *cat = new lyra::cat::CatServer(
            QStringLiteral("cat%1").arg(i), prefs_,
            qobject_cast<lyra::ipc::HL2Stream *>(stream_),
            qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_), this);
        connect(cat, &lyra::cat::CatServer::statusMessage, this,
                [this](const QString &msg) { statusBar()->showMessage(msg, 4000); });
        connect(cat, &lyra::cat::CatServer::startRequested, this, [this]() {
            if (!radioRunning()) onStartStop();
        });
        connect(cat, &lyra::cat::CatServer::stopRequested, this, [this]() {
            if (radioRunning()) onStartStop();
        });
        catServers_.append(cat);
    }
    // Radio-lost monitor (see tickRadioWatch).  1 Hz, always running —
    // it idles cheaply while no radio is connected.
    radioWatch_ = new QTimer(this);
    radioWatch_->setInterval(1000);
    connect(radioWatch_, &QTimer::timeout, this, &MainWindow::tickRadioWatch);
    radioWatch_->start();
    // A TCI client's "start;" (SDRLogger+ sends one on every connect) must
    // only start a stopped radio.  onStartStop() toggles, so the check has
    // to cover BOTH wire paths — it used to look at the Protocol 1 stream
    // only, so with a Protocol 2 radio running it read "stopped" and the
    // toggle stopped the radio.
    connect(tci_, &TciServer::startRequested, this, [this]() {
        if (!radioRunning()) onStartStop();
    });
    // TCI STOP must not close the radio. WSJT-X sends STOP when TCI
    // RX audio drops (MOX zeros the tap). Mapping that to onStartStop
    // closed the HL2 session and TCI never recovered.
    if (tci_->enabled()) tci_->start();

    // MIDI control surface (Settings → MIDI).  Off until the operator
    // turns it on.
    {
        lyra::midi::MidiTargets t;
        t.stream = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        t.engine = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
        t.prefs  = prefs_;
        t.tci    = tci_;
        t.desk   = desk_;
        t.bands  = bandMemory_;
        t.gen    = gen_;
        t.p2     = p2Bridge_;
        t.cwMacros   = cwMacros_;
        t.memory     = memory_;
        t.txEq       = eqModel_;
        t.combinator = combinatorModel_;
        t.plate      = plateModel_;
        t.voice      = voiceKeyer_;
        t.recorder   = recorder_;
        t.profiles   = profiles_;
        t.togglePanel = [this](const QString &n) { togglePanel(n); };
        t.saveReplay  = [this] { saveReplay(); };
        if (t.stream && t.engine && t.prefs && t.bands) {
            midi_ = new lyra::midi::MidiController(t, this);
            connect(midi_, &lyra::midi::MidiController::notice, this,
                    [this](const QString &m) { statusBar()->showMessage(m, 6000); });
            // Keyboard shortcuts (Settings → Keyboard) press the same buttons.
            keys_ = new lyra::keys::KeyShortcuts(
                lyra::midi::MidiController::makeRig(t, [this](QString m) {
                    m.replace(QStringLiteral("MIDI: "), QStringLiteral("Shortcut: "));
                    statusBar()->showMessage(m, 6000);
                }, QStringLiteral("a keyboard shortcut")), this);
            connect(t.stream, &lyra::ipc::HL2Stream::moxActiveChanged, keys_,
                    [this](bool on) { if (!on) keys_->noteMoxOff(); });
            connect(qApp, &QGuiApplication::applicationStateChanged, keys_,
                    [this](Qt::ApplicationState s) {
                        if (s != Qt::ApplicationActive) keys_->releaseHeld();
                    });
        }
    }

    // Solar / HF-propagation service — fetches HamQSL, derives per-band
    // ratings for the operator's day/night.  Drives the PROP dock.  It
    // re-arms itself on a Prefs location change internally.
    solar_ = new lyra::solar::SolarService(prefs_, this);
    qrv_ = new lyra::qrv::QrvClient(this);
    if (prefs_) {
        qrv_->prefillCallsignIfEmpty(prefs_->callsign());
        connect(prefs_, &Prefs::callsignChanged, this, [this]() {
            if (qrv_)
                qrv_->prefillCallsignIfEmpty(prefs_->callsign());
        });
    }
    auto syncQrv = [this]() {
        if (!qrv_)
            return;
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        const bool p1 = st && st->isRunning();
        const bool p2 = p2Bridge_ && p2Bridge_->isRunning();
        qrv_->setRadioConnected(p1 || p2);
        auto *eng = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
        const qint64 hz = st ? static_cast<qint64>(st->rx1FreqHz()) : 0;
        qrv_->setVfo(hz, eng ? eng->mode() : QString());
    };
    if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
        connect(st, &lyra::ipc::HL2Stream::runningChanged, this, syncQrv);
        connect(st, &lyra::ipc::HL2Stream::rx1FreqChanged, this, syncQrv);
    }
    if (auto *eng = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_)) {
        connect(eng, &lyra::dsp::WdspEngine::modeChanged, this, syncQrv);
    }
    connect(p2Bridge_, &lyra::wire::P2RxBridge::runningChanged, this, syncQrv);
    syncQrv();

    // #193 Companion-app launcher.  When the operator EXPLICITLY picks a profile
    // (Settings "Load" or the front quick-recall dock → ProfileManager
    // ::userLoaded), optionally launch that profile's digital-mode app
    // (VarAC/MSHV/…) after a short delay so Lyra's CAT server + VAC come up
    // first.  Per-machine binding; never fires on the automatic mode-change
    // auto-recall or the startup default; never auto-closes the app.
    companion_ = new lyra::profile::CompanionLauncher(this);
    if (profiles_)
        connect(profiles_, &lyra::profile::ProfileManager::userLoaded,
                companion_, &lyra::profile::CompanionLauncher::launchFor);
    connect(companion_, &lyra::profile::CompanionLauncher::statusMessage,
            this, [this](const QString &m) { statusBar()->showMessage(m, 5000); });

    // NCDXF beacon auto-follow engine (drives the Solar panel's Follow
    // dropdown).  Needs the stream to QSY + Prefs to set CWU.
    ncdxfFollow_ = new NcdxfFollow(
        prefs_, qobject_cast<lyra::ipc::HL2Stream *>(stream_), this);

    // USB-BCD amp band output — follows the band off the stream's freq.
    qInfo("[startup] opening USB-BCD (if enabled)");
    usbBcd_ = new UsbBcd(this);
    qInfo("[startup] USB-BCD ctor finished");
    if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
        connect(st, &lyra::ipc::HL2Stream::rx1FreqChanged, usbBcd_,
                [this, st]() {
                    usbBcd_->applyForFreq(
                        static_cast<quint32>(st->ddsHzForRf(st->rx1FreqHz())));
                });
        usbBcd_->applyForFreq(
            static_cast<quint32>(st->ddsHzForRf(st->rx1FreqHz())));
        qInfo("[startup] USB-BCD applyForFreq done");

        // Band-plan in/out-of-band advisory: on a band-state transition
        // post a status message (gated like old Lyra on the edge-warning
        // layer + a real region).  The red edge lines are the visual half.
        connect(st, &lyra::ipc::HL2Stream::txBandChangeBlocked, this,
                [this]() {
            statusBar()->showMessage(
                tr("Frequency change ignored while transmitting."), 4000);
        });
        // RPT (FM repeater offset) dropped because RX1 crossed a band
        // edge — the stream already turned split off and parked VFO B on
        // the new band; this is the operator-visible half (DL1VE).
        connect(st, &lyra::ipc::HL2Stream::rptDropped, this,
                [this](const QString &leftBand) {
            statusBus_->show(tr("RPT off — left %1").arg(leftBand), 4000);
        });
        connect(st, &lyra::ipc::HL2Stream::rx1FreqChanged, this,
                [this, st]() {
            if (!prefs_->bandPlanEdges()
                || prefs_->bandPlanRegion() == QLatin1String("NONE")) {
                lastBandState_ = -1;
                return;
            }
            const double f = double(st->rx1FreqHz());
            const int xv = xvtr_ ? xvtr_->matchingSlot(static_cast<qint64>(st->rx1FreqHz()))
                                 : -1;
            const QString name = xv >= 0 ? xvtr_->slotName(xv)
                                         : bandPlan_->bandContaining(f);
            const int inb = name.isEmpty() ? 0 : 1;
            if (inb == lastBandState_) return;
            lastBandState_ = inb;
            if (inb && xv >= 0)
                statusBus_->show(tr("Xvtr: %1").arg(name), 2500);
            else if (inb)
                statusBus_->show(tr("In band: %1  (%2)")
                                     .arg(name, prefs_->bandPlanRegion()), 2500);
            else
                statusBus_->show(tr("⚠ Out of band — %1 MHz is outside the "
                                    "%2 amateur allocations")
                                     .arg(f / 1.0e6, 0, 'f', 3)
                                     .arg(prefs_->bandPlanRegion()), 5000);
        });

        // NOTE: the TX-time out-of-band advisory is rendered as a prominent,
        // live-updating banner on the panadapter (PanadapterPanel.qml
        // `txWarn` + banner), NOT a corner status message — it is emission-
        // aware (occupied bandwidth, not just the dial carrier) and its
        // reactive bindings re-check on every dial/bandwidth change WHILE
        // keyed, so tuning past the edge mid-transmit warns immediately.
        // Advisory only; nothing inhibits TX.
    }
    connect(usbBcd_, &UsbBcd::statusMessage, this, [](const QString &) {});

    // No central widget content: the old Main.qml dev scaffold (Log +
    // wire-stats banner + Found-radios) is retired — discovery moved to
    // Settings → Hardware, the log lives in the launching console, and
    // the wire-stats banner is past its usefulness.  A zero-height
    // placeholder collapses the central area so the docks (panadapter on
    // top, control panels below) fill the whole window — reclaiming the
    // real estate the scaffold used to waste.
    auto *placeholder = new QWidget(this);
    placeholder->setMaximumHeight(0);
    setCentralWidget(placeholder);

    // Native Save-Profile dialog helper — must exist before buildDocks()
    // (makeQuick exposes it to the ProfilePanel as the ProfileUi context
    // property).  `this` is the dialog parent.
    if (profiles_)
        profileUi_ = new ProfileUi(profiles_, prefs_, this);

    // Drag-to-dock controller — installed as the event filter on every custom
    // dock title bar (makeDockTitleBar), so it MUST exist before buildDocks().
    // A committed drag persists the layout immediately (save-on-commit).
    dragController_ = new DockDragController(this, &docks_, this);
    // Chip-summoned tool windows (TX/RX DSP racks, CW console, CW decoder) are
    // float-only: the controller must free-move them and NEVER dock them.
    dragController_->setFloatOnlyPredicate(&isChipSummonedPanel);
    connect(dragController_, &DockDragController::layoutChanged,
            this, &MainWindow::saveLayout);

    helpHint_ = new HelpHint(prefs_, this);

    qWarning("[startup] building dock shells (QML deferred until window shown)");
    buildDocks();      // populate docks_ (so the View menu can list them)
    helpCard_ = new HelpCard(this, helpHint_, prefs_, &docks_);
    qWarning("[startup] dock shells ready");
    buildMenus();      // File / View (dock toggles + Lock) / Help
    buildToolbar();
    qInfo("[startup] restoring layout");
    restoreLayout();   // geometry + dock state + lock state
    // QML min-heights land after show.  Keep restore/factory quiet until
    // then so 0.25.20 float-memory and layout-undo do not treat load as
    // an operator drag (GitHub #20).
    connect(this, &MainWindow::docksReady, this, [this]() {
        QTimer::singleShot(500, this, [this]() {
            if (layoutUseFactory_)
                layoutCurrent_ = saveState();
            layoutRestoring_ = false;
        });
    });
    QTimer::singleShot(4000, this, [this]() {
        if (!layoutRestoring_)
            return;
        if (layoutUseFactory_)
            layoutCurrent_ = saveState();
        layoutRestoring_ = false;
    });
    if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
        connect(st, &lyra::ipc::HL2Stream::subEnabledChanged,
                this, &MainWindow::syncRx2Pan);
        connect(st, &lyra::ipc::HL2Stream::dualAdcChanged,
                this, &MainWindow::syncRx2Pan);
    }
    if (prefs_) {
        connect(prefs_, &Prefs::subLayoutEnabledChanged,
                this, &MainWindow::syncRx2Pan);
        connect(prefs_, &Prefs::subLayoutSlotChanged,
                this, &MainWindow::syncRx2Pan);
    }
    syncRx2Pan();
    qInfo("[startup] layout restored");
    if (const QSize ts = testWindowSize(); ts.isValid()) {
        // Un-maximize first: restoreLayout() may have set WindowMaximized, and
        // resize() on a maximized window is ignored.
        setWindowState(windowState() & ~Qt::WindowMaximized);
        resize(ts);
        // Say WHICH layout this session came up in, right in the title bar —
        // a screenshot then answers "did the factory layout actually apply?"
        // without anyone having to infer it from the pixels.
        setWindowTitle(windowTitle()
                       + tr("  —  TEST %1×%2  ·  LAYOUT SAVING DISABLED  ·  %3")
                             .arg(ts.width()).arg(ts.height()).arg(layoutSource_));
        qWarning("[TEST] window forced to %dx%d logical px; saveLayout() and "
                 "flushLayoutToSettings() are suppressed for this session",
                 ts.width(), ts.height());
    }
    initLayoutUndo();  // baseline snapshot + hook dock move/float signals
    if (!qEnvironmentVariableIsEmpty("LYRA_DUMP_MINS"))
        QTimer::singleShot(1200, this, &MainWindow::dumpDockMinimums);
    // Backup & Restore — roll an automatic settings snapshot every N launches
    // (Settings → Backup & Restore).  Reads last session's persisted config,
    // so this is a genuine "last known good" you can fall back to.
    lyra::backup::autoSnapshotOnLaunch();

    // One-time gentle hint at the panel-arranging UX (answers tester
    // "what is an edge?" confusion).  Shown once ever, then the QSettings
    // flag suppresses it; the View menu's layout actions remain the
    // permanent discovery path.
    if (!QSettings().value(QStringLiteral("ui/dockHintShown"), false).toBool()) {
        statusBar()->showMessage(
            tr("Tip: drag a panel's title bar to move or re-dock it (a cyan "
               "guide shows where it will land) • double-click the title to "
               "float it • drag the bar between panels to resize • "
               "View ▸ Reset to default layout if things get messy"),
            16000);
        QSettings().setValue(QStringLiteral("ui/dockHintShown"), true);
    }
}

// LYRA_DUMP_MINS=1 — write out what every dock ACTUALLY needs, and what the
// window as a whole therefore needs.  This is how the published minimum screen
// size gets decided: by measuring the panels rather than estimating them.
//
// Read it like Qt does.  Panel widths SUM across a dock row; panel heights take
// the MAX of the row.  So the window's minimum height is the sum of its rows'
// tallest panels plus the panadapter plus the menu/toolbar/status chrome — and
// that sum is what has to fit inside the screen's available height (i.e. what's
// left after the taskbar).
void MainWindow::dumpDockMinimums() {
    const QString path = QCoreApplication::applicationDirPath()
                         + QStringLiteral("/lyra_min_sizes.txt");
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return;
    QTextStream ts(&f);

    ts << "Lyra dock minimum sizes (logical px)\n";
    ts << "====================================\n\n";
    ts << "qtMinW/qtMinH = what Qt currently enforces (dock, incl. title bar)\n"
          "declW/declH   = the panel's own honest floor (QML lyraMinWidth/Height)\n"
          "The width Qt reports is meaningless until declW is pushed as a real\n"
          "minimum — SizeRootObjectToView throws the QML root's size away.\n\n";
    ts << QStringLiteral("%1 %2 %3 %4 %5   %6\n")
              .arg(QStringLiteral("dock"), -14)
              .arg(QStringLiteral("qtMinW"), 7)
              .arg(QStringLiteral("qtMinH"), 7)
              .arg(QStringLiteral("declW"), 7)
              .arg(QStringLiteral("declH"), 7)
              .arg(QStringLiteral("state"));
    ts << QString(62, QLatin1Char('-')) << "\n";

    QStringList names = docks_.keys();
    names.sort();
    for (const QString &n : std::as_const(names)) {
        QDockWidget *d = docks_.value(n);
        if (!d) continue;
        const QSize m = d->minimumSizeHint();
        int dw = -1, dh = -1;
        if (auto *qw = qobject_cast<QQuickWidget *>(d->widget())) {
            if (QObject *r = qw->rootObject()) {
                const QVariant vw = r->property("lyraMinWidth");
                const QVariant vh = r->property("lyraMinHeight");
                if (vw.isValid()) dw = vw.toInt();
                if (vh.isValid()) dh = vh.toInt();
            }
        }
        ts << QStringLiteral("%1 %2 %3 %4 %5   %6\n")
                  .arg(n, -14)
                  .arg(m.width(), 7)
                  .arg(m.height(), 7)
                  .arg(dw < 0 ? QStringLiteral("-") : QString::number(dw), 7)
                  .arg(dh < 0 ? QStringLiteral("-") : QString::number(dh), 7)
                  .arg(!d->isVisible()  ? QStringLiteral("closed")
                       : d->isFloating() ? QStringLiteral("floating")
                                         : QStringLiteral("docked"));
    }

    const QSize win = minimumSizeHint();
    ts << "\nwindow minimumSizeHint : " << win.width() << " x " << win.height()
       << "\nwindow size now        : " << width() << " x " << height() << "\n";
    if (menuBar())   ts << "menu bar height        : " << menuBar()->height() << "\n";
    if (statusBar()) ts << "status bar height      : " << statusBar()->height() << "\n";
    for (const QScreen *sc : QGuiApplication::screens()) {
        ts << "screen " << sc->geometry().width() << "x" << sc->geometry().height()
           << "  available " << sc->availableGeometry().width() << "x"
           << sc->availableGeometry().height() << "\n";
    }
    statusBar()->showMessage(tr("Wrote dock minimums to %1").arg(path), 10000);
    qInfo("[mins] wrote %s", qUtf8Printable(path));
}

void MainWindow::setUpDriveWatts() {
    DriveWattsLinks l;
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    l.enabled = [st]() { return st && st->driveInWatts(); };
    l.top     = [st]() { return st ? st->driveWattsTop() : 0.0; };
    l.watts   = [this]() { return driveWattsNow(); };
    driveWatts_ = new DriveWatts(std::move(l), this);
    using S = lyra::ipc::HL2Stream;
    if (st)
        for (auto sig : {&S::powerCalChanged, &S::rx1FreqChanged, &S::rx2FreqChanged,
                         &S::splitEnabledChanged, &S::runningChanged})
            connect(st, sig, driveWatts_, &DriveWatts::refreshSoon);
    if (p2Bridge_)
        connect(p2Bridge_, &lyra::wire::P2RxBridge::runningChanged, driveWatts_,
                &DriveWatts::refreshSoon);
    if (prefs_)
        for (auto sig : {&Prefs::modeChanged, &Prefs::digitalDriveEnabledChanged,
                         &Prefs::digitalDrivePctChanged})
            connect(prefs_, sig, driveWatts_, &DriveWatts::refreshSoon);
    driveWatts_->refreshSoon();
}

QQuickWidget *MainWindow::makeQuick(const QString &qmlFile) {
    if (!driveWatts_) setUpDriveWatts();
    auto *qw = new QQuickWidget(this);
    qw->setResizeMode(QQuickWidget::SizeRootObjectToView);
    // Expose all four services to every panel; each binds what it uses.
    qw->rootContext()->setContextProperty(
        QStringLiteral("Discovery"), discovery_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Stream"), stream_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("DeskLink"), desk_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("FrontEnd"), frontEnd_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("P2Bridge"), p2Bridge_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Wdsp"), wdsp_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("WdspEngine"), wdspEngine_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Prefs"), prefs_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Help"), help_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("HelpHint"), helpHint_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Bands"), bands_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("BandPlan"), bandPlan_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Status"), statusBus_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("BandMemory"), bandMemory_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("AgcMemory"), agcMemory_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("DriveWatts"), driveWatts_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Gen"), gen_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Xvtr"), xvtr_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Time"), time_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Memory"), memory_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Eibi"), eibi_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Spots"), spots_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Meter"), meter_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Tuner"), tuner_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Profiles"), profiles_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("ProfileUi"), profileUi_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Eq"), eqModel_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("RxEq"), rxEqModel_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Speech"), speechModel_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Combinator"), combinatorModel_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Plate"), plateModel_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("CwMacros"), cwMacros_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Clips"), clipBank_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("VoiceKeyer"), voiceKeyer_);
    qw->rootContext()->setContextProperty(
        QStringLiteral("Recorder"), recorder_);   // #201 session recorder
    qw->rootContext()->setContextProperty(
        QStringLiteral("Converter"), converter_); // #201 offline MP4 converter
    qw->setProperty("lyraQmlFile", qmlFile);
    // Crash-guard tightening: the moment ANY panel swaps its first frame,
    // the RHI / GPU / scene-graph path has provably built + rendered, so
    // drop the graphics "startup pending" sentinel NOW rather than waiting
    // for the 2 s timer in main.cpp.  Otherwise a crash that lands AFTER
    // the UI is up but before that timer (e.g. a DSP/network fault "when
    // audio hits") leaves the sentinel set and the NEXT launch wrongly
    // steps the graphics backend down + can reset the layout — the mis-
    // attribution this fixes.  One-shot (gfxSentinelCleared_ guard) and
    // self-disconnecting; the 2 s timer remains the fallback if no frame
    // ever swaps.  A genuine GPU crash happens DURING scene-graph build,
    // before any frameSwapped, so it still leaves the sentinel set and the
    // ladder still arms — this only clears it once graphics is proven good.
    if (QQuickWindow *qwin = qw->quickWindow()) {
        auto conn = std::make_shared<QMetaObject::Connection>();
        *conn = connect(qwin, &QQuickWindow::frameSwapped, this,
                        [this, conn]() {
            if (!gfxSentinelCleared_) {
                gfxSentinelCleared_ = true;
                QSettings().setValue(QStringLiteral("ui/gfxStartupPending"),
                                     false);
            }
            QObject::disconnect(*conn);
        });
    }
    // setSource is deferred until after the native window exists
    // (loadDeferredQuickSources).  Calling it here hangs the software
    // scene-graph on some Intel UHD machines — ctor never returns.
    return qw;
}

void MainWindow::finishQuickSource(QQuickWidget *qw, const QString &qmlFile) {
    if (!qw) return;
    qw->setSource(QUrl(QStringLiteral("qrc:/qt/qml/Lyra/src/qml/") + qmlFile));
    // First dock QML that builds is proof the chosen RHI is alive.  Clear
    // the crash-ladder sentinel here (not only on frameSwapped / the 2 s
    // timer) so a restart while later docks are still loading cannot be
    // misread as a GPU crash.
    if (!gfxSentinelCleared_ && qw->status() != QQuickWidget::Error) {
        gfxSentinelCleared_ = true;
        QSettings().setValue(QStringLiteral("ui/gfxStartupPending"), false);
    }
    // Diagnostic: if a panel's QML fails to load, the QQuickWidget goes
    // blank — dump the errors so we don't have to guess.
    if (qw->status() == QQuickWidget::Error) {
        QFile f(QCoreApplication::applicationDirPath()
                + QStringLiteral("/lyra_qml_err.txt"));
        if (f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            QTextStream ts(&f);
            ts << "== " << qmlFile << " ==\n";
            for (const auto &e : qw->errors()) {
                ts << e.toString() << "\n";
            }
        }
    }
    // Collapsible panels (EqPanel/SpeechPanel) expose a `collapsed` bool.
    // Drive the host dock's height off it so collapse shrinks the WHOLE dock
    // to the title strip (SizeRootObjectToView ignores QML implicitHeight, so
    // C++ has to clamp the widget).  Stash the host widget on the root so the
    // slot can find it via sender(); panels start expanded (no-op until used).
    QObject *root = qw->rootObject();
    const bool collapsible = root && root->property("collapsed").isValid();
    if (collapsible) {
        root->setProperty("_lyraHostQw", QVariant::fromValue<QObject *>(qw));
        connect(root, SIGNAL(collapsedChanged()),
                this, SLOT(syncCollapsibleDock()));
    }

    // Give Qt an honest minimum HEIGHT for the panel.
    //
    // SizeRootObjectToView stretches the QML root to the widget and DISCARDS the
    // root's implicit size — so Qt is told this panel's minimum is essentially
    // zero, and a dock row will happily come up smaller than the content needs.
    // The QQuickWidget then simply CLIPS what doesn't fit: the panel silently
    // loses controls off its edge, with no scrollbar and no cue that anything is
    // missing (the Tuning panel's RIT/XIT row, DisplayPanel's Spec FPS and WF
    // sliders).  Pushing a real minimum back to Qt makes that impossible.
    //
    // Prefer the panel's declared `lyraMinHeight` — its honest FLOOR, measured
    // from the content — over implicitHeight, which is only its PREFERRED size.
    // Conflating the two overstates what a panel needs (the panadapter prefers
    // 360px but is perfectly usable at 200), and an overstated minimum is how
    // you end up with a window that refuses to fit the screen.
    //
    // HEIGHT only, deliberately.  Minimum heights take the MAX across a dock
    // row, so they cost at most the tallest panel in it.  Minimum WIDTHS SUM
    // across a row, so they are only safe once we know the whole budget adds up.
    //
    // Skipped for collapsible panels: syncCollapsibleDock() drives their height
    // from C++ and calls setMinimumHeight(0) on expand, which would delete this.
    if (root && !collapsible) {
        const QVariant declared = root->property("lyraMinHeight");
        const int h = declared.isValid()
                          ? declared.toInt()
                          : qRound(root->property("implicitHeight").toReal());
        if (h > 0) qw->setMinimumHeight(h);
    }
}

void MainWindow::loadDeferredQuickSources() {
    if (!quickSourcesPending_) return;
    quickSourcesPending_ = false;
    qWarning("[startup] loading QML docks");

    auto loadDock = [this](const QString &name) {
        QDockWidget *d = docks_.value(name);
        if (!d) return;
        auto *qw = d->findChild<QQuickWidget *>();
        if (!qw) return;
        const QString qml = qw->property("lyraQmlFile").toString();
        if (qml.isEmpty()) return;
        qWarning("[startup] dock '%s' QML %s ...",
                 qPrintable(name), qPrintable(qml));
        QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        finishQuickSource(qw, qml);
        qw->setProperty("lyraQmlFile", QVariant());
        qWarning("[startup] dock '%s' QML %s done",
                 qPrintable(name), qPrintable(qml));
        QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    };

    // Visible front-panel docks first so the window paints something
    // before chip-summoned (hidden) panels build their scene graphs.
    for (const QString &name : dockQmlOrder_) {
        if (!isChipSummonedPanel(name)) loadDock(name);
    }
    for (const QString &name : dockQmlOrder_) {
        if (isChipSummonedPanel(name)) loadDock(name);
    }
    qWarning("[startup] docks ready");
    docksReadyEmitted_ = true;
    emit docksReady();
}

void MainWindow::showEvent(QShowEvent *event) {
    QMainWindow::showEvent(event);
    if (quickSourcesPending_)
        QTimer::singleShot(0, this, &MainWindow::loadDeferredQuickSources);
    // 1 Hz GUI-thread heartbeat.  Healthy ticks stay silent so the
    // operator log is not a WARN every second.  If a tick is late,
    // `[hb] gui stall N ms` is the gap; copy the log while frozen —
    // later lines from other threads still flush.
    static bool hbArmed = false;
    if (!hbArmed) {
        hbArmed = true;
        auto *hb = new QTimer(this);
        hb->setInterval(1000);
        connect(hb, &QTimer::timeout, this, [last = QElapsedTimer()]() mutable {
            if (!last.isValid()) {
                last.start();
                return;
            }
            const qint64 ms = last.restart();
            if (ms >= 1500)
                qWarning("[hb] gui stall %lld ms", static_cast<long long>(ms));
        });
        hb->start();
    }
}

namespace {
// True while a snapshot PNG is still being written.  At the faster rates a
// slow disk (or OneDrive syncing the folder) could otherwise stack saves
// behind each other; the next grab is skipped until the last one lands.
std::atomic<bool> g_snapWriteBusy{false};
} // namespace

lyra::kiwi::Tune MainWindow::webTune() const
{
    // The receiver you are working with: RX1, or RX2 when it has the focus.
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    auto *en = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
    if (!st || !en) return {};
    const bool rx2 = st->focusedRx() == 2;
    return rx2
        ? lyra::kiwi::tuneFor(st->rx2FreqHz(), en->modeRx2(),
                              en->passbandLowHzRx2(), en->passbandHighHzRx2(),
                              en->markerOffsetHzRx2())
        : lyra::kiwi::tuneFor(st->rx1FreqHz(), en->mode(),
                              en->passbandLowHz(), en->passbandHighHz(),
                              en->markerOffsetHz());
}

void MainWindow::openWebPage(const lyra::WebReceiver &r)
{
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    const bool rx2 = st && st->focusedRx() == 2;
    const qint64 hz = !st ? 0 : rx2 ? st->rx2FreqHz() : st->rx1FreqHz();
    const QString mode = !prefs_ ? QString()
        : rx2 ? prefs_->modeRx2() : prefs_->mode();
    bool tuned = false;
    const QUrl u = lyra::WebReceivers::link(r, hz, mode, &tuned);
    const QString nm = lyra::WebReceivers::displayName(r);
    if (!QDesktopServices::openUrl(u))
        statusBar()->showMessage(
            tr("Couldn't open %1 in your browser.").arg(nm), 8000);
    else if (tuned)
        statusBar()->showMessage(
            tr("Opened %1 on %2 kHz %3. Pick it again after you tune.")
                .arg(nm).arg(double(hz) / 1000.0, 0, 'f', 2).arg(mode), 8000);
    else
        statusBar()->showMessage(
            tr("Opened %1. Tune it on its own page.").arg(nm), 8000);
}

void MainWindow::openKiwi(const lyra::WebReceiver &r)
{
    if (!kiwiDlg_) {
        kiwiDlg_ = new KiwiDialog(this);
        KiwiDialog *k = kiwiDlg_;
        k->setBrowserOpener(
            [this](const lyra::WebReceiver &w) { openWebPage(w); });
        k->setTuneProvider([this] { return webTune(); });
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        auto *en = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
        if (st) {
            using S = lyra::ipc::HL2Stream;
            connect(st, &S::rx1FreqChanged, k, &KiwiDialog::tuneChanged);
            connect(st, &S::rx2FreqChanged, k, &KiwiDialog::tuneChanged);
            connect(st, &S::focusedRxChanged, k, &KiwiDialog::tuneChanged);
            // CW can key without MOX on the HL2, so both count.
            auto tx = [this, st, k] {
                k->setTransmitting(st->moxActive() || st->cwKeyingActive()
                                   || (desk_ && desk_->moxLit()));
            };
            connect(st, &S::moxActiveChanged, k, tx);
            connect(st, &S::cwKeyingActiveChanged, k, tx);
            if (desk_) connect(desk_, &DeskLink::changed, k, tx);
            tx();
        }
        if (en) {
            using E = lyra::dsp::WdspEngine;
            connect(en, &E::modeChanged, k, &KiwiDialog::tuneChanged);
            connect(en, &E::modeRx2Changed, k, &KiwiDialog::tuneChanged);
            connect(en, &E::passbandChanged, k, &KiwiDialog::tuneChanged);
            connect(en, &E::passbandRx2Changed, k, &KiwiDialog::tuneChanged);
            connect(k, &KiwiDialog::radioQuiet, en, &E::setListenAway);
            connect(k, &KiwiDialog::speakerLevel, en,
                    &E::setOtherSpeakerLevel);
        }
    }
    kiwiDlg_->show();
    kiwiDlg_->raise();
    kiwiDlg_->activateWindow();
    kiwiDlg_->listenTo(r);
}

void MainWindow::openPlayer(const QString &dir)
{
    using lyra::recorder::RecorderEngine;
    if (!playerDlg_) {
        playerDlg_ = new PlayerDialog(this);
        PlayerDialog *p = playerDlg_;
        p->setRootProvider([this] { return recorder_->recordRoot(); });
        p->setRecordingProvider([this] {
            return recorder_->isRecording() ? recorder_->sessionDir() : QString();
        });
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
            p->setTxActiveProbe([this, st] {
                return st->moxActive() || (desk_ && desk_->moxLit());
            });
            connect(st, &lyra::ipc::HL2Stream::moxActiveChanged, p,
                    [p](bool on) { if (on) p->stopForTransmit(); });
        }
        if (voiceKeyer_) {
            lyra::tx::VoiceKeyer *vk = voiceKeyer_;
            PlayerDialog::OnAir a;
            a.enabled = [vk] { return vk->live(); };
            a.enable  = [vk](bool on) { vk->setLive(on); };
            a.send    = [this, vk](std::vector<float> m) {
                if (desk_ && desk_->deskSide())
                    return tr("Not from the remote desk: the radio is at the "
                              "other end.");
                return vk->sendRecording(std::move(m));
            };
            a.sending = [vk] { return vk->sendingRecording(); };
            a.stop    = [vk] { vk->stop(); };
            a.levelDb = [vk] { return vk->sendLevelDb(); };
            a.setLevelDb = [vk](double db) { vk->setSendLevelDb(db); };
            a.maxSec  = lyra::tx::VoiceKeyer::kSendMaxSec;
            p->setOnAir(std::move(a));
            connect(vk, &lyra::tx::VoiceKeyer::liveChanged, p,
                    &PlayerDialog::syncOnAir);
        }
        // Remote desk: the radio that transmits is at the other end.
        if (desk_)
            connect(desk_, &DeskLink::changed, p,
                    [this, p] { if (desk_->moxLit()) p->stopForTransmit(); });
        connect(recorder_, &RecorderEngine::sessionReleaseRequested, p,
                &PlayerDialog::releaseSession);
        connect(recorder_, &RecorderEngine::sessionsChanged, p,
                &PlayerDialog::refreshList);
        connect(recorder_, &RecorderEngine::sessionFinished, p,
                &PlayerDialog::refreshList);
    }
    playerDlg_->openSession(dir);
    playerDlg_->show();
    playerDlg_->raise();
    playerDlg_->activateWindow();
}

void MainWindow::saveRecorderSnapshotImage(const QImage &img)
{
    if (!recorder_ || !recorder_->isRecording()) return;
    if (img.isNull() || img.size().isEmpty()) return;
    const QString path = recorder_->reserveSnapshotFile();
    const QString dir  = recorder_->sessionDir();
    const qint64 freq = stream_ ? stream_->property("rx1FreqHz").toLongLong() : 0;
    const QString mode = prefs_ ? prefs_->mode() : QString();
    const double audioSec = recorder_->audioPositionSec();
    // PNG compression of a full panadapter frame takes long enough on the
    // main thread to hitch the display and audio every snapshot. Encode and
    // write on a pool thread; record the manifest entry back on this thread
    // once the file exists, and only if the same session is still running.
    QPointer<MainWindow> self(this);
    g_snapWriteBusy.store(true, std::memory_order_release);
    QThreadPool::globalInstance()->start([self, img, path, dir, freq, mode, audioSec]() {
        QElapsedTimer t;
        t.start();
        const bool ok = img.save(path, "PNG");
        const qint64 ms = t.elapsed();
        g_snapWriteBusy.store(false, std::memory_order_release);
        QMetaObject::invokeMethod(qApp, [self, ok, ms, path, dir, freq, mode, audioSec]() {
            if (!self || !self->recorder_) return;
            qInfo("[rec] snapshot write %lld ms (%s)", static_cast<long long>(ms),
                  ok ? "ok" : "failed");
            if (!ok) {
                self->statusBar()->showMessage(
                    tr("Couldn't write the panadapter snapshot."), 4000);
                return;
            }
            if (!self->recorder_->isRecording()
                || self->recorder_->sessionDir() != dir)
                return;
            self->recorder_->noteSnapshot(path, freq, mode, audioSec);
        });
    });
}

namespace {
// QWidget::grab() / leftover OpenGL FBOs on a Vulkan QQuickWidget often
// return a correctly-sized all-black image — not null.  Treat that as a
// failed grab so we fall through to RHI readback / compositor capture.
bool recorderSnapshotLooksLive(const QImage &img)
{
    if (img.isNull() || img.width() < 8 || img.height() < 8)
        return false;
    const int stepX = qMax(1, img.width() / 32);
    const int stepY = qMax(1, img.height() / 32);
    int lit = 0, n = 0;
    for (int y = 0; y < img.height(); y += stepY) {
        for (int x = 0; x < img.width(); x += stepX) {
            ++n;
            const QRgb p = img.pixel(x, y);
            if (qRed(p) + qGreen(p) + qBlue(p) > 24)
                ++lit;
        }
    }
    return n > 0 && lit * 20 > n;
}
} // namespace

void MainWindow::captureRecorderSnapshot() {
    if (!recorder_ || !recorder_->isRecording()) return;
    if (g_snapWriteBusy.load(std::memory_order_acquire)) {
        qInfo("[rec] snapshot skipped (previous one still saving)");
        return;
    }
    QDockWidget *dock = docks_.value(QStringLiteral("panadapter"));
    if (!dock) return;
    auto *qw = dock->findChild<QQuickWidget *>();
    if (!qw) return;

    QElapsedTimer grabT;
    grabT.start();
    QImage img;
    if (QQuickWindow *win = qw->quickWindow())
        img = win->grabWindow();
    if (recorderSnapshotLooksLive(img)) {
        qInfo("[rec] snapshot grab %lld ms (scene)",
              static_cast<long long>(grabT.elapsed()));
        saveRecorderSnapshotImage(img);
        return;
    }

    // Compositor capture of the dock's on-screen pixels — works when the
    // panadapter is Vulkan/RHI (no OpenGL FBO for grabFramebuffer()).
    if (QScreen *scr = qw->screen() ? qw->screen()
                                    : (window() ? window()->screen() : nullptr)) {
        const QRect geo = scr->geometry();
        const QPoint g = qw->mapToGlobal(QPoint(0, 0));
        const QPixmap px = scr->grabWindow(0,
                                           g.x() - geo.x(), g.y() - geo.y(),
                                           qw->width(), qw->height());
        img = px.toImage();
        if (recorderSnapshotLooksLive(img)) {
            qInfo("[rec] snapshot grab %lld ms (screen)",
                  static_cast<long long>(grabT.elapsed()));
            saveRecorderSnapshotImage(img);
            return;
        }
    }

    QQuickItem *root = qw->rootObject();
    if (!root) {
        statusBar()->showMessage(tr("Couldn't capture a panadapter snapshot."), 4000);
        return;
    }
    QSize sz = qw->size();
    if (sz.width() < 8 || sz.height() < 8)
        sz = QSize(qMax(8, int(root->width())), qMax(8, int(root->height())));
    auto grab = root->grabToImage(sz);
    if (!grab) {
        statusBar()->showMessage(tr("Couldn't capture a panadapter snapshot."), 4000);
        return;
    }
    connect(grab.data(), &QQuickItemGrabResult::ready, this,
            [this, grab]() {
                const QImage grabbed = grab ? grab->image() : QImage();
                if (!recorderSnapshotLooksLive(grabbed)) {
                    statusBar()->showMessage(
                        tr("Couldn't capture a panadapter snapshot."), 4000);
                    return;
                }
                saveRecorderSnapshotImage(grabbed);
            },
            Qt::SingleShotConnection);
}

void MainWindow::syncCollapsibleDock() {
    QObject *root = sender();
    if (!root) return;
    auto *qw = qobject_cast<QQuickWidget *>(
        root->property("_lyraHostQw").value<QObject *>());
    if (!qw) return;
    const bool collapsed = root->property("collapsed").toBool();
    if (collapsed) {
        // Remember the expanded height so we can spring back, then pin the
        // widget to the collapsed strip height → the dock shrinks to fit.
        root->setProperty("_lyraExpandH", qw->height());
        const int strip =
            qMax(28, int(root->property("implicitHeight").toReal()));
        qw->setMinimumHeight(strip);
        qw->setMaximumHeight(strip);
    } else {
        // Expand: a bare resize() on the QQuickWidget does NOT grow the host
        // dock (the dock/splitter owns the size), so the panel would stay at
        // the strip until dragged.  Force it: release the max, pin the MINIMUM
        // to the target height (the dock layout grows the dock to satisfy it),
        // then drop the floor next tick so the operator can resize freely.
        qw->setMaximumHeight(QWIDGETSIZE_MAX);
        int eh = root->property("_lyraExpandH").toInt();
        const int impl = int(root->property("implicitHeight").toReal());
        if (eh < impl) eh = impl;       // collapsed-flag now false → expanded implicit
        if (eh < 60)   eh = 200;        // sanity floor
        qw->setMinimumHeight(eh);
        QTimer::singleShot(0, qw, [qw]() { qw->setMinimumHeight(0); });
    }
}

QDockWidget *MainWindow::addQuickDock(const QString &objectName,
                                      const QString &title,
                                      const QString &qmlFile,
                                      const QString &topic,
                                      Qt::DockWidgetArea area,
                                      bool resizable) {
    auto *dock = new QDockWidget(title, this);
    dock->setObjectName(objectName);   // load-bearing for saveState/restoreState
    dock->setAllowedAreas(Qt::AllDockWidgetAreas);
    dock->setFeatures(kUnlockedFeatures);
    dockQmlOrder_.append(objectName);
    QWidget *content = makeQuick(qmlFile);
    if (resizable) {
        // Wrap the QML surface so a clearly-visible custom resize handle sits
        // in its OWN thin strip BELOW the QML, not overlapping it.  (The native
        // QSizeGrip paints faint diagonal lines that vanish on the dark theme
        // AND a grip overlapping a QQuickWidget is hidden by the QML's
        // composited surface — so we draw our own cyan corner here.)  The grip
        // resizes the top-level window, so the strip shows only while the dock
        // floats (docked, it would resize the main window).
        auto *wrap = new QWidget(this);
        auto *vbox = new QVBoxLayout(wrap);
        vbox->setContentsMargins(0, 0, 0, 0);
        vbox->setSpacing(0);
        vbox->addWidget(content, /*stretch*/ 1);
        auto *gripRow = new QWidget(wrap);
        gripRow->setStyleSheet(QStringLiteral("background:#0d141b;"));
        auto *gh = new QHBoxLayout(gripRow);
        gh->setContentsMargins(0, 0, 2, 2);
        gh->addStretch(1);
        auto *grip = new ResizeGrip(gripRow);
        gh->addWidget(grip, 0, Qt::AlignRight | Qt::AlignBottom);
        vbox->addWidget(gripRow);
        // Float by default for these panels, so start visible; the handler
        // hides the grip strip if the operator docks the panel.
        gripRow->setVisible(true);
        connect(dock, &QDockWidget::topLevelChanged, gripRow,
                [gripRow](bool floating) { gripRow->setVisible(floating); });
        content = wrap;
    }
    dock->setWidget(content);
    // Custom title bar: title (left) + "?" / float / close (right), so
    // the help badge sits in the title row OUTSIDE the panel content.
    dock->setTitleBarWidget(makeDockTitleBar(dock, title, topic));
    addDockWidget(area, dock);
    docks_.insert(objectName, dock);
    return dock;
}

QDockWidget *MainWindow::addWidgetDock(const QString &objectName,
                                       const QString &title,
                                       QWidget *content,
                                       const QString &topic,
                                       Qt::DockWidgetArea area) {
    auto *dock = new QDockWidget(title, this);
    dock->setObjectName(objectName);   // load-bearing for saveState/restoreState
    dock->setAllowedAreas(Qt::AllDockWidgetAreas);
    dock->setFeatures(kUnlockedFeatures);
    dock->setWidget(content);
    dock->setTitleBarWidget(makeDockTitleBar(dock, title, topic));
    addDockWidget(area, dock);
    docks_.insert(objectName, dock);
    return dock;
}

QWidget *MainWindow::makeDockTitleBar(QDockWidget *dock,
                                      const QString &title,
                                      const QString &topic) {
    auto *bar = new QWidget(dock);
    bar->setObjectName(QStringLiteral("dockTitleBar"));
    // Move cursor over the title strip → signals "drag me to move/dock"
    // (the gesture was previously undiscoverable).  The ?/float/close buttons
    // set their own pointing-hand cursor, so only the bar's empty area + the
    // title label (which inherits the bar's cursor) show the move cursor.
    // applyPanelLock swaps this to a plain arrow while panels are locked.
    bar->setCursor(moveCursor());
    // DockDragController restores the drag/double-click-float gestures the
    // custom title bar removes (drag-to-dock, snap-to-edge, tabify, tear-out).
    bar->installEventFilter(dragController_);
    auto *row = new QHBoxLayout(bar);
    row->setContentsMargins(8, 2, 4, 2);
    row->setSpacing(2);

    // Title — far left, cyan accent, matching the old-Lyra dock header.
    auto *titleLbl = new QLabel(title.toUpper(), bar);
    titleLbl->setStyleSheet(QStringLiteral(
        "QLabel{color:#00e5ff;font-weight:700;letter-spacing:1px;}"));
    row->addWidget(titleLbl);
    row->addSpacing(8);   // small gap before the "?"

    // "?" help badge — right AFTER the title text.  Click pops the Help
    // guide / Settings menu (same two-item choice as before).
    auto *helpBtn = new QToolButton(bar);
    helpBtn->setObjectName(QStringLiteral("dockHelp"));
    helpBtn->setText(QStringLiteral("?"));
    helpBtn->setCursor(Qt::PointingHandCursor);
    helpBtn->setAutoRaise(true);
    helpBtn->setToolTip(tr("Help / Settings for this panel"));
    helpBtn->setStyleSheet(QStringLiteral(
        "QToolButton{color:#00e5ff;border:1px solid #00e5ff;"
        "border-radius:8px;min-width:16px;max-width:16px;"
        "min-height:16px;max-height:16px;font-weight:700;padding:0;}"
        "QToolButton:hover{background:rgba(0,229,255,40);color:#7ff7ff;}"));
    auto *menu = new QMenu(helpBtn);
    QObject::connect(menu->addAction(tr("Help guide")), &QAction::triggered,
                     this, [this, topic]() { showHelp(topic); });
    QObject::connect(menu->addAction(tr("Settings…")), &QAction::triggered,
                     this, [this, topic]() { openSettingsTopic(topic); });
    connect(helpBtn, &QToolButton::clicked, bar, [helpBtn, menu]() {
        menu->exec(helpBtn->mapToGlobal(QPoint(0, helpBtn->height())));
    });
    row->addWidget(helpBtn);
    row->addStretch(1);   // push float/close to the far right

    // Float + close — styled like the "?" badge (cyan, visible on the
    // dark title bar; the old dark system icons were invisible).  Text
    // glyphs instead of QStyle standard icons so they actually show.
    const QString btnStyle = QStringLiteral(
        "QToolButton{color:#00e5ff;border:1px solid #00e5ff;"
        "border-radius:3px;min-width:16px;max-width:16px;"
        "min-height:16px;max-height:16px;font-weight:700;padding:0;}"
        "QToolButton:hover{background:rgba(0,229,255,40);color:#7ff7ff;}");

    auto *floatBtn = new QToolButton(bar);
    floatBtn->setObjectName(QStringLiteral("dockFloat"));
    floatBtn->setText(QStringLiteral("⧉"));   // ⧉ float/overlay glyph
    floatBtn->setCursor(Qt::PointingHandCursor);
    floatBtn->setStyleSheet(btnStyle);
    floatBtn->setToolTip(tr("Float this panel (rest it on top) / re-dock "
                            "— or double-click the title bar"));
    connect(floatBtn, &QToolButton::clicked, dock, [dock]() {
        const bool toFloat = !dock->isFloating();
        dock->setFloating(toFloat);
        if (toFloat) {           // make the popped-out window visible
            dock->raise();
            dock->activateWindow();
        }
    });
    row->addWidget(floatBtn);

    auto *closeBtn = new QToolButton(bar);
    closeBtn->setObjectName(QStringLiteral("dockClose"));
    closeBtn->setText(QStringLiteral("✕"));   // ✕ close glyph
    closeBtn->setCursor(Qt::PointingHandCursor);
    closeBtn->setStyleSheet(btnStyle);
    closeBtn->setToolTip(tr("Close this panel (View menu re-opens it)"));
    connect(closeBtn, &QToolButton::clicked, dock, &QDockWidget::close);
    row->addWidget(closeBtn);

    return bar;
}

void MainWindow::buildDocks() {
    qWarning("[startup] building docks");
    // Panadapter — Vulkan scene-graph spectrum (top by default).
    addQuickDock(QStringLiteral("panadapter"), tr("Panadapter"),
                 QStringLiteral("PanadapterPanel.qml"),
                 QStringLiteral("panadapter"), Qt::TopDockWidgetArea);
    addQuickDock(QStringLiteral("panadapter2"), tr("RX2"),
                 QStringLiteral("Rx2PanadapterPanel.qml"),
                 QStringLiteral("panadapter"), Qt::TopDockWidgetArea);
    if (auto *mainPan = docks_.value(QStringLiteral("panadapter"))) {
        if (auto *rx2Pan = docks_.value(QStringLiteral("panadapter2"))) {
            splitDockWidget(mainPan, rx2Pan, Qt::Vertical);
            rx2Pan->hide();
        }
    }
    // Tuning + Audio — ordinary QML control panels (bottom by default).
    // Proves the dock pattern works for non-Vulkan panels too; the
    // operator can drag/float/snap/tab any of them anywhere.
    addQuickDock(QStringLiteral("tuning"), tr("Tuning"),
                 QStringLiteral("TuningPanel.qml"),
                 QStringLiteral("tuning"), Qt::BottomDockWidgetArea);
    // Filters — RX/TX filter bandwidth (per-mode memory) + rate + BW lock.
    // Mode moved to the Tuning dock (under the VFO) in the VFO-cluster
    // layout; this panel is filters-only now.  Dock id stays "modefilter"
    // so saved window layouts (QSettings dock state) keep restoring it.
    addQuickDock(QStringLiteral("modefilter"), tr("Filters"),
                 QStringLiteral("ModeFilterPanel.qml"),
                 QStringLiteral("modes-filters"), Qt::BottomDockWidgetArea);
    addQuickDock(QStringLiteral("audio"), tr("Audio"),
                 QStringLiteral("AudioPanel.qml"),
                 QStringLiteral("audio"), Qt::BottomDockWidgetArea);
    // TX — front-facing TX controls (Drive %, PA Enable, MOX).  Moved
    // out of Settings (Drive + PA) and out of TuningPanel (MOX) so the
    // operator's TX surface is a single coherent dock that's docked /
    // floated / tabbed like every other panel.  Settings → Hardware →
    // Transmit keeps only the safety-timeout config (a set-once knob).
    addQuickDock(QStringLiteral("tx"), tr("TX"),
                 QStringLiteral("TxPanel.qml"),
                 QStringLiteral("tx"), Qt::BottomDockWidgetArea);
    addQuickDock(QStringLiteral("ps"), tr("PureSignal"),
                 QStringLiteral("PsPanel.qml"),
                 QStringLiteral("ps"), Qt::BottomDockWidgetArea,
                 /*resizable=*/true);
    addQuickDock(QStringLiteral("ampview"), tr("Amp View"),
                 QStringLiteral("AmpViewPanel.qml"),
                 QStringLiteral("ampview"), Qt::BottomDockWidgetArea,
                 /*resizable=*/true);
    addQuickDock(QStringLiteral("diversity"), tr("Diversity"),
                 QStringLiteral("DiversityPanel.qml"),
                 QStringLiteral("diversity"), Qt::BottomDockWidgetArea,
                 /*resizable=*/true);
    // TX Speech (#88) — Noise Gate + Auto-AGC + De-esser, the pre-EQ mic
    // rack stage.  Its OWN dock so it moves / resizes / floats / collapses
    // like every Lyra panel; drag it onto the TX EQ dock to tab the two into
    // a "TX DSP" group, or place them side-by-side / float either.
    addQuickDock(QStringLiteral("txspeech"), tr("TX Speech"),
                 QStringLiteral("SpeechPanel.qml"),
                 QStringLiteral("txspeech"), Qt::BottomDockWidgetArea,
                 /*resizable=*/true);
    // TX EQ (#50) — 10-band parametric EQ.  Own dock (see TX Speech) — comes
    // after Speech in the chain (mic → Speech → EQ → WDSP TXA).
    addQuickDock(QStringLiteral("txeq"), tr("TX EQ"),
                 QStringLiteral("EqPanel.qml"),
                 QStringLiteral("txeq"), Qt::BottomDockWidgetArea,
                 /*resizable=*/true);
    // RX EQ (#59) — the RX twin of the TX EQ.  Reuses EqPanel.qml via the thin
    // RxEqPanel.qml wrapper (binds the RxEq model + the RX bandwidth as the
    // graph's band-edge source + the DIGU/DIGL auto-bypass set).  Own dock,
    // chip-summoned like the TX DSP rack (floating + hidden by default below).
    addQuickDock(QStringLiteral("rxeq"), tr("RX EQ"),
                 QStringLiteral("RxEqPanel.qml"),
                 QStringLiteral("rxeq"), Qt::BottomDockWidgetArea,
                 /*resizable=*/true);
    // SWR Sweep — transmits by itself, so it keys through the same funnel and
    // the same checks as the Tune button.
    if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
        auto *sw = new lyra::ui::SwrSweepPanel(this);
        lyra::ui::SwrSweepPanel::Host h;
        h.radio.refuse = [this]() { return whyNoTestCarrier(); };
        h.radio.carrier = [st](bool on) {
            if (st->tuneEnabled() == on) return;
            if (on) st->armSteadyTune();        // never pulses
            else    st->setTuneEnabled(false);
        };
        h.radio.power = [st](int pct) {
            // Only when it differs: Protocol 2 resends the whole transmit
            // command on every call, and the sweep asks at every step.
            const int raw = std::clamp(int(std::lround(pct * 2.55)), 0, 255);
            if (st->tuneDriveOverride() != raw) st->setTuneDriveOverride(raw);
        };
        h.radio.txHz   = [st](quint32 hz) { st->setSweepTxHz(hz); };
        h.radio.key    = [st](bool on) {
            st->keyedBy(QStringLiteral("SWR Sweep"));
            st->requestMox(on);
        };
        h.radio.wanted = [st]() { return st->moxRequested(); };
        h.radio.onAir  = [st]() { return st->moxActive(); };
        h.radio.fwdW   = [st]() { return st->fwdPowerCalW(); };
        h.radio.revW   = [st]() {       // same scale as fwdW, so the ratio holds
            const double raw = st->fwdPowerW();
            return raw > 0.0 ? st->revPowerW() * st->fwdPowerCalW() / raw : 0.0;
        };
        h.radio.protection = [st]() {
            return st->swrProtectTripped() ? st->swrProtectReason() : QString();
        };
        h.inHamBand = [this](double hz) {
            return prefs_ && lyra::ui::amateurBandContains(
                prefs_->bandPlanRegion(), prefs_->bandPlanCountry(), hz);
        };
        h.dialHz  = [st]() { return st->rx1FreqHz(); };
        h.tune    = [st](quint32 hz) { st->setRx1FreqHz(hz); };
        h.antenna = [this]() {
            return tuner_ ? tuner_->antennaNames().value(tuner_->activeAntenna())
                          : QString();
        };
        h.maxPowerPct = [st]() { return st->maxDrivePct(); };
        h.protectLimit = [st]() {
            return st->swrProtectEnabled() && st->swrProtectDuringTune()
                ? st->swrProtectLimit() : 0.0;
        };
        h.confirm = [this](const QString &text) {
            static bool skip = false;           // until Lyra is restarted
            if (skip) return true;
            QMessageBox box(QMessageBox::Warning, tr("SWR Sweep"), text,
                            QMessageBox::NoButton, this);
            auto *go = box.addButton(tr("Transmit"), QMessageBox::AcceptRole);
            box.setDefaultButton(box.addButton(QMessageBox::Cancel));
            auto *again = new QCheckBox(tr("Don't ask again until I restart Lyra"));
            box.setCheckBox(again);
            box.exec();
            if (box.clickedButton() != go) return false;
            skip = again->isChecked();
            return true;
        };
        sw->setHost(std::move(h));
        connect(st, &lyra::ipc::HL2Stream::moxIntentPulse, sw,
                &lyra::ui::SwrSweepPanel::onKeyIntent);
        connect(st, &lyra::ipc::HL2Stream::rx1FreqChanged, sw,
                &lyra::ui::SwrSweepPanel::onDialMoved);
        if (prefs_)
            connect(prefs_, &Prefs::modeChanged, sw,
                    &lyra::ui::SwrSweepPanel::onDialMoved);
        addWidgetDock(QStringLiteral("swrsweep"), tr("SWR Sweep"), sw,
                      QStringLiteral("swrsweep"), Qt::BottomDockWidgetArea);
    }
    // Audio Scope — looks at the receive audio, or your own while keyed.
    {
        auto *scope = new lyra::ui::AudioScopePanel(&s_scopeFeed, this);
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        auto *we = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
        scope->setStateSource([this, st, we]() {
            lyra::ui::AudioScopePanel::State n;
            if (!st || !we || !prefs_) return n;
            n.tx  = st->moxActive();
            n.rx2 = st->subEnabled() && st->focusedRx() == 2;
            n.txMode = prefs_->mode();
            n.rxMode = n.rx2 ? we->modeRx2() : we->mode();
            const double a = n.rx2 ? we->passbandLowHzRx2()  : we->passbandLowHz();
            const double b = n.rx2 ? we->passbandHighHzRx2() : we->passbandHighHz();
            const double lo = std::abs(a), hi = std::abs(b);
            n.rxLoHz = a < 0.0 && b > 0.0 ? 0 : int(std::min(lo, hi));
            n.rxHiHz = int(std::max(lo, hi));
            const bool side = n.txMode == QLatin1String("USB")
                || n.txMode == QLatin1String("LSB")
                || n.txMode.startsWith(QLatin1String("DIG"));
            n.txLoHz = side ? prefs_->txFilterLow() : 0;
            n.txHiHz = side ? prefs_->txBandwidth() : prefs_->txBandwidth() / 2;
            return n;
        });
        if (we)
            connect(scope, &lyra::ui::AudioScopePanel::runningChanged, we,
                    [we](bool on) { we->setTxScopeOn(on); });
        addWidgetDock(QStringLiteral("audioscope"), tr("Audio Scope"), scope,
                      QStringLiteral("audioscope"), Qt::BottomDockWidgetArea);
    }
    // TX Combinator (#51) — 5-band multiband comp + SBC.  Own dock (see TX
    // Speech) — after the EQ in the chain (mic → Speech → EQ → Combinator).
    addQuickDock(QStringLiteral("txcombinator"), tr("TX Combinator"),
                 QStringLiteral("CombinatorPanel.qml"),
                 QStringLiteral("txcombinator"), Qt::BottomDockWidgetArea,
                 /*resizable=*/true);
    // TX Plate (#52) — Schroeder-Moorer reverb.  Own dock — last in the
    // chain (mic → Speech → EQ → Combinator → Plate).
    addQuickDock(QStringLiteral("txplate"), tr("TX Plating"),
                 QStringLiteral("PlatePanel.qml"),
                 QStringLiteral("txplate"), Qt::BottomDockWidgetArea,
                 /*resizable=*/true);
    // CW Console (#105 CW-3b) — chip-launched floating panel for keyboard
    // CW send (+ the CW-5 decoder pane).  Its OWN dock; floats by default
    // (hidden until its header chip summons it) so the front panel stays
    // clean for the majority who never keyboard-send / decode CW.
    addQuickDock(QStringLiteral("cwconsole"), tr("CW"),
                 QStringLiteral("CwConsolePanel.qml"),
                 QStringLiteral("cwconsole"), Qt::BottomDockWidgetArea,
                 /*resizable=*/true);
    if (QDockWidget *d = docks_.value(QStringLiteral("cwconsole"))) {
        d->setFloating(true);
        d->hide();
        new FloatingDockMemory(d, QStringLiteral("ui/cwConsoleDock"),
                               &layoutRestoring_, d);
    }
    // CW Decoder (#173 CW-5b) — separate from the CW console so a user can run
    // the decoder alone, the keyer alone, or both.  Own floating dock + "CW
    // Dec" chip; RX-only (decoded text + WPM + AFC-lock + knobs).  Binds the
    // WdspEngine cwDecode* surface.
    addQuickDock(QStringLiteral("cwdecoder"), tr("CW Decoder"),
                 QStringLiteral("CwDecoderPanel.qml"),
                 QStringLiteral("cwdecoder"), Qt::BottomDockWidgetArea,
                 /*resizable=*/true);
    if (QDockWidget *d = docks_.value(QStringLiteral("cwdecoder"))) {
        d->setFloating(true);
        d->hide();
        new FloatingDockMemory(d, QStringLiteral("ui/cwDecoderDock"),
                               &layoutRestoring_, d);
    }
    // Voice Keyer (#89 Build 1) — floating clip-message panel (labelled clips,
    // ▶ OTA / ▶ Review / F-keys), chip-summoned like the CW console.  Own dock;
    // floats + hidden by default so the front panel stays clean.
    addQuickDock(QStringLiteral("voicekeyer"), tr("Voice Keyer"),
                 QStringLiteral("VoiceKeyerPanel.qml"),
                 QStringLiteral("voicekeyer"), Qt::BottomDockWidgetArea,
                 /*resizable=*/true);
    if (QDockWidget *d = docks_.value(QStringLiteral("voicekeyer"))) {
        d->setFloating(true);
        d->hide();
        new FloatingDockMemory(d, QStringLiteral("ui/voiceKeyerDock"),
                               &layoutRestoring_, d);
    }
    // Tuner — native manual-ATU memory (the "Tuner Reminder" idea built in):
    // tracks the dial vs the active antenna's stored Input/Output/Inductor
    // points + live colour-coded SWR.  Own floating dock, summoned by its
    // header "Tuner" chip; hidden by default so the front panel stays clean.
    addQuickDock(QStringLiteral("tuner"), tr("Tuner"),
                 QStringLiteral("TunerPanel.qml"),
                 QStringLiteral("tuner"), Qt::BottomDockWidgetArea,
                 /*resizable=*/true);
    if (QDockWidget *d = docks_.value(QStringLiteral("tuner"))) {
        d->setFloating(true);
        d->hide();
        // Same as Diversity: hide/show drops the float, so remember the frame.
        new FloatingDockMemory(d, QStringLiteral("ui/tunerDock"),
                               &layoutRestoring_, d);
    }
    // Frequency Calibration — chip-launched floating instrument: tap a time
    // station, it auto-tunes USB + measures the carrier offset and suggests a
    // ppm correction (freq_calibration_design.md Stage 4).  Own floating dock,
    // hidden by default so the front panel stays clean.
    addQuickDock(QStringLiteral("freqcal"), tr("Freq Cal"),
                 QStringLiteral("CalibrationPanel.qml"),
                 QStringLiteral("freqcal"), Qt::BottomDockWidgetArea,
                 /*resizable=*/true);
    if (QDockWidget *d = docks_.value(QStringLiteral("freqcal"))) {
        d->setFloating(true);
        d->hide();
        // Same as Tuner: hide/show drops the float, so remember the frame.
        // View → Freq Cal uses toggleViewAction and would otherwise re-dock
        // into the bottom strip (or bounce closed via the chip).
        new FloatingDockMemory(d, QStringLiteral("ui/freqcalDock"),
                               &layoutRestoring_, d);
    }
    // #201 Session recorder — opt-in floating tool window (View → Recorder),
    // hidden by default so it never clutters the front panel.  REC/⏹ + timer
    // + snapshot toggle; the "● REC" status-bar chip is the always-on safety
    // light.  Chip-summoned so a layout reset can't force it open.
    addQuickDock(QStringLiteral("recorder"), tr("Recorder"),
                 QStringLiteral("RecorderPanel.qml"),
                 QStringLiteral("recorder"), Qt::RightDockWidgetArea,
                 /*resizable=*/true);
    if (QDockWidget *d = docks_.value(QStringLiteral("recorder"))) {
        d->setFloating(true);
        d->hide();
    }
    // QRV board — opt-in roster. Hidden until View → QRV (or Settings).
    auto *qrvPanel = new QrvPanel(qrv_, this);
    connect(qrvPanel, &QrvPanel::tuneSpotRequested,
            this, &MainWindow::tuneQrvSpot);
    addWidgetDock(QStringLiteral("qrv"), tr("QRV"),
                  qrvPanel,
                  QStringLiteral("qrv"), Qt::RightDockWidgetArea);
    if (QDockWidget *d = docks_.value(QStringLiteral("qrv"))) {
        d->setFloating(true);
        d->hide();
        new FloatingDockMemory(d, QStringLiteral("ui/qrvDock"),
                               &layoutRestoring_, d);
        connect(d, &QDockWidget::visibilityChanged, this, [this](bool vis) {
            if (qrv_)
                qrv_->setRosterWatching(vis);
        });
    }
    // (#175 Waterfall ID controls live inline on the TX panel under a
    // "Waterfall ID" section — no separate dock/chip.)
    // TX DSP launcher default: start each rack stage as a HIDDEN FLOATING
    // window so the front panel stays clean — the header "TX DSP" chip-strip
    // summons one (it pops as a movable/resizable float), and Save-my-layout
    // remembers what's open + where.  restoreLayout() below overrides this
    // with the operator's saved arrangement when one exists.
    for (const char *nm : {"txspeech", "txeq", "txcombinator", "txplate",
                           "rxeq", "audioscope", "swrsweep", "ps", "ampview", "diversity"}) {
        if (QDockWidget *d = docks_.value(QString::fromLatin1(nm))) {
            d->setFloating(true);
            d->hide();
        }
    }
    // Chip floats lose their frame on hide: Qt shows them at the QML
    // size-hint next time. Position often survived; size did not
    // (PureSignal is a short strip, Amp View a tall plot). Same helper
    // Diversity already used.
    for (const char *nm : {"ps", "ampview", "diversity", "audioscope", "swrsweep"}) {
        if (QDockWidget *d = docks_.value(QString::fromLatin1(nm))) {
            new FloatingDockMemory(
                d, QStringLiteral("ui/%1Dock").arg(QLatin1String(nm)),
                &layoutRestoring_, d);
        }
    }
    // Profiles — front-facing quick recall of a saved TX/RX profile
    // (dropdown + Save + ● modified).  Full editor (create / rename /
    // delete / set-default / per-mode bind) is Settings → Profiles.
    addQuickDock(QStringLiteral("profiles"), tr("Profiles"),
                 QStringLiteral("ProfilePanel.qml"),
                 QStringLiteral("profiles"), Qt::BottomDockWidgetArea);
    // Display — front-facing spectrum/waterfall controls (palette,
    // waterfall speed, smoothing, glow, grid) binding the shared Prefs.
    addQuickDock(QStringLiteral("display"), tr("Display"),
                 QStringLiteral("DisplayPanel.qml"),
                 QStringLiteral("display"), Qt::BottomDockWidgetArea);
    // Band — HF/6m amateur band switching (tunes to each band default).
    addQuickDock(QStringLiteral("band"), tr("Band"),
                 QStringLiteral("BandPanel.qml"),
                 QStringLiteral("band"), Qt::BottomDockWidgetArea);
    // Meter — RX signal-strength S-meter (Horizon Arc / Plasma Bar).
    // Docks on the right by default (squarish); operator can drag/float it.
    addQuickDock(QStringLiteral("meter"), tr("Meter"),
                 QStringLiteral("MeterPanel.qml"),
                 QStringLiteral("meter"), Qt::RightDockWidgetArea);
    // Solar / Propagation — HamQSL SFI/A/K + 80–10 m day/night heat-map.
    // A plain QtWidgets strip (not QML); docks at the bottom like the
    // other control panels.
    addWidgetDock(QStringLiteral("propagation"), tr("Solar / Propagation"),
                  new SolarPanel(solar_, ncdxfFollow_,
                                 qobject_cast<lyra::ipc::HL2Stream *>(stream_),
                                 bandMemory_, gen_, this),
                  QStringLiteral("propagation"), Qt::BottomDockWidgetArea);
}

// ── Optional grouped-panel rack (Settings → Visuals → Panel layout) ──────────
// Reparent a set of member docks OUT of the main window and into a fixed-
// membership PanelRack window; strip their main-window drag filter (a rack
// member doesn't move / float out) and restore the rack's saved geometry +
// which members are shown.  The rack is owned by `this`.
lyra::ui::PanelRack *MainWindow::buildRack(const QString &objName,
                                           const QString &title,
                                           const QStringList &members) {
    auto *rack = new lyra::ui::PanelRack(objName, title, this);
    for (const QString &m : members) {
        QDockWidget *d = docks_.value(m);
        if (!d) continue;
        removeDockWidget(d);                        // detach from the main window
        if (QWidget *tbar = d->titleBarWidget())
            tbar->removeEventFilter(dragController_);  // not draggable in a rack
        rack->addMember(d, d->toggleViewAction());
    }
    rack->restore();                                // geometry + member visibility
    return rack;
}

void MainWindow::buildMenus() {
    // File — Settings (stub) + Exit.
    QMenu *fileMenu = menuBar()->addMenu(tr("&File"));
    fileMenu->addAction(tr("&Settings…"), QKeySequence(tr("Ctrl+,")),
                        this, &MainWindow::openSettings);
    fileMenu->addSeparator();
    fileMenu->addAction(tr("&Export settings…"),
                        this, &MainWindow::exportSettings);
    fileMenu->addAction(tr("&Import settings…"),
                        this, &MainWindow::importSettings);
    fileMenu->addSeparator();
    fileMenu->addAction(tr("E&xit"), QKeySequence(QKeySequence::Quit),
                        this, &QWidget::close);

    // Rig — switch between saved radio profiles (multi-rig).  Rebuilt from
    // the rig registry each time it opens; the active rig is checked.
    // Switching sets the active rig and offers a restart to load its
    // settings (restart-to-load MVP; live hot-reload is a later refinement).
    rigMenu_ = menuBar()->addMenu(tr("&Rig"));
    connect(rigMenu_, &QMenu::aboutToShow, this, &MainWindow::rebuildRigMenu);

    // View — one show/hide toggle per dock + Lock panels.
    QMenu *viewMenu = menuBar()->addMenu(tr("&View"));
    for (auto it = docks_.cbegin(); it != docks_.cend(); ++it) {
        // Amp View is a header chip only — not a View-menu item.
        if (it.key() == QLatin1String("ampview")
            || it.key() == QLatin1String("diversity"))
            continue;
        // Freq Cal is a float-only chip. toggleViewAction re-docks it and
        // re-enters visibilityChanged; that path crashed (GitHub #21).
        if (it.key() == QLatin1String("qrv")) {
            QDockWidget *d = it.value();
            QAction *act = viewMenu->addAction(tr("QRV"));
            act->setCheckable(true);
            act->setChecked(d->isVisible());
            connect(act, &QAction::toggled, this, [this, d](bool on) {
                if (on)
                    showQrvPanel();
                else
                    d->hide();
            });
            connect(d, &QDockWidget::visibilityChanged, act, [act](bool vis) {
                const QSignalBlocker block(act);
                act->setChecked(vis);
            });
            continue;
        }
        if (it.key() == QLatin1String("freqcal")) {
            QDockWidget *d = it.value();
            QAction *act = viewMenu->addAction(tr("Freq Cal"));
            act->setCheckable(true);
            act->setChecked(d->isVisible());
            connect(act, &QAction::toggled, this, [d](bool on) {
                if (on) {
                    d->setFloating(true);
                    d->show();
                    d->raise();
                    d->activateWindow();
                } else {
                    d->hide();
                }
            });
            connect(d, &QDockWidget::visibilityChanged, act, [act](bool vis) {
                const QSignalBlocker block(act);
                act->setChecked(vis);
            });
            continue;
        }
        viewMenu->addAction(it.value()->toggleViewAction());
    }
    viewMenu->addSeparator();
    lockAction_ = viewMenu->addAction(tr("&Lock panels"));
    lockAction_->setCheckable(true);
    lockAction_->setShortcut(QKeySequence(tr("Ctrl+L")));
    connect(lockAction_, &QAction::toggled, this, [this](bool on) {
        applyPanelLock(on);
        QSettings().setValue(QStringLiteral("ui/panelsLocked"), on);
    });


    // Layout management: four operator-designed, named layout slots plus the
    // built-in Lyra factory default = five recallable arrangements.  Save
    // snapshots the current dock arrangement into a slot under a chosen name;
    // recall restores it.  Slot labels refresh (names / empty state) each time
    // the menu opens.
    viewMenu->addSeparator();
    QMenu *layoutsMenu = viewMenu->addMenu(tr("&Layouts"));

    // Layout undo — first item so it's the obvious "oops, put that back".
    // Disabled until the first dock move creates a snapshot.
    layoutUndoAct_ = layoutsMenu->addAction(
        tr("&Undo layout change"), this, &MainWindow::undoLayoutChange);
    layoutUndoAct_->setEnabled(false);
    layoutUndoAct_->setToolTip(
        tr("Move the last dragged panel(s) back where they came from "
           "(up to a few steps)."));
    layoutsMenu->addSeparator();

    QMenu *recallMenu = layoutsMenu->addMenu(tr("&Recall layout"));
    for (int i = 0; i < 4; ++i) {
        const int slot = i + 1;
        layoutRecallActs_[i] = recallMenu->addAction(
            tr("Slot %1").arg(slot), this,
            [this, slot]() { recallNamedLayout(slot); });
    }
    recallMenu->addSeparator();
    recallMenu->addAction(tr("Lyra &default (factory)"),
                          this, &MainWindow::applyDefaultLayout);

    QMenu *saveMenu = layoutsMenu->addMenu(tr("&Save current layout to"));
    for (int i = 0; i < 4; ++i) {
        const int slot = i + 1;
        layoutSaveActs_[i] = saveMenu->addAction(
            tr("Slot %1").arg(slot), this,
            [this, slot]() { saveNamedLayout(slot); });
    }
    layoutsMenu->addSeparator();
    // Refresh slot labels (names + empty/enabled state) whenever the menu opens.
    connect(layoutsMenu, &QMenu::aboutToShow,
            this, &MainWindow::refreshLayoutMenus);

    // Help — Quick Basics + User Guide + About.
    QMenu *helpMenu = menuBar()->addMenu(tr("&Help"));
    // New-operator on-ramp: jumps the guide straight to the "Start here" section.
    helpMenu->addAction(tr("&Quick Basics (Start here)…"), this,
                        [this]() { showHelp(QStringLiteral("start-here--quick-basics")); });
    helpMenu->addAction(tr("&User Guide…"), QKeySequence(QKeySequence::HelpContents),
                        this, [this]() { showHelp(QString()); });
    helpMenu->addAction(tr("Check for &Updates…"), this,
                        [this]() { checkForUpdates(true); });
    helpMenu->addAction(tr("Show &Log…"), this, [this]() {
        if (!logDlg_) logDlg_ = new LogDialog(prefs_, this);
        logDlg_->show();
        logDlg_->raise();
        logDlg_->activateWindow();
    });
    helpMenu->addSeparator();
    helpMenu->addAction(tr("&About Lyra…"), this, [this]() {
        const QString ver = QStringLiteral(LYRA_VERSION);
        // Verbatim PayPal donate target from old Lyra (item_name text shows
        // on the PayPal page — keep the encoding byte-for-byte).  Kept out
        // of the tr()/.arg() body so its % escapes aren't treated as args.
        const QString payPal = QStringLiteral(
            "https://www.paypal.com/donate/?business=NP2ZQS4LR454L"
            "&no_recurring=0&item_name=Built+by+a+fellow+ham%2C+for+the+"
            "community.++Free+to+use%2C+free+to+share.+A+small+donation+"
            "keeps+the+code+flowing.+73+de+N8SDR&currency_code=USD");
        QMessageBox box(this);
        box.setWindowTitle(tr("About Lyra"));
        box.setTextFormat(Qt::RichText);
        box.setIcon(QMessageBox::Information);
        const QString starName = QLatin1String(LYRA_VERSION_NAME);
        // Raw string: MSVC /Zc:preprocessor + Qt tr() will not parse a
        // multi-line HTML tr() that also has a second % placeholder.
        const QString aboutHtml = QString::fromUtf8(R"HTML(
<h2 style='margin-bottom:2px'>Lyra <span style='color:#00e5ff'>v%1</span></h2>
<p style='color:#e8c477;margin:0;letter-spacing:2px;text-transform:uppercase;font-size:13px'>%2</p>
<p style='color:#8a9aac;margin-top:8px'>HPSDR transceivers — native C++23 / Qt 6 rebuild</p>
<p>A desktop SDR transceiver for HPSDR radios — the Hermes Lite 2 / 2+ (Protocol 1) and the BrickSDR2 (Protocol 2) — rebuilt in native C++ (Qt Quick + Vulkan/RHI) — no Python, no GIL anywhere.</p>
<p style='color:#8a9aac'><i>Named for Apollo's lyre and the constellation Lyra — home of Vega. (See the User Guide for the full story.)</i></p>
<p>Author: <b>Rick Langford (N8SDR)</b><br>
With <b>Brent Crier (N9BC)</b> and <b>Timmy Davis (KC8TYK)</b><br>
Development assistance: <b>Cursor Grok 4.6</b> (SpaceXAI / Cursor)<br>
Repository: <a href='https://github.com/N8SDR1/Lyra-SDR-cpp'>github.com/N8SDR1/Lyra-SDR-cpp</a><br>
License: <b>GPL v3 or later</b></p>
<p>Lyra is <b>free</b> and ad-free, built by a fellow ham for the community. If it's useful to you, consider buying the developer a coffee — 73 de N8SDR. ☕</p>
<hr style='border-color:#1a2632'>
<p style='color:#8a9aac;font-size:11px'>
<b>Inspiration and references</b> — these projects were studied for conventions, ballistics, and protocol structure while building Lyra.  No source code was copied; each was a reference for "how the standard idiom works.":<br>
Thetis SDR (openHPSDR) · PowerSDR · HermesLite 2 wiki and ak4951v4 gateware · pihpsdr · Quisk · linHPSDR · EESDR V3 · Behringer X-Air mixer series · SparkSDR.<br>
Full credits and reference notes: see the <i>Credits and References</i> section in the User Guide.</p>
<p style='color:#8a9aac;font-size:11px'>
<b>Licensed components (GPL v3+)</b><br>
• DSP engine: <b>WDSP</b> by Warren Pratt (NR0V).  Lyra links to the WDSP shared library and calls its public API; no source modifications.<br>
• RX CW decoder: faithful source port of <b>fldigi</b>'s CW receive chain by Dave Freese (W1HKJ), with adaptive speed tracking by Lawrence Glaister (VE7IT).<br>
• TCI server protocol — Expert Electronics public specification (EESDR).  Lyra implements a TCI server compatible with the v1.9 / v2.0 spec.
</p>
<hr style='border-color:#1a2632'>
<p style='color:#8a9aac;font-size:11px'>
<b>Disclaimer — use at your own risk.</b>  Lyra is provided <b>“as is”</b>, with <b>no warranty</b> of any kind, express or implied (see the GPL v3+ for the full terms).  It controls a radio transmitter and drives external equipment; <b>you, the licensed operator, are solely responsible</b> for legal, correct, and safe operation — including staying within your licence privileges, band and power limits, and RF-exposure rules, and for protecting your amplifier, antenna, and other gear.  The authors accept <b>no liability</b> for any damage, interference, injury, loss, or violation arising from the use, misuse, misconfiguration, or malfunction of this software or any equipment connected to it.  Amplifier-protection features (watts cap, SWR fold, TX timeout, etc.) are aids, <b>not guarantees</b> — always verify with a dummy load and your own instruments before trusting them on the air.
</p>
)HTML").arg(ver).arg(starName);
        box.setText(aboutHtml);
        QPushButton *donate =
            box.addButton(tr("☕ Donate via PayPal"), QMessageBox::ActionRole);
        box.addButton(QMessageBox::Close);
        box.setDefaultButton(QMessageBox::Close);
        box.exec();
        if (box.clickedButton() == donate)
            QDesktopServices::openUrl(QUrl(payPal));
    });
}

// A carrier Lyra sends by itself goes through the checks the Tune button has.
QString MainWindow::whyNoTestCarrier() const {
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    if (!st) return tr("There is no radio.");
    if (desk_ && desk_->deskSide())
        return tr("This runs at the shack, not from a remote desk.");
    if (!radioRunning()) return tr("Start the radio first.");
    if (p2Bridge_ && p2Bridge_->isRunning()
        && (!p2Bridge_->txBenchArmed() || p2Bridge_->txFaultLatched()))
        return tr("Transmit is not enabled for this radio.");
    if (st->txInhibit()) return tr("TX Inhibit is on.");
    if (st->keyRequested()) return tr("You are transmitting. Unkey first.");
    if (st->splitEnabled()) return tr("Turn SPLIT off first.");
    if (xvtr_ && xvtr_->matchingSlot(qint64(st->rx1FreqHz())) >= 0)
        return tr("You are on a transverter band. Go to an HF band first.");
    return {};
}

// A band's power curve as it was saved; empty when there is none or it is damaged.
static PowerCurveBox::Curve savedCurve(lyra::ipc::HL2Stream *st, int band) {
    PowerCurveBox::Curve c;
    const QJsonObject o = QJsonDocument::fromJson(st->powerCurve(band).toUtf8()).object();
    c.when = QDateTime::fromString(o[QLatin1String("when")].toString(), Qt::ISODate);
    for (const QJsonValue &v : o[QLatin1String("points")].toArray()) {
        const QJsonArray a = v.toArray();
        const lyra::tx::PowerPoint p{a[0].toInt(-1), a[1].toDouble(-1), a[2].toDouble(-1)};
        if (a.size() != 3 || p.raw < 0 || p.raw > 255 || p.watts < 0.0 || p.part > 1.0
            || p.part <= (c.points.empty() ? 0.0 : c.points.back().part))
            return PowerCurveBox::Curve{};
        c.points.push_back(p);
    }
    return c;
}

// Watts at every drive 0..255 on the band we transmit on, as things are now;
// empty where percent is the honest thing to show.
std::vector<double> MainWindow::driveWattsNow() const {
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    if (!st || !radioRunning() || (desk_ && desk_->deskSide())) return {};
    const bool split = st->splitEnabled();
    const quint32 hz = split ? st->txFreqHz() : st->rx1FreqHz();
    if (xvtr_ && xvtr_->matchingSlot(qint64(hz)) >= 0) return {};
    // The HL2 sends CW past the fine power setting, so its CW watts differ.
    if (!(p2Bridge_ && p2Bridge_->isRunning()) && st->txModeIsCw()) return {};
    const int band = lyra::paPowerBandIndexForFreq(int(hz));
    const auto curve = savedCurve(st, band).points;
    if (curve.empty()) return {};
    const int cut = prefs_ && prefs_->digitalDriveEnabled()
                        && prefs_->mode().startsWith(QLatin1String("DIG"))
                    ? prefs_->digitalDrivePct() : 100;
    const double trim = st->pwrTrimForBand(band);
    std::vector<double> w(256);
    for (int r = 0; r < 256; ++r)
        w[std::size_t(r)] = trim * lyra::tx::wattsAt(curve, st->drivePart(r * cut / 100, band));
    return w;
}

void MainWindow::setUpPowerCurve(PowerCurveBox *box) {
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    if (!st) return;
    PowerCurveBox::Host h;
    h.radio.refuse = [this, st]() -> QString {
        const QString no = whyNoTestCarrier();
        if (!no.isEmpty()) return no;
        if (!st->paEnabled()) return tr("Enable PA is off. Turn it on first.");
        if (st->txModeIsCw()) return tr("Switch out of CW first.");
        if (st->capArmed() && st->maxOutputW() > 0.0)
            return tr("Turn off Enable Max cap first, or it holds the power down. "
                      "Turn it on again before the amplifier goes back in line.");
        if (st->psArmed()) return tr("Turn PureSignal off first.");
        if (prefs_ && prefs_->digitalDriveEnabled()
            && prefs_->mode().startsWith(QLatin1String("DIG")))
            return tr("The digital drive reduction is on. Switch to SSB first.");
        if (p2Bridge_ && p2Bridge_->isRunning() && !p2Bridge_->txOnAirValidated()
            && p2Bridge_->txDriveLimitPercent() < 100)
            return tr("The drive is limited to %1 % for this radio.")
                       .arg(p2Bridge_->txDriveLimitPercent());
        return {};
    };
    h.radio.carrier = [st](bool on) {
        if (!on) {
            if (st->tuneEnabled()) st->setTuneEnabled(false);
            return;
        }
        st->armSteadyTune();                    // never pulses
        // Marks the carrier as a test one, so the meter calibration and the
        // Max cap do not learn from it.
        st->setSweepTxHz(st->txFreqHz());
    };
    h.radio.drive = [st](int raw) {
        if (st->tuneDriveOverride() == raw) return false;
        st->setTuneDriveOverride(raw);          // only while the carrier is armed
        return true;
    };
    h.part = [st](int raw, int band) { return st->drivePart(raw, band); };
    h.dialBand = [st]() { return lyra::paPowerBandIndexForFreq(int(st->rx1FreqHz())); };
    h.radio.part = [h](int raw) { return h.part(raw, h.dialBand()); };
    h.radio.coarse = [this]() { return !(p2Bridge_ && p2Bridge_->isRunning()); };
    h.radio.key    = [st](bool on) {
        st->keyedBy(QStringLiteral("the power curve measurement"));
        st->requestMox(on);
    };
    h.radio.wanted = [st]() { return st->moxRequested(); };
    h.radio.onAir  = [st]() { return st->moxActive(); };
    h.radio.fwdW   = [st]() { return st->fwdPowerW(); };
    h.radio.revW   = [st]() { return st->revPowerW(); };
    h.radio.protection = [st]() {
        return st->swrProtectTripped() ? st->swrProtectReason() : QString();
    };
    h.trim  = [st](int band) { return st->pwrTrimForBand(band); };
    h.curve = [st](int band) { return savedCurve(st, band); };
    h.save = [st](int band, const PowerCurveBox::Curve &c) {
        if (c.points.empty()) { st->setPowerCurve(band, {}); return; }
        QJsonArray a;
        for (const auto &p : c.points) a.append(QJsonArray{p.raw, p.part, p.watts});
        st->setPowerCurve(band, QString::fromUtf8(QJsonDocument(QJsonObject{
            {QStringLiteral("when"), c.when.toString(Qt::ISODate)},
            {QStringLiteral("points"), a}}).toJson(QJsonDocument::Compact)));
    };
    h.inWatts    = [st]() { return st->driveInWatts(); };
    h.setInWatts = [st](bool on) { st->setDriveInWatts(on); };
    h.top        = [st]() { return st->driveWattsTop(); };
    h.setTop     = [st](double w) { st->setDriveWattsTop(w); };
    h.driveRaw = [st]() { return st->txDriveLevel(); };
    h.tuneRaw  = [this, st]() {
        const int m = prefs_ ? int(prefs_->tuneDriveMode()) : 0;
        return m == Prefs::TuneDriveTune    ? qRound(prefs_->tuneDrivePct() * 2.55)
             : m == Prefs::TuneDriveFixed   ? qRound(prefs_->fixedTuneDrivePct() * 2.55)
                                            : st->txDriveLevel();
    };
    h.confirm = [box](const QString &text) {
        QMessageBox ask(QMessageBox::Warning, tr("Power curve"), text, QMessageBox::NoButton, box);
        auto *go = ask.addButton(tr("Transmit"), QMessageBox::AcceptRole);
        ask.setDefaultButton(ask.addButton(QMessageBox::Cancel));
        ask.exec();
        return ask.clickedButton() == go;
    };
    box->setHost(std::move(h));
    connect(st, &lyra::ipc::HL2Stream::moxIntentPulse, box, &PowerCurveBox::onKeyIntent);
    connect(st, &lyra::ipc::HL2Stream::rx1FreqChanged, box, &PowerCurveBox::onDialMoved);
    if (prefs_) connect(prefs_, &Prefs::modeChanged, box, &PowerCurveBox::onDialMoved);
}

void MainWindow::ensureSettingsDialog() {
    // Constructed once, kept hidden.  The shell is cheap (lazy tabs);
    // each page is built on first visit after the dialog paints.
    if (!settingsDlg_) {
        settingsDlg_ = new SettingsDialog(
            prefs_, qobject_cast<lyra::ipc::HL2Stream *>(stream_),
            qobject_cast<lyra::ipc::HL2Discovery *>(discovery_),
            usbBcd_, qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_),
            wx_, memory_, eibi_, tci_, spots_, spotHole_, dxCluster_, meter_, tuner_,
            voiceKeyer_, recorder_, converter_,
            profiles_, companion_, serialPtt_, serialCwKey_, catServers_,
            p2Bridge_, desk_, qrv_, midi_, keys_, this);
        settingsDlg_->setPowerCurveSetup([this](PowerCurveBox *b) { setUpPowerCurve(b); });
        connect(settingsDlg_, &SettingsDialog::openQrvPanelRequested,
                this, &MainWindow::showQrvPanel);
        // Opening a radio whose per-rig profile differs from the active rig
        // offers to switch to it.  QUEUED so switchRig's modal (and its
        // "Restart now" teardown) runs AFTER the Settings Open click handler
        // has fully unwound — never nested inside it.
        connect(settingsDlg_, &SettingsDialog::requestRigSwitch,
                this, &MainWindow::switchRig, Qt::QueuedConnection);
        // Queued for the same reason: it can end in a restart.
        connect(settingsDlg_, &SettingsDialog::restoreBackupRequested,
                this, &MainWindow::restoreBackup, Qt::QueuedConnection);
    }
}

void MainWindow::showQrvPanel() {
    QDockWidget *d = docks_.value(QStringLiteral("qrv"));
    if (!d)
        return;
    d->setFloating(true);
    d->show();
    d->raise();
    d->activateWindow();
}

void MainWindow::saveReplay() {
    auto *eng = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
    if (!eng || !recorder_) return;
    if (!eng->replayKept()) {
        statusBar()->showMessage(tr("Replay is switched off. Turn it on in "
                                    "Settings > Recording."), 6000);
        return;
    }
    const qint64 f = stream_ ? stream_->property("rx1FreqHz").toLongLong() : 0;
    recorder_->saveClip(eng->replayCopy(), eng->audioOutRate(), f,
                        prefs_ ? prefs_->mode() : QString());
}

void MainWindow::updateReplayChips() {
    auto *eng = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
    const bool kept = eng && eng->replayKept();
    const QString off = tr("Replay is switched off. Turn it on in Settings > "
                           "Recording: \"Keep the last 2 minutes for Replay\".");
    for (QAction *act : {replayAct_, replaySaveAct_}) {
        auto *wa = qobject_cast<QWidgetAction *>(act);
        QWidget *w = wa ? wa->defaultWidget() : nullptr;
        if (!w) continue;
        act->setEnabled(replayRunning_ && kept);
        w->setToolTip(kept ? w->property("tipOn").toString() : off);
    }
}

void MainWindow::togglePanel(const QString &name) {
    QDockWidget *d = docks_.value(name);
    if (!d) return;
    if (name == QLatin1String("freqcal")) {          // float-only: use its button
        if (toolsMenu_) toolsMenu_->press(name);
        return;
    }
    if (name == QLatin1String("qrv")) {
        if (d->isVisible()) d->hide();
        else                showQrvPanel();
        return;
    }
    if (name == QLatin1String("diversity")) {
        auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
        if (!st || !st->diversityCapable()) return;
    }
    // Grouped panels live in a window of their own: open that first.
    using Rack = QPair<lyra::ui::PanelRack *, QToolButton *>;
    for (const Rack &r : {Rack(dspRack_, dspRackChip_),
                          Rack(optionsRack_, optionsRackChip_)}) {
        if (r.first && r.second && r.first->isAncestorOf(d) && !r.first->isVisible()) {
            if (d->isHidden()) d->toggleViewAction()->trigger();
            r.second->click();
            return;
        }
    }
    d->toggleViewAction()->trigger();
}

void MainWindow::tuneQrvSpot(qint64 hz, const QString &mode) {
    // Same carrier + CW-pitch convention as SpotStore::activate, but the
    // focused VFO only (green-border RX1/RX2). Posted Lyra mode is applied
    // as-is — no STD/Logger mapping (qrv_client.md §10.1).
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    if (!st || hz <= 0)
        return;
    auto *eng = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
    const bool rx2 = st->subEnabled() && st->focusedRx() == 2;
    const QString lyraMode = lyra::qrv::normalizeMode(mode);
    if (!lyraMode.isEmpty() && prefs_) {
        if (rx2)
            prefs_->setModeRx2(lyraMode);
        else
            prefs_->setMode(lyraMode);
    }
    QString offsetMode = lyraMode;
    if (offsetMode.isEmpty() && prefs_)
        offsetMode = rx2 ? prefs_->modeRx2() : prefs_->mode();
    qint64 dds = hz;
    if (eng && !offsetMode.isEmpty())
        dds -= eng->cwMarkerOffsetForMode(offsetMode);
    dds = std::clamp(dds, qint64(0), qint64(2147483647));
    if (rx2)
        st->setRx2FreqHz(quint32(dds));
    else
        st->setRx1FreqHz(quint32(dds));
    if (statusBus_) {
        statusBus_->show(
            tr("QRV: %1 Hz %2")
                .arg(hz)
                .arg(lyraMode.isEmpty() ? mode : lyraMode),
            2500);
    }
}

void MainWindow::openSettings() {
    ensureSettingsDialog();
    // Flush the live layout so an export/snapshot from the Backup & Restore
    // tab captures the current arrangement (not just the last close-save).
    flushLayoutToSettings();
    settingsDlg_->show();
    settingsDlg_->raise();
    settingsDlg_->activateWindow();
}

void MainWindow::showHelp(const QString &topic) {
    if (!helpDlg_) {
        helpDlg_ = new HelpDialog(this);
    }
    helpDlg_->showTopic(topic);
}

namespace {

bool nearMilli(double a, double b)
{
    return std::lround(a * 1000.0) == std::lround(b * 1000.0);
}

bool jsonSubsetDiffers(const QJsonValue &incoming, const QJsonValue &current)
{
    if (incoming.isDouble() && current.isDouble())
        return !nearMilli(incoming.toDouble(), current.toDouble());
    if (incoming.isBool() && current.isBool())
        return incoming.toBool() != current.toBool();
    if (incoming.isDouble() && current.isBool())
        return (incoming.toInt() != 0) != current.toBool();
    if (incoming.isArray() && current.isArray()) {
        const QJsonArray a = incoming.toArray();
        const QJsonArray b = current.toArray();
        if (a.size() != b.size()) return true;
        for (int i = 0; i < a.size(); ++i)
            if (jsonSubsetDiffers(a.at(i), b.at(i))) return true;
        return false;
    }
    if (incoming.isObject() && current.isObject()) {
        const QJsonObject in = incoming.toObject();
        const QJsonObject cur = current.toObject();
        for (auto it = in.constBegin(); it != in.constEnd(); ++it) {
            if (!cur.contains(it.key())
                || jsonSubsetDiffers(it.value(), cur.value(it.key())))
                return true;
        }
        return false;
    }
    return incoming != current;
}

bool bandsDiffer(const QJsonArray &bands, const QJsonArray &cur, int from)
{
    for (int i = 0; i < bands.size(); ++i) {
        const int idx = from + i;
        if (idx < 0 || idx >= cur.size()) return true;
        if (jsonSubsetDiffers(bands.at(i), cur.at(idx))) return true;
    }
    return false;
}

bool flagOf(const QJsonValue &v)
{
    return v.isBool() ? v.toBool() : v.toInt() != 0;
}

} // namespace

void MainWindow::noteDeskFilters()
{
    if (deskUndoFilters_ || !prefs_ || !desk_ || !desk_->isHost()) return;
    deskUndoRxBw_ = prefs_->rxBandwidth();
    deskUndoTxBw_ = prefs_->txBandwidth();
    deskUndoRxLo_ = prefs_->filterLow();
    deskUndoTxLo_ = prefs_->txFilterLow();
    deskUndoFilters_ = true;
}

void MainWindow::noteDeskRack()
{
    if (deskUndoRack_ || !desk_ || !desk_->isHost()) return;
    const auto pack = [](const QJsonObject &o) {
        return QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact));
    };
    if (eqModel_) deskUndoEq_ = pack(eqModel_->saveState());
    if (speechModel_) deskUndoSpeech_ = pack(speechModel_->saveState());
    if (combinatorModel_) deskUndoComb_ = pack(combinatorModel_->saveState());
    if (plateModel_) deskUndoPlate_ = pack(plateModel_->saveState());
    if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
        deskUndoLevelerOn_ = st->levelerOn();
        deskUndoLevelerMax_ = st->levelerMaxGainLinear();
        deskUndoLevelerDecay_ = st->levelerDecayMs();
    }
    deskUndoRack_ = true;
}

void MainWindow::noteDeskRx()
{
    if (deskUndoRx_ || !desk_ || !desk_->isHost()) return;
    if (auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_)) {
        deskUndoAgc_ = rx->agcMode();
        deskUndoNr_ = rx->nrEnabled();
        deskUndoNrMode_ = rx->nrMode();
        deskUndoAepf_ = rx->aepfEnabled();
        deskUndoNpe_ = rx->npeMethod();
        deskUndoNnr_ = rx->nnrEnabled();
        deskUndoNnrModel_ = rx->nnrModel();
        deskUndoNnrMask_ = rx->nnrMaskFloorDb();
        deskUndoNb_ = rx->nbEnabled();
        deskUndoNbSt_ = rx->nbStrength();
        deskUndoAnf_ = rx->anfEnabled();
        deskUndoLms_ = rx->lmsEnabled();
        deskUndoLmsSt_ = rx->lmsStrength();
        deskUndoApf_ = rx->apfEnabled();
        deskUndoApfDb_ = rx->apfGainDb();
        deskUndoSq_ = rx->squelchEnabled();
        deskUndoSqTh_ = rx->squelchThreshold();
        deskUndoCw_ = rx->cwPitchHz();
    }
    if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
        deskUndoRitOn_ = st->ritEnabled();
    deskUndoRx_ = true;
}

void MainWindow::restoreDeskSession()
{
    if (!deskUndoFilters_ && !deskUndoRack_ && !deskUndoTuneDrive_
        && !deskUndoRx_) return;
    lyra::setDeskApplyQuiet(true);
    if (deskUndoFilters_ && prefs_) {
        prefs_->setRxBandwidth(deskUndoRxBw_);
        prefs_->setTxBandwidth(deskUndoTxBw_);
        prefs_->setFilterLow(deskUndoRxLo_);
        prefs_->setTxFilterLow(deskUndoTxLo_);
    }
    if (deskUndoRack_) {
        const auto load = [](const QString &js) {
            const auto doc = QJsonDocument::fromJson(js.toUtf8());
            return doc.isObject() ? doc.object() : QJsonObject();
        };
        if (eqModel_) eqModel_->loadState(load(deskUndoEq_));
        if (speechModel_) speechModel_->loadState(load(deskUndoSpeech_));
        if (combinatorModel_) combinatorModel_->loadState(load(deskUndoComb_));
        if (plateModel_) plateModel_->loadState(load(deskUndoPlate_));
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
            st->setLevelerDecayMs(deskUndoLevelerDecay_);
            st->setLevelerMaxGainLinear(deskUndoLevelerMax_);
            st->setLevelerOn(deskUndoLevelerOn_);
        }
    }
    if (deskUndoTuneDrive_ && prefs_) {
        prefs_->setTuneDriveMode(deskUndoTuneMode_);
        prefs_->setTuneDrivePct(deskUndoTunePct_);
        prefs_->setFixedTuneDrivePct(deskUndoFixedTune_);
    }
    if (deskUndoRx_) {
        if (auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_)) {
            rx->setAgcMode(deskUndoAgc_);
            rx->setNrEnabled(false);
            rx->setNnrEnabled(false);
            if (deskUndoNr_) rx->setNrEnabled(true);
            else if (deskUndoNnr_) rx->setNnrEnabled(true);
            rx->setNrMode(deskUndoNrMode_);
            rx->setAepfEnabled(deskUndoAepf_);
            rx->setNpeMethod(deskUndoNpe_);
            rx->setNnrModel(deskUndoNnrModel_);
            rx->setNnrMaskFloorDb(deskUndoNnrMask_);
            rx->setNbEnabled(deskUndoNb_);
            rx->setNbStrength(deskUndoNbSt_);
            rx->setAnfEnabled(deskUndoAnf_);
            rx->setLmsEnabled(deskUndoLms_);
            rx->setLmsStrength(deskUndoLmsSt_);
            rx->setApfEnabled(deskUndoApf_);
            rx->setApfGainDb(deskUndoApfDb_);
            rx->setSquelchEnabled(deskUndoSq_);
            rx->setSquelchThreshold(deskUndoSqTh_);
            rx->setCwPitchHz(deskUndoCw_);
        }
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_))
            st->setRitEnabled(deskUndoRitOn_);
    }
    lyra::setDeskApplyQuiet(false);
    deskUndoFilters_ = false;
    deskUndoRack_ = false;
    deskUndoTuneDrive_ = false;
    deskUndoRx_ = false;
}

void MainWindow::applyDeskProfile(const QByteArray &json)
{
    if (!desk_ || !desk_->isHost()) return;
    const auto doc = QJsonDocument::fromJson(json);
    if (!doc.isObject()) return;
    const QJsonObject o = doc.object();
    const bool filtersDiffer = prefs_ && (
        (o.contains(QStringLiteral("rxBw"))
            && o.value(QStringLiteral("rxBw")).toInt() != prefs_->rxBandwidth())
        || (o.contains(QStringLiteral("txBw"))
            && o.value(QStringLiteral("txBw")).toInt() != prefs_->txBandwidth())
        || (o.contains(QStringLiteral("rxLo"))
            && o.value(QStringLiteral("rxLo")).toInt() != prefs_->filterLow())
        || (o.contains(QStringLiteral("txLo"))
            && o.value(QStringLiteral("txLo")).toInt() != prefs_->txFilterLow()));
    if (filtersDiffer) noteDeskFilters();
    auto *rx = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    bool rackDiffer = false;
    if (st) {
        if (o.contains(QStringLiteral("levelerOn"))
            && o.value(QStringLiteral("levelerOn")).toBool() != st->levelerOn())
            rackDiffer = true;
        if (o.contains(QStringLiteral("levelerMax"))
            && !nearMilli(o.value(QStringLiteral("levelerMax")).toDouble(),
                          st->levelerMaxGainLinear()))
            rackDiffer = true;
        if (o.contains(QStringLiteral("levelerDecay"))
            && o.value(QStringLiteral("levelerDecay")).toInt() != st->levelerDecayMs())
            rackDiffer = true;
    }
    const auto objectDiffers = [](const QJsonObject &in, const QJsonObject &cur,
                                   const QString &fromKey, const QJsonObject &wrap) {
        if (wrap.contains(fromKey)) {
            const QJsonArray bands = in.value(QStringLiteral("bands")).toArray();
            const QJsonArray curBands = cur.value(QStringLiteral("bands")).toArray();
            if (bandsDiffer(bands, curBands, wrap.value(fromKey).toInt()))
                return true;
            QJsonObject scalars = in;
            scalars.remove(QStringLiteral("bands"));
            return jsonSubsetDiffers(scalars, cur);
        }
        return jsonSubsetDiffers(in, cur);
    };
    if (eqModel_ && o.contains(QStringLiteral("eq"))
        && objectDiffers(o.value(QStringLiteral("eq")).toObject(),
                         eqModel_->saveState(), QStringLiteral("eqFrom"), o))
        rackDiffer = true;
    if (speechModel_ && o.contains(QStringLiteral("speech"))
        && jsonSubsetDiffers(o.value(QStringLiteral("speech")),
                             speechModel_->saveState()))
        rackDiffer = true;
    if (combinatorModel_ && o.contains(QStringLiteral("combinator"))
        && objectDiffers(o.value(QStringLiteral("combinator")).toObject(),
                         combinatorModel_->saveState(),
                         QStringLiteral("combinatorFrom"), o))
        rackDiffer = true;
    if (plateModel_ && o.contains(QStringLiteral("plate"))
        && jsonSubsetDiffers(o.value(QStringLiteral("plate")),
                             plateModel_->saveState()))
        rackDiffer = true;
    if (rackDiffer) noteDeskRack();
    bool rxDiffer = false;
    if (rx) {
        if (o.contains(QStringLiteral("agc"))
            && o.value(QStringLiteral("agc")).toString().toLower() != rx->agcMode())
            rxDiffer = true;
        if (o.contains(QStringLiteral("nr"))
            && flagOf(o.value(QStringLiteral("nr"))) != rx->nrEnabled())
            rxDiffer = true;
        if (o.contains(QStringLiteral("nrm"))
            && o.value(QStringLiteral("nrm")).toInt() != rx->nrMode())
            rxDiffer = true;
        if (o.contains(QStringLiteral("aepf"))
            && flagOf(o.value(QStringLiteral("aepf"))) != rx->aepfEnabled())
            rxDiffer = true;
        if (o.contains(QStringLiteral("npe"))
            && o.value(QStringLiteral("npe")).toInt() != rx->npeMethod())
            rxDiffer = true;
        if (o.contains(QStringLiteral("nnr"))
            && flagOf(o.value(QStringLiteral("nnr"))) != rx->nnrEnabled())
            rxDiffer = true;
        if (o.contains(QStringLiteral("nnm"))
            && o.value(QStringLiteral("nnm")).toInt() != rx->nnrModel())
            rxDiffer = true;
        if (o.contains(QStringLiteral("nnf"))
            && std::lround(o.value(QStringLiteral("nnf")).toDouble())
                   != std::lround(rx->nnrMaskFloorDb()))
            rxDiffer = true;
        if (o.contains(QStringLiteral("nb"))
            && flagOf(o.value(QStringLiteral("nb"))) != rx->nbEnabled())
            rxDiffer = true;
        if (o.contains(QStringLiteral("nbs"))
            && o.value(QStringLiteral("nbs")).toInt()
                   != int(std::lround(rx->nbStrength() * 1000.0)))
            rxDiffer = true;
        if (o.contains(QStringLiteral("anf"))
            && flagOf(o.value(QStringLiteral("anf"))) != rx->anfEnabled())
            rxDiffer = true;
        if (o.contains(QStringLiteral("lms"))
            && flagOf(o.value(QStringLiteral("lms"))) != rx->lmsEnabled())
            rxDiffer = true;
        if (o.contains(QStringLiteral("lmsv"))
            && o.value(QStringLiteral("lmsv")).toInt()
                   != int(std::lround(rx->lmsStrength() * 1000.0)))
            rxDiffer = true;
        if (o.contains(QStringLiteral("apf"))
            && flagOf(o.value(QStringLiteral("apf"))) != rx->apfEnabled())
            rxDiffer = true;
        if (o.contains(QStringLiteral("apfv"))
            && o.value(QStringLiteral("apfv")).toInt()
                   != int(std::lround(rx->apfGainDb() * 10.0)))
            rxDiffer = true;
        if (o.contains(QStringLiteral("sq"))
            && flagOf(o.value(QStringLiteral("sq"))) != rx->squelchEnabled())
            rxDiffer = true;
        if (o.contains(QStringLiteral("sqv"))
            && o.value(QStringLiteral("sqv")).toInt()
                   != int(std::lround(rx->squelchThreshold() * 1000.0)))
            rxDiffer = true;
        if (o.contains(QStringLiteral("cw"))
            && o.value(QStringLiteral("cw")).toInt() != rx->cwPitchHz())
            rxDiffer = true;
    }
    if (st && o.contains(QStringLiteral("rit"))
        && flagOf(o.value(QStringLiteral("rit"))) != st->ritEnabled())
        rxDiffer = true;
    if (rxDiffer) noteDeskRx();
    lyra::setDeskApplyQuiet(true);
    if (prefs_) {
        if (o.contains(QStringLiteral("rxBw")))
            prefs_->setRxBandwidth(o.value(QStringLiteral("rxBw")).toInt());
        if (o.contains(QStringLiteral("txBw")))
            prefs_->setTxBandwidth(o.value(QStringLiteral("txBw")).toInt());
        if (o.contains(QStringLiteral("rxLo")))
            prefs_->setFilterLow(o.value(QStringLiteral("rxLo")).toInt());
        if (o.contains(QStringLiteral("txLo")))
            prefs_->setTxFilterLow(o.value(QStringLiteral("txLo")).toInt());
    }
    if (st) {
        if (o.contains(QStringLiteral("levelerDecay")))
            st->setLevelerDecayMs(o.value(QStringLiteral("levelerDecay")).toInt());
        if (o.contains(QStringLiteral("levelerMax")))
            st->setLevelerMaxGainLinear(o.value(QStringLiteral("levelerMax")).toDouble());
        if (o.contains(QStringLiteral("levelerOn")))
            st->setLevelerOn(o.value(QStringLiteral("levelerOn")).toBool());
        if (o.contains(QStringLiteral("rit")))
            st->setRitEnabled(flagOf(o.value(QStringLiteral("rit"))));
    }
    if (eqModel_ && o.contains(QStringLiteral("eq"))) {
        const QJsonObject eq = o.value(QStringLiteral("eq")).toObject();
        if (o.contains(QStringLiteral("eqFrom"))) {
            if (eq.contains(QStringLiteral("bypass")))
                eqModel_->setBypass(eq.value(QStringLiteral("bypass")).toBool());
            if (eq.contains(QStringLiteral("makeupDb")))
                eqModel_->setMakeupDb(eq.value(QStringLiteral("makeupDb")).toDouble());
            const int from = o.value(QStringLiteral("eqFrom")).toInt();
            const QJsonArray bands = eq.value(QStringLiteral("bands")).toArray();
            for (int i = 0; i < bands.size(); ++i) {
                const QJsonObject b = bands.at(i).toObject();
                const int idx = from + i;
                if (b.contains(QStringLiteral("type")))
                    eqModel_->setBandType(idx, b.value(QStringLiteral("type")).toInt());
                if (b.contains(QStringLiteral("f")))
                    eqModel_->setBandFreq(idx, b.value(QStringLiteral("f")).toDouble());
                if (b.contains(QStringLiteral("g")))
                    eqModel_->setBandGain(idx, b.value(QStringLiteral("g")).toDouble());
                if (b.contains(QStringLiteral("q")))
                    eqModel_->setBandQ(idx, b.value(QStringLiteral("q")).toDouble());
                if (b.contains(QStringLiteral("en")))
                    eqModel_->setBandEnabled(idx, b.value(QStringLiteral("en")).toBool());
            }
        } else {
            eqModel_->loadState(eq);
        }
    }
    if (speechModel_ && o.contains(QStringLiteral("speech")))
        speechModel_->loadState(o.value(QStringLiteral("speech")).toObject());
    if (combinatorModel_ && o.contains(QStringLiteral("combinator"))) {
        const QJsonObject cmb = o.value(QStringLiteral("combinator")).toObject();
        if (o.contains(QStringLiteral("combinatorFrom"))) {
            if (cmb.contains(QStringLiteral("bypass")))
                combinatorModel_->setBypass(cmb.value(QStringLiteral("bypass")).toBool());
            if (cmb.contains(QStringLiteral("mix")))
                combinatorModel_->setMix(cmb.value(QStringLiteral("mix")).toDouble());
            if (cmb.contains(QStringLiteral("attackMs")))
                combinatorModel_->setAttackMs(cmb.value(QStringLiteral("attackMs")).toDouble());
            if (cmb.contains(QStringLiteral("releaseMs")))
                combinatorModel_->setReleaseMs(cmb.value(QStringLiteral("releaseMs")).toDouble());
            if (cmb.contains(QStringLiteral("ratio")))
                combinatorModel_->setRatio(cmb.value(QStringLiteral("ratio")).toDouble());
            if (cmb.contains(QStringLiteral("threshDb")))
                combinatorModel_->setThreshDb(cmb.value(QStringLiteral("threshDb")).toDouble());
            if (cmb.contains(QStringLiteral("makeupDb")))
                combinatorModel_->setMakeupDb(cmb.value(QStringLiteral("makeupDb")).toDouble());
            if (cmb.contains(QStringLiteral("xover")))
                combinatorModel_->setXover(cmb.value(QStringLiteral("xover")).toDouble());
            if (cmb.contains(QStringLiteral("sbcSpeed")))
                combinatorModel_->setSbcSpeed(cmb.value(QStringLiteral("sbcSpeed")).toDouble());
            if (cmb.contains(QStringLiteral("sbcOn")))
                combinatorModel_->setSbcEnabled(cmb.value(QStringLiteral("sbcOn")).toBool());
            const int from = o.value(QStringLiteral("combinatorFrom")).toInt();
            const QJsonArray bands = cmb.value(QStringLiteral("bands")).toArray();
            for (int i = 0; i < bands.size(); ++i) {
                const QJsonObject b = bands.at(i).toObject();
                const int idx = from + i;
                if (b.contains(QStringLiteral("thr")))
                    combinatorModel_->setBandThreshDb(idx, b.value(QStringLiteral("thr")).toDouble());
                if (b.contains(QStringLiteral("gain")))
                    combinatorModel_->setBandGainDb(idx, b.value(QStringLiteral("gain")).toDouble());
                if (b.contains(QStringLiteral("en")))
                    combinatorModel_->setBandEnabled(idx, b.value(QStringLiteral("en")).toBool());
            }
        } else {
            combinatorModel_->loadState(cmb);
        }
    }
    if (plateModel_ && o.contains(QStringLiteral("plate")))
        plateModel_->loadState(o.value(QStringLiteral("plate")).toObject());
    if (rx) {
        if (o.contains(QStringLiteral("agc")))
            rx->setAgcMode(o.value(QStringLiteral("agc")).toString());
        if (o.contains(QStringLiteral("nr")) || o.contains(QStringLiteral("nnr"))) {
            const bool nr = o.contains(QStringLiteral("nr"))
                ? flagOf(o.value(QStringLiteral("nr"))) : rx->nrEnabled();
            const bool nnr = o.contains(QStringLiteral("nnr"))
                ? flagOf(o.value(QStringLiteral("nnr"))) : rx->nnrEnabled();
            rx->setNrEnabled(false);
            rx->setNnrEnabled(false);
            if (nr) rx->setNrEnabled(true);
            else if (nnr) rx->setNnrEnabled(true);
        }
        if (o.contains(QStringLiteral("nrm")))
            rx->setNrMode(o.value(QStringLiteral("nrm")).toInt());
        if (o.contains(QStringLiteral("aepf")))
            rx->setAepfEnabled(flagOf(o.value(QStringLiteral("aepf"))));
        if (o.contains(QStringLiteral("npe")))
            rx->setNpeMethod(o.value(QStringLiteral("npe")).toInt());
        if (o.contains(QStringLiteral("nnm")))
            rx->setNnrModel(o.value(QStringLiteral("nnm")).toInt());
        if (o.contains(QStringLiteral("nnf")))
            rx->setNnrMaskFloorDb(o.value(QStringLiteral("nnf")).toDouble());
        if (o.contains(QStringLiteral("nb")))
            rx->setNbEnabled(flagOf(o.value(QStringLiteral("nb"))));
        if (o.contains(QStringLiteral("nbs")))
            rx->setNbStrength(o.value(QStringLiteral("nbs")).toInt() / 1000.0);
        if (o.contains(QStringLiteral("anf")))
            rx->setAnfEnabled(flagOf(o.value(QStringLiteral("anf"))));
        if (o.contains(QStringLiteral("lms")))
            rx->setLmsEnabled(flagOf(o.value(QStringLiteral("lms"))));
        if (o.contains(QStringLiteral("lmsv")))
            rx->setLmsStrength(o.value(QStringLiteral("lmsv")).toInt() / 1000.0);
        if (o.contains(QStringLiteral("apf")))
            rx->setApfEnabled(flagOf(o.value(QStringLiteral("apf"))));
        if (o.contains(QStringLiteral("apfv")))
            rx->setApfGainDb(o.value(QStringLiteral("apfv")).toInt() / 10.0);
        if (o.contains(QStringLiteral("sq")))
            rx->setSquelchEnabled(flagOf(o.value(QStringLiteral("sq"))));
        if (o.contains(QStringLiteral("sqv")))
            rx->setSquelchThreshold(o.value(QStringLiteral("sqv")).toInt() / 1000.0);
        if (o.contains(QStringLiteral("cw")))
            rx->setCwPitchHz(o.value(QStringLiteral("cw")).toInt());
    }
    lyra::setDeskApplyQuiet(false);
}

void MainWindow::pushDeskPs()
{
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    if (!st || !desk_ || !desk_->isHost() || !desk_->attached()) return;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (deskPsMs_ != 0 && now - deskPsMs_ < 200) return;
    deskPsMs_ = now;
    desk_->sendPs(st->psLiveArmed() ? 1 : 0, st->psFeedbackLevel(),
                  st->psAutoAttDb(), st->psCorrecting() ? 1 : 0,
                  st->psCalCount(), st->psFsmState(),
                  st->psDdc0Dbfs(), st->psDdc1Dbfs(), st->psFeedSpr());
}

void MainWindow::pushDeskPlot()
{
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    if (!st || !desk_ || !desk_->isHost() || !desk_->attached()) return;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (deskPlotMs_ != 0 && now - deskPlotMs_ < 200) return;
    deskPlotMs_ = now;
    const auto pack = [](const QVariantList &xs) {
        QByteArray out(64 * static_cast<int>(sizeof(qint16)), '\0');
        auto *p = reinterpret_cast<qint16 *>(out.data());
        const int src = xs.size();
        for (int i = 0; i < 64; ++i) {
            double v = 0.0;
            if (src > 0) {
                const int j = (src == 1) ? 0 : (i * (src - 1)) / 63;
                v = xs.at(j).toDouble();
            }
            int q = qRound(v * 1000.0);
            if (q < 0) q = 0;
            if (q > 2000) q = 2000;
            p[i] = static_cast<qint16>(q);
        }
        return out;
    };
    const QByteArray raw = pack(st->psAmpMagX()) + pack(st->psAmpMagY())
                         + pack(st->psAmpCorrX()) + pack(st->psAmpCorrY());
    desk_->sendPsPlot(raw);
}

// ── Multi-rig: the "Rig" menu ──────────────────────────────────────────────

void MainWindow::rebuildRigMenu() {
    rigMenu_->clear();
    const bool deskRole = desk_ && desk_->attached() && !desk_->isHost();
    const QString active = lyra::rig::registry::activeRigId();
    const auto rigs = lyra::rig::registry::rigs();
    if (rigs.isEmpty()) {
        QAction *none = rigMenu_->addAction(tr("(no rigs yet)"));
        none->setEnabled(false);
    }
    for (auto r : rigs) {
        // A P2 rig can still be stored under the coarse family name
        // after the operator picked a model.  Use that rig's own model
        // key, or the active rig's saved model, then persist the
        // marketed name (Brick3SDR, ANAN-100D, …).  A custom rename
        // is left alone.
        if (r.hardwareModelKey.isEmpty() && r.rigId == active
            && (r.family == lyra::rig::RadioFamily::AnanP2
                || r.family == lyra::rig::RadioFamily::AnanP1)) {
            QSettings s;
            if (s.contains(QStringLiteral("radio/hardwareModel"))) {
                const QString key =
                    s.value(QStringLiteral("radio/hardwareModel")).toString();
                if (!key.isEmpty())
                    r.hardwareModelKey = key;
            }
        }
        if (lyra::rig::registry::adoptHardwareLabel(r))
            lyra::rig::registry::upsertRig(r);
        const QString label = r.label.isEmpty() ? r.rigId : r.label;
        QAction *a = rigMenu_->addAction(label);
        a->setCheckable(true);
        a->setChecked(!deskRole && r.rigId == active);
        const QString id = r.rigId;
        connect(a, &QAction::triggered, this, [this, id]() {
            if (desk_ && desk_->attached() && !desk_->isHost()) {
                statusBar()->showMessage(
                    tr("Detach before using a radio on this computer."), 6000);
                rebuildRigMenu();
                return;
            }
            switchRig(id);
        });
    }
    QAction *remoteAct = rigMenu_->addAction(tr("Remote"));
    remoteAct->setCheckable(true);
    remoteAct->setChecked(deskRole);
    connect(remoteAct, &QAction::triggered, this, [this]() {
        if (desk_ && desk_->attached() && !desk_->isHost()) {
            rebuildRigMenu();
            return;
        }
        openSettingsTopic(QStringLiteral("remote"));
    });
    rigMenu_->addSeparator();
    rigMenu_->addAction(tr("Add rig…"), this, &MainWindow::addRigInteractive);
    if (!active.isEmpty())
        rigMenu_->addAction(tr("Rename active rig…"), this,
                            &MainWindow::renameActiveRig);
    rigMenu_->addAction(tr("Manage rigs (Settings → Hardware)…"),
                        this, &MainWindow::openSettings);
    rigMenu_->addSeparator();
    rigMenu_->addAction(tr("Remote…"), this, [this]() {
        openSettingsTopic(QStringLiteral("remote"));
    });
}

void MainWindow::switchRig(const QString &rigId) {
    if (desk_ && desk_->attached() && !desk_->isHost()) {
        statusBar()->showMessage(
            tr("Detach before using a radio on this computer."), 6000);
        rebuildRigMenu();
        return;
    }
    if (rigId.isEmpty() || rigId == lyra::rig::registry::activeRigId())
        return;   // already active — nothing to do

    // Mid-TX guard — never yank the config or restart while keyed.
    //
    // Read the transmit state through the meta-object rather than casting
    // to a concrete stream class.  The rig registry now admits families
    // whose stream is not HL2Stream, and a cast-based guard FAILS OPEN on
    // every one of them: the cast returns null, the check is skipped, and
    // the switch (and its restart) is permitted mid-transmit.  A TX safety
    // interlock must fail CLOSED — if we cannot read a transmit state, we
    // refuse rather than assume the radio is receiving.
    //
    // txDisplayActive is (moxActive || cwKeyingActive), so this is exactly
    // the condition the cast-based guard tested — unchanged for HL2, and
    // now correct for any stream that publishes the property.
    if (stream_) {
        const QVariant tx = stream_->property("txDisplayActive");
        if (!tx.isValid()) {
            QMessageBox::warning(this, tr("Switch rig"),
                tr("Can't switch rigs — this radio doesn't report its "
                   "transmit state, so Lyra can't confirm it's safe to "
                   "restart."));
            return;
        }
        if (tx.toBool()) {
            QMessageBox::warning(this, tr("Switch rig"),
                tr("Can't switch rigs while transmitting — unkey first."));
            return;
        }
    }

    const auto r = lyra::rig::registry::rig(rigId);
    const QString label = r.label.isEmpty() ? rigId : r.label;

    // (Historical P2 block removed 2026-09-05.)  A Protocol-2 rig (Brick /
    // ANAN G2) may now be made the active rig: the P2 receive engine has
    // landed (the Brick RX is bench-confirmed), and the launch auto-connect
    // routes P1 vs P2 INSIDE beginConnect(), so a P2 active rig opens on its
    // own P2 path — not the P1 stream.  Making the connected P2 radio the
    // active rig is exactly what gives it its OWN per-rig config scope
    // (rig/<id>/…) instead of borrowing whatever P1 rig was active.

    QMessageBox box(this);
    box.setWindowTitle(tr("Switch rig"));
    box.setIcon(QMessageBox::Question);
    box.setText(tr("Switch to \"%1\"?").arg(label));
    box.setInformativeText(
        tr("Lyra loads a rig's settings at startup, so it will restart to "
           "switch. Restart now, or switch on the next launch?"));
    QAbstractButton *restartBtn =
        box.addButton(tr("Restart now"), QMessageBox::AcceptRole);
    QAbstractButton *laterBtn =
        box.addButton(tr("Later"), QMessageBox::ActionRole);
    box.addButton(QMessageBox::Cancel);
    box.exec();
    QAbstractButton *clicked = box.clickedButton();
    if (clicked != restartBtn && clicked != laterBtn)
        return;   // Cancel / closed — leave the active rig unchanged
    // Ask before the new instance starts; it waits for this one to exit.
    if (clicked == restartBtn && !confirmProfileExit()) return;

    lyra::rig::registry::setActiveRigId(rigId);
    if (clicked == restartBtn) {
        // The new instance seeds/loads the now-active rig and auto-connects
        // to its lastIp.
        relaunch();
    }
    // "Later" — active rig recorded; loads on the next manual restart.
}

void MainWindow::addRigInteractive() {
    bool ok = false;
    const QString label = QInputDialog::getText(
        this, tr("Add rig"), tr("Rig name:"),
        QLineEdit::Normal, QString(), &ok).trimmed();
    if (!ok || label.isEmpty())
        return;
    const QString mac = QInputDialog::getText(
        this, tr("Add rig"),
        tr("MAC address (optional — e.g. aa:bb:cc:dd:ee:ff).\n"
           "Leave blank to pre-stage a rig before its hardware is present."),
        QLineEdit::Normal, QString(), &ok).trimmed();
    if (!ok)
        return;

    QString rigId;
    if (!mac.isEmpty())
        rigId = lyra::rig::registry::ensureRig(
            mac, lyra::rig::RadioFamily::Unknown, label);
    if (rigId.isEmpty()) {
        // MAC-less (or unparseable MAC): synthesise a stable profile id.
        rigId = QStringLiteral("rig_")
                + QUuid::createUuid().toString(QUuid::Id128);
        lyra::rig::RigProfile p;
        p.rigId = rigId;
        p.label = label;
        p.mac   = mac;   // may be empty
        lyra::rig::registry::upsertRig(p);
    }
    QMessageBox::information(this, tr("Add rig"),
        tr("Added rig \"%1\". Pick it from the Rig menu to switch "
           "(Lyra restarts to load it).").arg(label));
}

void MainWindow::renameActiveRig() {
    const QString id = lyra::rig::registry::activeRigId();
    if (id.isEmpty())
        return;
    auto r = lyra::rig::registry::rig(id);
    bool ok = false;
    const QString name = QInputDialog::getText(
        this, tr("Rename rig"), tr("Rig name:"),
        QLineEdit::Normal, r.label, &ok).trimmed();
    if (!ok || name.isEmpty() || name == r.label)
        return;
    r.label = name;
    lyra::rig::registry::upsertRig(r);
}

void MainWindow::openSettingsTopic(const QString &topic) {
    // A panel's "?" → Settings.  If a Settings tab owns this panel, jump
    // there.  If not (Filters, Tuning, the TX DSP-rack docks, CW decoder,
    // Solar — front-panel-only controls with no Settings home), fall back
    // to that panel's User-Guide section so the "?" always lands somewhere
    // useful instead of a dead / wrong tab.
    ensureSettingsDialog();
    if (settingsDlg_->selectTopic(topic)) {
        settingsDlg_->show();
        settingsDlg_->raise();
        settingsDlg_->activateWindow();
    } else {
        showHelp(topic);
    }
}

void MainWindow::attachChipHelp(QToolButton *chip, const QString &topic) {
    // Header toggle chips (CTUN / WF-ID) have no dock title bar, so no "?"
    // badge.  Give them the same reach: right-click → that feature's
    // User-Guide section.  Left-click stays the chip's toggle.
    chip->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(chip, &QWidget::customContextMenuRequested, chip,
            [this, chip, topic](const QPoint &pos) {
                auto *menu = new QMenu(chip);
                menu->setAttribute(Qt::WA_DeleteOnClose);
                connect(menu->addAction(tr("Help — what does this do?")),
                        &QAction::triggered, this,
                        [this, topic]() { showHelp(topic); });
                menu->popup(chip->mapToGlobal(pos));
            });
}

void MainWindow::buildToolbar() {
    // Header action strip — old Lyra's top section between the menu and
    // the panels: Start/Stop first, then a connection-status readout.
    // (Time + Lightning/Wind notifications slot in here later, matching
    // old Lyra's layout.)
    QToolBar *tb = addToolBar(tr("Main"));
    tb->setObjectName(QStringLiteral("main_toolbar"));
    tb->setMovable(true);
    tb->setToolButtonStyle(Qt::ToolButtonTextOnly);

    startStopAction_ = tb->addAction(tr("▶  Start"));
    startStopAction_->setToolTip(
        tr("Connect to the radio and start streaming (and stop it)."));
    connect(startStopAction_, &QAction::triggered, this, [this]() {
        // Remote desk: the button is shown only as Reconnect radio (the
        // shack's radio is lost or stopped).  Ask the host to start it.
        if (desk_ && desk_->attached() && !desk_->isHost() && !radioRunning()) {
            const int hh = desk_->hostRadioHealth();
            if (hh == 2 || hh == 3) {
                desk_->requestRemoteReconnect();
                statusBar()->showMessage(
                    tr("Asked the shack to reconnect the radio…"), 8000);
            }
            return;
        }
        onStartStop();
    });
    // Grab the backing toolbar button so updateConnState() can tint it
    // green (Start / stopped) vs red (Stop / running).
    startStopBtn_ = qobject_cast<QToolButton *>(
        tb->widgetForAction(startStopAction_));

    // Update-available indicator — hidden until a newer release is found.
    updateAction_ = tb->addAction(tr("⬆  Update"));
    updateAction_->setVisible(false);
    updateAction_->setToolTip(tr("A newer Lyra release is available — "
                                 "click to open the release page."));
    connect(updateAction_, &QAction::triggered, this, [this]() {
        if (!pendingUpdateUrl_.isEmpty())
            QDesktopServices::openUrl(QUrl(pendingUpdateUrl_));
    });

    tb->addSeparator();
    connStatus_ = new QLabel(tr("Disconnected"), tb);
    connStatus_->setContentsMargins(8, 0, 8, 0);
    tb->addWidget(connStatus_);

    // TCI client indicator — sits right after the radio connection status.
    // Hidden when the TCI server is off; amber dot = listening (no clients);
    // green dot + count = clients connected (loggers / cluster apps).
    tciStatus_ = new QLabel(tb);
    tciStatus_->setContentsMargins(4, 0, 8, 0);
    tb->addWidget(tciStatus_);
    if (tci_) {
        connect(tci_, &TciServer::runningChanged,
                this, &MainWindow::updateTciStatus);
        connect(tci_, &TciServer::clientCountChanged,
                this, [this](int) { updateTciStatus(); });
    }
    updateTciStatus();

    // ---- TX DSP launcher chip-strip ----
    // One checkable chip per native mic-rack stage; each chip IS that dock's
    // toggleViewAction, so a click summons the panel (floating, movable /
    // resizable) and a click (or closing it) tucks it away — the chip stays
    // in sync.  What's open + where rides Save-my-layout (saveState keys on
    // each dock's objectName).  #51 Combinator / #52 Plate add their names
    // here when their docks land.  In grouped mode (Settings → Visuals) the
    // whole DSP / Options set is housed in one saved "rack" window instead,
    // reached from a single chip.
    {
        // Boxed-chip stylesheet shared by every chip in this strip.
        static const char *kTxDspChipQss =
            "QToolButton{border:1px solid #3a4750;border-radius:4px;"
            "padding:2px 9px;margin:0 2px;color:#cfd8dc;background:#1c252b;}"
            "QToolButton:hover{border-color:#5b6b76;background:#243038;}"
            "QToolButton:checked{background:#2e7d9a;border-color:#7fd6ef;"
            "color:#ffffff;font-weight:600;}"
            "QToolButton:checked:hover{background:#3690ad;}";
        const bool dspGrouped = prefs_ && prefs_->dspPanelsGrouped();
        const bool optGrouped = prefs_ && prefs_->optionsPanelsGrouped();
        // Reparent a set of member docks into a PanelRack + add one bespoke
        // checkable chip that shows / hides that rack window.
        auto makeRackChip = [&](const QString &objName, const QString &label,
                                const QStringList &members)
                            -> QPair<lyra::ui::PanelRack *, QToolButton *> {
            lyra::ui::PanelRack *rack = buildRack(objName, label, members);
            auto *chip = new QToolButton(tb);
            chip->setText(label);
            chip->setCheckable(true);
            chip->setObjectName(QStringLiteral("txDspChip"));
            chip->setStyleSheet(QString::fromLatin1(kTxDspChipQss));
            chip->setToolTip(tr("Show / hide the %1 window (grouped panels).")
                                 .arg(label));
            chip->setChecked(rack->openByDefault());
            tb->addWidget(chip);
            connect(chip, &QToolButton::toggled, this, [rack](bool on) {
                if (on) { rack->show(); rack->raise(); rack->activateWindow(); }
                else    { rack->hide(); rack->store(); }
            });
            connect(rack, &lyra::ui::PanelRack::closed, chip, [chip]() {
                QSignalBlocker b(chip); chip->setChecked(false);
            });
            if (rack->openByDefault()) { rack->show(); rack->raise(); }
            return { rack, chip };
        };

        // A chip that IS a dock's toggleViewAction: both stay in step.
        auto dockChip = [&](const char *nm, const QString &label) {
            auto *btn = new QToolButton(tb);
            btn->setObjectName(QStringLiteral("txDspChip"));
            btn->setFocusPolicy(Qt::NoFocus);
            btn->setStyleSheet(QString::fromLatin1(kTxDspChipQss));
            if (QDockWidget *d = docks_.value(QString::fromLatin1(nm))) {
                QAction *act = d->toggleViewAction();
                if (!label.isEmpty()) act->setText(label);
                btn->setDefaultAction(act);
            }
            return btn;
        };

        // ---- DSP panels: individual chips, OR one "DSP Rack" chip ----
        if (!dspGrouped) {
        // The Audio menu holds them all; the ticked ones are on the row too.
        tb->addSeparator();
        audioMenu_ = new lyra::ui::ChipMenu(QStringLiteral("audio"), tr("Audio"),
                                            QString::fromLatin1(kTxDspChipQss), tb);
        for (const char *nm : {"txspeech", "txeq", "txcombinator", "txplate"})
            audioMenu_->add(QString::fromLatin1(nm), dockChip(nm, QString()));
        audioMenu_->add(QStringLiteral("rxeq"), dockChip("rxeq", tr("RX EQ")));
        audioMenu_->add(QStringLiteral("audioscope"),
                        dockChip("audioscope", QString()), false);
        } else {
            // Grouped: one chip opens the DSP Rack window holding the whole set.
            tb->addSeparator();
            auto *dspLabel = new QLabel(tr("DSP:"), tb);
            dspLabel->setContentsMargins(8, 0, 4, 0);
            dspLabel->setToolTip(tr("DSP panels grouped into one window "
                                    "(Settings → Visuals → Panel layout)."));
            tb->addWidget(dspLabel);
            auto dr = makeRackChip(QStringLiteral("dsprack"), tr("DSP Rack"),
                                   QStringList{ QStringLiteral("txspeech"),
                                                QStringLiteral("txeq"),
                                                QStringLiteral("txcombinator"),
                                                QStringLiteral("txplate"),
                                                QStringLiteral("rxeq"),
                                                QStringLiteral("audioscope") });
            dspRack_ = dr.first; dspRackChip_ = dr.second;
        }
        tb->addSeparator();
        // #201 Session recorder — ONE always-visible header chip between RX DSP
        // and Options.  Idle: a "Recorder" launcher chip (click pops the panel
        // out / hides it, same idiom as the DSP chips).  While recording: it
        // morphs into the live red "● REC hh:mm:ss" indicator (still opens the
        // panel — Stop lives there).
        if (recorder_) {
            const QString recIdleQss = QString::fromLatin1(kTxDspChipQss);
            const QString recRecQss = QStringLiteral(
                "QToolButton{color:#ffffff;background:#b3261e;"
                "border:1px solid #ff6b5e;border-radius:4px;padding:2px 9px;"
                "margin:0 4px;font-weight:700;"
                "font-family:Consolas,Menlo,monospace;}");
            recChip_ = new QToolButton(tb);
            recChip_->setCursor(Qt::PointingHandCursor);
            recChip_->setText(tr("⏺ Recorder"));
            recChip_->setStyleSheet(recIdleQss);
            recChip_->setToolTip(tr("Open the Session Recorder panel.  Turns into "
                                    "a live REC timer while recording."));
            // Pop the Recorder panel out (or hide it) — it's a float-only dock.
            connect(recChip_, &QToolButton::clicked, this, [this] {
                if (QDockWidget *d = docks_.value(QStringLiteral("recorder")))
                    d->toggleViewAction()->trigger();
            });
            tb->addWidget(recChip_);   // always visible
            connect(recorder_, &lyra::recorder::RecorderEngine::recordingChanged,
                    recChip_, [this, recIdleQss, recRecQss](bool on) {
                        recChip_->setStyleSheet(on ? recRecQss : recIdleQss);
                        recChip_->setText(on ? tr("● REC 00:00:00")
                                             : tr("⏺ Recorder"));
                    });
            connect(recorder_, &lyra::recorder::RecorderEngine::elapsed, this,
                    [this](qint64 ms) {
                        const qint64 s = ms / 1000;
                        recChip_->setText(QStringLiteral("● REC %1:%2:%3")
                            .arg(s / 3600,      2, 10, QLatin1Char('0'))
                            .arg((s / 60) % 60, 2, 10, QLatin1Char('0'))
                            .arg(s % 60,        2, 10, QLatin1Char('0')));
                    });
        }

        // Instant replay — hear the last seconds of receive audio again.
        // Each press goes back 15 s more; Stop returns to live.
        if (auto *eng = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_)) {
            const QString idleQss = QString::fromLatin1(kTxDspChipQss);
            const QString playQss = QStringLiteral(
                "QToolButton{color:#1c1400;background:#e0a030;"
                "border:1px solid #ffd27a;border-radius:4px;padding:2px 9px;"
                "margin:0 2px;font-weight:700;}");
            auto *play = new QToolButton(tb);
            play->setText(tr("↺ Replay"));
            play->setStyleSheet(idleQss);
            play->setToolTip(tr("Hear the last 15 seconds again. Each press goes "
                                "back 15 more, up to a minute. Only your speakers "
                                "play it; transmitting or tuning returns to live."));
            auto *stop = new QToolButton(tb);
            stop->setText(tr("■ Stop"));
            stop->setStyleSheet(idleQss);
            stop->setToolTip(tr("Stop the replay and go back to live audio."));
            // The space bar keys the radio; these must not take it.
            play->setFocusPolicy(Qt::NoFocus);
            stop->setFocusPolicy(Qt::NoFocus);
            replayAct_     = tb->addWidget(play);
            replayStopAct_ = tb->addWidget(stop);
            replayStopAct_->setVisible(false);
            auto *save = new QToolButton(tb);
            save->setText(tr("⤓ Save 2 min"));
            save->setStyleSheet(idleQss);
            save->setToolTip(tr("Save the last two minutes of receive audio as a "
                                "recording. Works any time the radio is running; "
                                "nothing has to be recording."));
            save->setFocusPolicy(Qt::NoFocus);
            replaySaveAct_ = tb->addWidget(save);
            play->setProperty("tipOn", play->toolTip());
            save->setProperty("tipOn", save->toolTip());
            connect(eng, &lyra::dsp::WdspEngine::replayKeptChanged, this,
                    [this](bool) { updateReplayChips(); });
            connect(save, &QToolButton::clicked, this, &MainWindow::saveReplay);
            // The file is written: say so on the button itself for a while.
            if (recorder_) {
                const QString savedQss = QStringLiteral(
                    "QToolButton{color:#ffffff;background:#2e7d4a;"
                    "border:1px solid #7fefa0;border-radius:4px;padding:2px 9px;"
                    "margin:0 2px;font-weight:700;}");
                auto *back = new QTimer(save);
                back->setSingleShot(true);
                back->setInterval(4000);
                connect(back, &QTimer::timeout, save, [save, idleQss]() {
                    save->setText(tr("⤓ Save 2 min"));
                    save->setStyleSheet(idleQss);
                });
                connect(recorder_, &lyra::recorder::RecorderEngine::clipSaved,
                        save, [save, back, savedQss]() {
                            save->setMinimumWidth(save->width());  // no shift
                            save->setText(tr("✓ Saved"));
                            save->setStyleSheet(savedQss);
                            back->start();
                        });
            }
            connect(play, &QToolButton::clicked, eng,
                    &lyra::dsp::WdspEngine::replayPress);
            connect(stop, &QToolButton::clicked, eng,
                    &lyra::dsp::WdspEngine::replayStop);
            connect(eng, &lyra::dsp::WdspEngine::replayChanged, play,
                    [this, eng, play, idleQss, playQss]() {
                        const int s = eng->replayBackSec();
                        play->setStyleSheet(s > 0 ? playQss : idleQss);
                        play->setText(s > 0 ? tr("↺ -%1 s").arg(s)
                                            : tr("↺ Replay"));
                        replayStopAct_->setVisible(s > 0);
                    });
        }

        // Operating toggles that are NOT part of a DSP rack — CTUN (a
        // tuning/display lock) and WF-ID (a TX courtesy ID).  Their own
        // labelled group with a leading separator so they don't read as
        // "RX DSP" functions sitting under that label.
        tb->addSeparator();
        toolsMenu_ = new lyra::ui::ChipMenu(QStringLiteral("tools"), tr("Tools"),
                                            QString::fromLatin1(kTxDspChipQss), tb);
        // CTUN (#174) — Center-tune lock.  NOT a dock; a state toggle on the
        // stream (lock the panadapter/DDC centre, tune the VFO within the
        // captured span — no waterfall scroll).  Same boxed chip as the row
        // but a GREEN "on" accent so it reads distinctly from the dock chips.
        // Engage snaps the centre to the current dial; the panadapter handles
        // marker-slide + tune-past-edge re-centre.
        if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
            static const char *kCtuneChipQss =
                "QToolButton{border:1px solid #3a4750;border-radius:4px;"
                "padding:2px 9px;margin:0 2px;color:#cfd8dc;background:#1c252b;}"
                "QToolButton:hover{border-color:#5b6b76;background:#243038;}"
                "QToolButton:checked{background:#2e7d4a;border-color:#7fefa0;"
                "color:#ffffff;font-weight:600;}"
                "QToolButton:checked:hover{background:#369055;}";
            auto *ctun = new QToolButton(tb);
            ctun->setText(tr("CTUN"));
            ctun->setCheckable(true);
            ctun->setChecked(st->ctuneEnabled());
            ctun->setObjectName(QStringLiteral("txDspChip"));
            ctun->setStyleSheet(QString::fromLatin1(kCtuneChipQss));
            ctun->setToolTip(tr("Center-tune lock — freeze the panadapter "
                                "centre and tune the VFO within the captured "
                                "span (no waterfall scroll). Click to engage "
                                "at the current dial.  Right-click for help."));
            tb->addWidget(ctun);
            attachChipHelp(ctun, QStringLiteral("ctun"));
            // chip -> stream (engage snaps the locked centre to the dial)
            connect(ctun, &QToolButton::toggled, st,
                    [st](bool on) { st->setCtuneEnabled(on); });
            // stream -> chip (auto-re-centre / external toggle keeps it synced)
            // + remember the on/off across restarts (main.cpp restores it once
            // the dial is at the persisted frequency).
            connect(st, &lyra::ipc::HL2Stream::ctuneChanged, ctun,
                    [st, ctun]() {
                        const bool on = st->ctuneEnabled();
                        QSignalBlocker block(ctun);
                        ctun->setChecked(on);
                        QSettings().setValue(QStringLiteral("ui/ctunEnabled"), on);
                    });
        }
        // ---- Options panels: individual chips, OR one "Options" chip ----
        // (Tuner / CW / CW Dec / Voice Keyer.  CTUN, Freq Cal and WF-ID always
        // stay individual — they are not part of the grouped set.)
        if (!optGrouped) {
            toolsMenu_->add(QStringLiteral("tuner"), dockChip("tuner", tr("Tuner")));
            toolsMenu_->add(QStringLiteral("cwconsole"), dockChip("cwconsole", tr("CW")));
            toolsMenu_->add(QStringLiteral("cwdecoder"), dockChip("cwdecoder", tr("CW Dec")));
            toolsMenu_->add(QStringLiteral("voicekeyer"),
                            dockChip("voicekeyer", tr("Voice Keyer")));
        } else {
            // Grouped: one chip opens the Options Rack window.
            auto orr = makeRackChip(QStringLiteral("optionsrack"), tr("Options"),
                                    QStringList{ QStringLiteral("tuner"),
                                                 QStringLiteral("cwconsole"),
                                                 QStringLiteral("cwdecoder"),
                                                 QStringLiteral("voicekeyer") });
            optionsRack_ = orr.first; optionsRackChip_ = orr.second;
        }
        // Frequency Calibration launcher — floating WWV/time-station instrument.
        // Explicit QToolButton (like WF-ID) rather than the dock's
        // toggleViewAction: for a brand-new dock the toggle action can be inert
        // when a saved layout that predates the dock is restored, so drive the
        // dock's visibility directly.
        if (QDockWidget *d = docks_.value(QStringLiteral("freqcal"))) {
            auto *fc = new QToolButton(tb);
            fc->setText(tr("Freq Cal"));
            fc->setCheckable(true);
            fc->setChecked(d->isVisible());
            fc->setObjectName(QStringLiteral("txDspChip"));
            fc->setStyleSheet(QString::fromLatin1(kTxDspChipQss));
            fc->setToolTip(tr("Frequency calibration — tap a time station "
                              "(WWV / CHU) and measure your radio's ppm error.  "
                              "Right-click for help."));
            toolsMenu_->add(QStringLiteral("freqcal"), fc);
            toolsMenu_->add(QStringLiteral("swrsweep"),
                            dockChip("swrsweep", QString()), false);
            connect(fc, &QToolButton::toggled, this, [d](bool on) {
                if (on) {
                    d->setFloating(true);
                    d->show();
                    d->raise();
                    d->activateWindow();
                } else {
                    d->hide();
                }
            });
            // Do not emit toggled(false) on a visibility flicker: View →
            // Freq Cal (toggleViewAction) reparents the dock, Qt fires
            // visibilityChanged(false) then (true), and setChecked(false)
            // would hide it again — "aborts every time" on that menu path.
            connect(d, &QDockWidget::visibilityChanged, fc, [fc](bool vis) {
                const QSignalBlocker block(fc);
                fc->setChecked(vis);
            });
            // The chip is set silently above, so tell the menu separately.
            // Queued: this dock crashed when re-entered here (GitHub #21).
            connect(d, &QDockWidget::visibilityChanged, toolsMenu_,
                    &lyra::ui::ChipMenu::refresh, Qt::QueuedConnection);
            attachChipHelp(fc, QStringLiteral("freqcal"));  // right-click → guide
        }
        // Waterfall ID (#175) ARM chip — NOT a dock, NOT a popup; a state
        // toggle on Prefs.wfIdEnabled.  Armed = the auto-ID is live (fires one
        // ID now + every N min); the Level / interval / Send controls + the
        // over-drive notice live inline on the TX panel.  Kept off the TX panel
        // so a fat-finger can't key it; amber "armed" accent so an armed
        // station reads at a glance.  Re-arms OFF every session (wfIdEnabled is
        // non-persistent) so it can never auto-key on a fresh launch.
        if (prefs_) {
            static const char *kWfIdChipQss =
                "QToolButton{border:1px solid #3a4750;border-radius:4px;"
                "padding:2px 9px;margin:0 2px;color:#cfd8dc;background:#1c252b;}"
                "QToolButton:hover{border-color:#5b6b76;background:#243038;}"
                "QToolButton:checked{background:#b07000;border-color:#ffc14d;"
                "color:#ffffff;font-weight:600;}"
                "QToolButton:checked:hover{background:#c98300;}";
            auto *wfid = new QToolButton(tb);
            wfid->setText(tr("WF-ID"));
            wfid->setCheckable(true);
            wfid->setChecked(prefs_->wfIdEnabled());
            wfid->setObjectName(QStringLiteral("txDspChip"));
            wfid->setStyleSheet(QString::fromLatin1(kWfIdChipQss));
            wfid->setToolTip(tr("Arm the waterfall callsign ID.  Armed = sends "
                                "your call as a waterfall image now + every N "
                                "min (set interval / Level on the TX panel).  "
                                "USB/LSB voice only — in digital your call is "
                                "already in the payload.  Re-arms OFF each "
                                "session.  Courtesy ID only.  Right-click for help."));
            tb->addWidget(wfid);
            attachChipHelp(wfid, QStringLiteral("wfid"));
            // chip -> Prefs (arm / disarm the auto-ID cadence)
            connect(wfid, &QToolButton::toggled, prefs_,
                    [this](bool on) { prefs_->setWfIdEnabled(on); });
            // Prefs -> chip (panel Send / external change keeps it synced)
            connect(prefs_, &Prefs::wfIdEnabledChanged, wfid,
                    [this, wfid]() {
                        QSignalBlocker block(wfid);
                        wfid->setChecked(prefs_->wfIdEnabled());
                    });
            // SSB-only (#175 operator rule): a waterfall ID only makes sense on
            // USB/LSB voice.  Disable the chip off-SSB; leaving SSB while armed
            // also disarms (can't / shouldn't ID in digital — the call is
            // already in the digital payload there).
            auto isSsbMode = [this]() {
                const QString u = prefs_->mode().toUpper();
                return u == QLatin1String("USB") || u == QLatin1String("LSB");
            };
            // SAFE arming (operator-locked): "you want it you must arm it."
            // ANY band-edge crossing OR mode change DISARMS the auto-ID, so a
            // courtesy ID can never carry over to a context the operator didn't
            // deliberately arm.  HAM-BANDS-ONLY (legal, region-aware): the chip
            // is dead anywhere outside an amateur allocation for the operator's
            // band-plan region — 11m / CB and every other out-of-band segment
            // (e.g. a US ham who spins onto 7.310 in the 41m broadcast band)
            // can never raster a callsign.  The hard fire-time guard lives in
            // WaterfallIdController; this greys + disarms the chip.
            auto *wfStream = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
            auto inHamBand = [this, wfStream]() {
                if (!wfStream) return false;
                const auto hz = static_cast<qint64>(wfStream->rx1FreqHz());
                if (xvtr_ && xvtr_->matchingSlot(hz) >= 0)
                    return true;
                return lyra::ui::amateurBandContains(
                    prefs_->bandPlanRegion(), prefs_->bandPlanCountry(),
                    static_cast<double>(wfStream->rx1FreqHz()));
            };
            auto armable = [isSsbMode, inHamBand]() {
                return isSsbMode() && inHamBand();
            };
            auto disarm = [this]() {
                if (prefs_->wfIdEnabled())
                    prefs_->setWfIdEnabled(false);
            };
            wfid->setEnabled(armable());
            // mode change → always disarm + re-grey
            connect(prefs_, &Prefs::modeChanged, wfid,
                    [wfid, armable, disarm]() {
                        disarm();
                        wfid->setEnabled(armable());
                    });
            // freq change → disarm only on a band-edge crossing (not every
            // in-band nudge), + re-grey.  Last band stashed on the button.
            wfid->setProperty("wfLastBand",
                wfStream ? lyra::bandIndexForFreq(
                               static_cast<int>(wfStream->rx1FreqHz())) : -1);
            if (wfStream)
                connect(wfStream, &lyra::ipc::HL2Stream::rx1FreqChanged, wfid,
                        [wfStream, wfid, armable, disarm]() {
                            const int b = lyra::bandIndexForFreq(
                                static_cast<int>(wfStream->rx1FreqHz()));
                            if (b != wfid->property("wfLastBand").toInt()) {
                                wfid->setProperty("wfLastBand", b);
                                disarm();
                            }
                            wfid->setEnabled(armable());
                        });
            // band-plan region / country change → the ham-band lockout is
            // region-aware, so a plan switch can move the current freq
            // out of band: re-grey + disarm if so.
            auto onPlanChanged = [wfid, armable, disarm]() {
                if (!armable()) disarm();
                wfid->setEnabled(armable());
            };
            connect(prefs_, &Prefs::bandPlanRegionChanged, wfid, onPlanChanged);
            connect(prefs_, &Prefs::bandPlanCountryChanged, wfid, onPlanChanged);
        }
        // PureSignal + Amp View sit at the end of Options (not TX DSP).
        // Stay individual chips even when Options is grouped — they are
        // not rack members.
        tb->addWidget(dockChip("ps", tr("PureSignal")));
        toolsMenu_->add(QStringLiteral("ampview"), dockChip("ampview", tr("Amp View")));
        auto *divChip = dockChip("diversity", tr("DIV"));
        if (QDockWidget *divDock = docks_.value(QStringLiteral("diversity"))) {
            auto *divSt = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
            divChip->setToolTip(tr(
                "Two converters, same frequency. Second RF is the "
                "RX2 jack (Ext1), not ANT2. Off while transmitting "
                "or PureSignal is live."));
            toolsMenu_->add(QStringLiteral("diversity"), divChip);
            auto syncDivChip = [this, divDock, divSt]() {
                const bool show = divSt && divSt->diversityCapable();
                toolsMenu_->setAvailable(QStringLiteral("diversity"), show);
                if (!show)
                    divDock->hide();
            };
            if (divSt) {
                connect(divSt,
                        &lyra::ipc::HL2Stream::diversityCapableChanged,
                        divChip, syncDivChip);
            }
            syncDivChip();
        }

        auto *appsBtn = new QToolButton(tb);
        appsBtn->setObjectName(QStringLiteral("txDspChip"));
        appsBtn->setText(tr("Apps"));
        appsBtn->setToolButtonStyle(Qt::ToolButtonTextOnly);
        appsBtn->setPopupMode(QToolButton::InstantPopup);
        appsBtn->setStyleSheet(QString::fromLatin1(kTxDspChipQss));
        appsBtn->setToolTip(tr(
            "Launch named programs (FLDigi, SSTV, …), or open a web "
            "receiver on your frequency and mode.\n"
            "Add them in Settings → Apps. Auto-start is optional and off "
            "unless you tick it."));
        auto *appsMenu = new QMenu(appsBtn);
        appsBtn->setMenu(appsMenu);
        connect(appsMenu, &QMenu::aboutToShow, this, [this, appsMenu]() {
            appsMenu->clear();
            int n = 0;
            for (const auto &e : lyra::AppShortcuts::load()) {
                if (e.path.trimmed().isEmpty()) continue;
                const QString label = lyra::AppShortcuts::displayName(e);
                if (label.isEmpty()) continue;
                QAction *a = appsMenu->addAction(label);
                connect(a, &QAction::triggered, this, [this, e]() {
                    QString msg;
                    lyra::AppShortcuts::launch(e, &msg);
                    if (!msg.isEmpty())
                        statusBar()->showMessage(msg, 5000);
                });
                ++n;
            }
            if (n == 0) {
                QAction *empty = appsMenu->addAction(
                    tr("No apps yet — add them in Settings → Apps"));
                empty->setEnabled(false);
            }
            appsMenu->addSection(tr("Web receivers"));
            int w = 0;
            for (const auto &r : lyra::WebReceivers::load()) {
                if (lyra::WebReceivers::link(r, 0, QString()).isEmpty())
                    continue;
                QAction *a = appsMenu->addAction(
                    lyra::WebReceivers::displayName(r));
                connect(a, &QAction::triggered, this, [this, r]() {
                    if (r.kind == lyra::WebReceiver::Kiwi) openKiwi(r);
                    else                                   openWebPage(r);
                });
                ++w;
            }
            if (w == 0) {
                QAction *empty = appsMenu->addAction(
                    tr("None yet — add them in Settings → Apps"));
                empty->setEnabled(false);
            }
            appsMenu->addSeparator();
            appsMenu->addAction(tr("Edit in Settings…"), this, [this]() {
                openSettingsTopic(QStringLiteral("apps"));
            });
        });
        tb->addWidget(appsBtn);
        // QRV board — same float-only chip as Freq Cal (not toggleViewAction:
        // that re-docks and fights visibilityChanged). After Apps on this row.
        if (QDockWidget *d = docks_.value(QStringLiteral("qrv"))) {
            auto *qrvChip = new QToolButton(tb);
            qrvChip->setText(tr("QRV"));
            qrvChip->setCheckable(true);
            qrvChip->setChecked(d->isVisible());
            qrvChip->setObjectName(QStringLiteral("txDspChip"));
            qrvChip->setStyleSheet(QString::fromLatin1(kTxDspChipQss));
            qrvChip->setToolTip(tr("QRV board — who is on the air. "
                                   "Click to open the roster. Publishing "
                                   "stays opt-in in Settings → Network."));
            toolsMenu_->add(QStringLiteral("qrv"), qrvChip);
            connect(qrvChip, &QToolButton::toggled, this, [this, d](bool on) {
                if (on)
                    showQrvPanel();
                else
                    d->hide();
            });
            connect(d, &QDockWidget::visibilityChanged, qrvChip,
                    [qrvChip](bool vis) {
                const QSignalBlocker block(qrvChip);
                qrvChip->setChecked(vis);
            });
            connect(d, &QDockWidget::visibilityChanged, toolsMenu_,
                    &lyra::ui::ChipMenu::refresh, Qt::QueuedConnection);
        }
    }

    // #94 External TX Inhibit — prominent always-visible indicator.  Hidden
    // unless the lockout is engaged; when on it shows a red "TX INHIBIT" chip
    // so the operator always knows why keying is dead (Settings → Hardware).
    if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
        auto *txInh = new QLabel(tr("⛔ TX INHIBIT"), tb);
        txInh->setContentsMargins(8, 0, 8, 0);
        txInh->setStyleSheet(QStringLiteral(
            "QLabel{color:#ffffff;background:#b3261e;border:1px solid #ff6b5e;"
            "border-radius:4px;padding:2px 9px;margin:0 4px;font-weight:700;}"));
        txInh->setToolTip(tr("Transmit is locked out (Settings → TX → "
                             "External TX Inhibit). The radio cannot key."));
        // Toggle the QAction the toolbar wraps the widget in — a hidden child
        // widget added via addWidget() does NOT reliably re-show on
        // widget->setVisible(true) inside a QToolBar.
        QAction *txInhAct = tb->addWidget(txInh);
        txInhAct->setVisible(st->txInhibit());
        connect(st, &lyra::ipc::HL2Stream::txInhibitChanged, txInhAct,
                [txInhAct](bool on) { txInhAct->setVisible(on); });
    }

    // ---- Local + UTC clocks (old-Lyra header layout) ----
    // A flexible spacer pushes the clocks toward the right of the strip,
    // matching old Lyra's "menu/notifications … [Local] [UTC]" placement.
    auto *clockSpacer = new QWidget(tb);
    clockSpacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    tb->addWidget(clockSpacer);

    // "You've been spotted" header badge — just BEFORE the clocks, with a
    // fixed width + right alignment so it never nudges the clocks (even if
    // a spot lands on the same tick the clocks update).  Cleared after a
    // short while by spottedClearTimer_.
    spottedBadge_ = new QLabel(tb);
    spottedBadge_->setContentsMargins(8, 0, 10, 0);
    spottedBadge_->setFixedWidth(120);
    spottedBadge_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    tb->addWidget(spottedBadge_);
    spottedClearTimer_ = new QTimer(this);
    spottedClearTimer_->setSingleShot(true);
    spottedClearTimer_->setInterval(120000);   // badge lingers ~2 min
    connect(spottedClearTimer_, &QTimer::timeout, spottedBadge_, [this]() {
        spottedBadge_->clear();
        spottedBadge_->setToolTip(QString());
    });

    clockLocal_ = new QLabel(QStringLiteral("--:--:--"), tb);
    clockLocal_->setContentsMargins(8, 0, 4, 0);
    clockLocal_->setStyleSheet(QStringLiteral(
        "QLabel{color:#ffd54f;font-family:Consolas,monospace;"
        "font-weight:700;font-size:22px;}"));     // amber = PC local
    clockLocal_->setToolTip(tr("PC local time"));
    tb->addWidget(clockLocal_);

    clockUtc_ = new QLabel(QStringLiteral("--:--:--Z"), tb);
    clockUtc_->setContentsMargins(4, 0, 8, 0);
    clockUtc_->setStyleSheet(QStringLiteral(
        "QLabel{color:#80d8ff;font-family:Consolas,monospace;"
        "font-weight:700;font-size:22px;}"));      // cyan = UTC/Zulu
    clockUtc_->setToolTip(tr("UTC / Zulu time — right-click to check PC "
                             "clock drift (matters for NCDXF beacon timing)"));
    tb->addWidget(clockUtc_);

    // Right-click either clock → NTP drift check / Windows time resync.
    for (QLabel *clk : {clockLocal_, clockUtc_}) {
        clk->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(clk, &QWidget::customContextMenuRequested, clk,
                [this, clk](const QPoint &p) {
                    showClockMenu(clk->mapToGlobal(p));
                });
    }
    clockLocal_->setToolTip(tr("PC local time — right-click to check PC "
                               "clock drift against network time"));

    // Trailing flexible spacer — balances clockSpacer on the left so the
    // clocks sit centered in the header strip rather than hard against
    // the right edge (old-Lyra placement).
    auto *clockSpacerR = new QWidget(tb);
    clockSpacerR->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    tb->addWidget(clockSpacerR);

    // Weather-alert badges — hard right of the clocks, toward the right
    // edge of the header (empty/invisible until an alert is active).
    if (wx_) {
        wxIndicator_ = new WxIndicator(wx_, tb);
        tb->addWidget(wxIndicator_);
        connect(wx_, &lyra::wx::WxService::toast, this,
                [this](const QString &title, const QString &body) {
            if (!tray_) {   // lazily create a tray icon for OS notifications
                tray_ = new QSystemTrayIcon(windowIcon(), this);
                tray_->show();
            }
            // Prefix so the OPERATOR can always tell a Lyra alert apart from
            // other weather notifiers (Ambient app, Windows widget, stale
            // Action-Center items) — and log it so the in-app Log records
            // exactly what Lyra emitted, when.
            const QString t = QStringLiteral("Lyra — ") + title;
            tray_->showMessage(t, body, QSystemTrayIcon::Warning, 8000);
            qWarning().noquote() << "[wx] DESKTOP NOTICE FIRED:" << t << "—" << body;
        });
        connect(wx_, &lyra::wx::WxService::chime, this,
                []() { QApplication::beep(); });
    }

    clockTimer_ = new QTimer(this);
    clockTimer_->setInterval(1000);
    connect(clockTimer_, &QTimer::timeout, this, &MainWindow::tickClocks);
    clockTimer_->start();
    tickClocks();   // paint immediately, don't wait 1 s

    // Reflect the live stream state into the button + status label.
    if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
        connect(st, &lyra::ipc::HL2Stream::runningChanged,
                this, &MainWindow::updateConnState);
    }
    updateConnState();

    // ---- GitHub update checker ----
    updateChecker_ = new UpdateChecker(this);
    connect(updateChecker_, &UpdateChecker::updateAvailable,
            this, &MainWindow::onUpdateAvailable);
    connect(updateChecker_, &UpdateChecker::noUpdate,
            this, &MainWindow::onNoUpdate);
    connect(updateChecker_, &UpdateChecker::checkFailed,
            this, &MainWindow::onUpdateCheckFailed);
    // Quiet startup check ~5 s after launch (operator opt-out via the
    // update_check/check_on_startup setting), matching old Lyra.
    QSettings st2;
    // A test copy never offers itself the normal Lyra as an update.
    if (QCoreApplication::applicationName() == QLatin1String("Lyra-cpp")
        && st2.value(QStringLiteral("update_check/check_on_startup"), true).toBool()) {
        QTimer::singleShot(5000, this, [this]() { checkForUpdates(false); });
    }
}

void MainWindow::checkForUpdates(bool manual) {
    if (!updateChecker_) return;
    updateCheckManual_ = manual;
    updateChecker_->check();
}

void MainWindow::onUpdateAvailable(const QString &tag, const QString &url,
                                   const QString &body) {
    pendingUpdateUrl_ = url;
    if (updateAction_) {
        updateAction_->setText(tr("⬆  %1").arg(tag));
        updateAction_->setVisible(true);
    }
    QSettings s;
    s.setValue(QStringLiteral("update_check/latest_tag"), tag);
    s.setValue(QStringLiteral("update_check/latest_url"), url);

    // Manual check → always show the result.  Startup check → modal only
    // the FIRST time per version, and never for a version the operator
    // chose to skip.
    if (!updateCheckManual_) {
        const QStringList skipped =
            s.value(QStringLiteral("update_check/skipped_versions"))
                .toStringList();
        if (skipped.contains(tag)) return;          // silenced this version
        const QStringList seen =
            s.value(QStringLiteral("update_check/modal_seen_versions"))
                .toStringList();
        if (seen.contains(tag)) return;             // already modalled; indicator only
    }

    QMessageBox box(this);
    box.setWindowTitle(tr("Lyra update available"));
    box.setTextFormat(Qt::RichText);
    box.setText(tr("<b>Lyra %1</b> is available "
                   "(you're running %2).")
                    .arg(tag, QStringLiteral(LYRA_VERSION)));
    if (!body.trimmed().isEmpty()) {
        QString notes = body.trimmed();
        if (notes.size() > 600) notes = notes.left(600) + QStringLiteral("…");
        box.setInformativeText(notes);
    }
    QPushButton *openBtn = box.addButton(tr("Open release page"),
                                         QMessageBox::AcceptRole);
    box.addButton(tr("Remind me later"), QMessageBox::RejectRole);
    QPushButton *skipBtn = box.addButton(tr("Skip this version"),
                                         QMessageBox::DestructiveRole);
    box.exec();

    if (box.clickedButton() == openBtn) {
        QDesktopServices::openUrl(QUrl(url));
    } else if (box.clickedButton() == skipBtn) {
        QStringList skipped =
            s.value(QStringLiteral("update_check/skipped_versions"))
                .toStringList();
        if (!skipped.contains(tag)) skipped << tag;
        s.setValue(QStringLiteral("update_check/skipped_versions"), skipped);
    }
    // Record that we've shown the modal for this version (so a later
    // startup check shows only the quiet toolbar indicator).
    QStringList seen =
        s.value(QStringLiteral("update_check/modal_seen_versions"))
            .toStringList();
    if (!seen.contains(tag)) seen << tag;
    s.setValue(QStringLiteral("update_check/modal_seen_versions"), seen);
}

void MainWindow::onNoUpdate() {
    if (updateCheckManual_) {
        QMessageBox::information(
            this, tr("Check for Updates"),
            tr("You're running the latest Lyra (%1).")
                .arg(QStringLiteral(LYRA_VERSION)));
    }
}

void MainWindow::onUpdateCheckFailed(const QString &reason) {
    if (updateCheckManual_) {
        QMessageBox::warning(
            this, tr("Check for Updates"),
            tr("Couldn't check for updates:\n%1").arg(reason));
    }
}

void MainWindow::tickClocks() {
    // Re-read the system clock each tick (never increment) so the
    // display can't drift from the OS time.
    const QDateTime now = QDateTime::currentDateTime();
    if (clockLocal_)
        clockLocal_->setText(now.toString(QStringLiteral("HH:mm:ss")));
    if (clockUtc_) {
        QString utc = now.toUTC().toString(QStringLiteral("HH:mm:ss")) +
                      QStringLiteral("Z");
        // ⚠ prefix when the last drift check found the clock off (warn/bad).
        if (driftSeverity_ == TimeSync::Warn || driftSeverity_ == TimeSync::Bad)
            utc.prepend(QStringLiteral("⚠ "));
        clockUtc_->setText(utc);
    }
}

void MainWindow::showClockMenu(const QPoint &global) {
    QMenu m;
    m.addAction(tr("Check clock drift now…"), this, [this]() {
        statusBus_->show(tr("Checking PC clock against network time…"), 0);
        timeSync_->checkDrift();
    });
    m.addAction(tr("Sync time (w32tm /resync)"), this, [this]() {
        statusBus_->show(tr("Requesting Windows time re-sync…"), 0);
        timeSync_->windowsResync();
    });
    m.exec(global);
}

bool MainWindow::radioRunning() const {
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    return (st && st->isRunning()) || (p2Bridge_ && p2Bridge_->isRunning());
}

void MainWindow::onStartStop() {
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    if (!st) {
        return;
    }
    // A P2 (Saturn) session counts as "running" for Start/Stop too —
    // otherwise the button (which only checked the P1 stream) showed
    // "Start" while connected, and pressing it fell through to
    // beginConnect(), which closed the P2 session only to reopen it
    // (or a P1 radio) instead of actually stopping.
    if (p2Bridge_ && p2Bridge_->isRunning()) {
        p2Bridge_->close();
        return;
    }
    if (st->isRunning()) {
        st->close();
        return;
    }
    // Stopped → connect.  Prefer the ACTIVE rig's lastIp (family-matched).
    // lastRadio is discovery's most recent reply — with Brick2 powered it
    // is often the Brick, which then got opened as P1 and locked the HL2.
    QString ip;
    const auto rp = lyra::rig::registry::rig(
        lyra::rig::registry::activeRigId());
    if (!rp.lastIp.isEmpty())
        ip = rp.lastIp;
    if (auto *disc = qobject_cast<lyra::ipc::HL2Discovery *>(discovery_)) {
        if (ip.isEmpty()) {
            const auto saved = disc->savedRadio();
            const QString sip =
                saved.value(QStringLiteral("ip")).toString();
            const int proto =
                saved.value(QStringLiteral("protocol"), 1).toInt();
            const int want =
                lyra::rig::capabilitiesFor(rp.family).protocol;
            if (!sip.isEmpty() && (want == 0 || proto == want))
                ip = sip;
        }
    }
    beginConnect(ip);
}

void MainWindow::beginConnect(const QString &preferIp) {
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    if (!st || st->isRunning() || connectInFlight_) return;
    if (desk_ && desk_->attached() && !desk_->isHost()) {
        const QString who = desk_->peerName().isEmpty()
            ? desk_->savedHostName() : desk_->peerName();
        if (connStatus_) {
            const QString rig = desk_->hostRigLabel();
            connStatus_->setText(rig.isEmpty()
                ? tr("Host rig · %1").arg(who)
                : tr("Host rig · %1 · %2").arg(who, rig));
            connStatus_->setStyleSheet(
                QStringLiteral("QLabel{color:#7ec8e3;font-weight:bold;}"));
        }
        statusBar()->showMessage(
            tr("This desk uses the shack radio. Start that radio on the shack computer."),
            6000);
        return;
    }
    // FFTW / WDSP init calls create_rnet() after ensureWisdom(). A TCI
    // START (or lastRadio) during that nested loop used to open() with
    // prn still null.
    if (!lyra::wire::prn) {
        qWarning("[wire] beginConnect: radio layer not ready yet");
        return;
    }
    connectInFlight_ = true;
    // A fresh connect attempt ends a declared "radio lost" state.
    if (radioHealth_ != RadioHealth::Ok) {
        radioHealth_ = RadioHealth::Ok;
        pushRadioHealth();
    }
    // Arm the "radio never answered" watchdog for this attempt. It's cancelled
    // by updateConnState() the moment either wire path reports running, or by
    // a manual Stop; on timeout it tells the operator the radio wasn't found
    // (the P2/Brick path has no discovery scan, so a powered-off Brick would
    // otherwise just sit silently on "Opening…").
    armConnWatchdog();
    // Start pressed while a Saturn (P2) session is live: the operator
    // is switching radios.  Close the P2 bridge FIRST — the two wire
    // paths share the router-0 → feedIq seam and must never feed it
    // concurrently (single-feeder-thread contract, P2RxBridge.h).
    if (p2Bridge_ && p2Bridge_->isRunning()) p2Bridge_->close();

    // Multi-rig: the ACTIVE rig is the single source of truth for which
    // radio auto-opens AND on which protocol.  A P2 family (Brick / Saturn /
    // ANAN G2) opens through the P2 bridge WITH its MAC — so the Layer-2
    // model profile AND the "(BrickSDR2)" connection label both resolve —
    // then returns here; a P1 family (HL2) falls through to the legacy
    // HL2 auto-connect below.  This keeps switching rigs (Rig menu, or
    // opening a radio) coherent: it moves BOTH the config profile and the
    // connected radio together.
    //
    // This replaces the old radio/startupMac gate, which was a SECOND,
    // competing "which radio" setting parallel to the active rig: when it
    // was set it force-opened that radio regardless of the rig you'd
    // switched to (the override), and when it was empty a P2 active rig
    // fell through to the P1 path below and opened the Brick as a
    // Protocol-1 stream with no model label (operator-reported 2026-09-06).
    if (p2Bridge_) {
        const auto rp = lyra::rig::registry::rig(
            lyra::rig::registry::activeRigId());
        const bool isP2 =
            lyra::rig::capabilitiesFor(rp.family).protocol == 2;
        // A P1 open used to stamp radio/lastIp onto whichever rig was
        // *active* — including a Brick/Saturn profile. Next Start then
        // sent Protocol 2 at the HL2 (operator: "trying to use the HL2
        // as a p2 unit"). Never P2-open an address last seen as P1/HL2.
        bool ipIsP1 = (rp.family == lyra::rig::RadioFamily::Hl2);
        if (auto *d = qobject_cast<lyra::ipc::HL2Discovery *>(discovery_)) {
            const auto saved = d->savedRadio();
            const QString sip = saved.value(QStringLiteral("ip")).toString();
            const int proto =
                saved.value(QStringLiteral("protocol"), 1).toInt();
            const QString board =
                saved.value(QStringLiteral("boardName")).toString();
            if (!sip.isEmpty() && sip == rp.lastIp &&
                (proto == 1 ||
                 board.contains(QLatin1String("HermesLite"),
                                Qt::CaseInsensitive))) {
                ipIsP1 = true;
                qWarning("[wire] lastRadio %s is P1/HL2 — not opening as P2",
                         qPrintable(sip));
            }
        }
        if (rp.isValid() && isP2 && !rp.lastIp.isEmpty() && !ipIsP1) {
            auto *d = qobject_cast<lyra::ipc::HL2Discovery *>(discovery_);
            const int prefHint = protocolHintForIp(d, preferIp);
            if (!preferIp.isEmpty() && prefHint == 1) {
                qWarning("[wire] active rig is P2 but Start IP %s is P1 — "
                         "not opening Brick as P2",
                         qPrintable(preferIp));
            } else {
                const QString target =
                    (!preferIp.isEmpty() && prefHint == 2)
                        ? preferIp : rp.lastIp;
                if (connStatus_)
                    connStatus_->setText(tr("Opening %1…").arg(
                        rp.label.isEmpty() ? target : rp.label));
                qWarning("[wire] Protocol 2 open %s (%s)",
                         qPrintable(target), qPrintable(rp.label));
                // Pass the board name discovery remembered for this radio
                // so a blank model can be filled from it (Orion →
                // ANAN-200D); without it the filter board is never driven.
                QString board;
                if (d) {
                    const auto saved = d->savedRadio();
                    if (saved.value(QStringLiteral("mac")).toString()
                            .compare(rp.mac, Qt::CaseInsensitive) == 0)
                        board = saved.value(QStringLiteral("boardName"))
                                    .toString();
                }
                p2Bridge_->open(target, rp.mac, board);
                connectInFlight_ = false;
                return;
            }
        }
    }
    // Leaving Disconnected — show the connect attempt in amber (not the
    // resting red); once the stream is up, updateConnState() flips it green.
    if (connStatus_)
        connStatus_->setStyleSheet(
            QStringLiteral("QLabel{color:#f0c040;font-weight:bold;}"));
    // Thetis-style: the chosen radio is an IP, not a LAN sweep.
    // DeskHPSDR mixed P1+P2 discovery on GUI sockets (probe/scan at Start)
    // is what started the Brick-on / HL2-Start freeze-crash. Scan stays
    // on Settings → Hardware → Scan only; after that, Start opens the
    // saved HL2 address and does not keep discovering.
    QObject::disconnect(probeConn_);
    if (preferIp.isEmpty()) {
        if (connStatus_) connStatus_->setText(tr("No saved radio — Scan in Settings"));
        disarmConnWatchdog();
        connectInFlight_ = false;
        return;
    }
    if (connStatus_)
        connStatus_->setText(tr("Connecting to %1…").arg(preferIp));
    st->open(preferIp);
    connectInFlight_ = false;
}

void MainWindow::scanAndOpenFirst() {
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    auto *disc = qobject_cast<lyra::ipc::HL2Discovery *>(discovery_);
    if (!st || !disc) return;
    if (connStatus_) connStatus_->setText(tr("Scanning…"));
    QObject::disconnect(scanConn_);
    QObject::disconnect(scanDoneConn_);
    // One-shot: open the first P1 radio the sweep reports, then disarm
    // both.  P2 radios are skipped here by design — opening a Saturn
    // is an EXPLICIT act (Settings double-click, or the "Open at
    // startup" choice handled in beginConnect) so a Saturn on the LAN
    // can't hijack the legacy HL2 auto-connect.  `opened` (not the
    // sweep's found-count) drives the no-radio fallback, because a
    // sweep can find only P2 radios: count > 0 yet nothing was opened.
    auto opened = std::make_shared<bool>(false);
    scanConn_ = connect(
        disc, &lyra::ipc::HL2Discovery::radioFound, this,
        [this, st, disc, opened](const QString &fip, const QString &mac,
                                 const QString &board, int code, int beta,
                                 bool busy, int numRxs, int protocol) {
            // Auto-connect drives the P1 HL2Stream.  A P2 radio (Saturn /
            // Brick) is reported by discovery but opening one is an
            // EXPLICIT act (Settings double-click, or "Open at startup")
            // — leave the one-shot armed so a subsequent P1 reply in the
            // same sweep still auto-connects.
            if (protocol != 1) return;
            if (lyra::rig::registry::familyForBoardName(board) !=
                lyra::rig::RadioFamily::Hl2)
                return;
            QObject::disconnect(scanConn_);
            QObject::disconnect(scanDoneConn_);
            *opened = true;
            disc->rememberRadio(fip, mac, board, code, beta, busy, numRxs,
                                protocol);
            if (connStatus_)
                connStatus_->setText(tr("Connecting to %1…").arg(fip));
            st->open(fip);
        });
    // No openable radio found → reset the connecting state so the UI
    // doesn't sit on "Scanning…" forever (it flips back to the resting
    // red "No radio found").
    scanDoneConn_ = connect(
        disc, &lyra::ipc::HL2Discovery::scanFinished, this,
        [this, st, opened](int) {
            if (*opened || st->isRunning()) return;  // radioFound handled it
            QObject::disconnect(scanConn_);
            QObject::disconnect(scanDoneConn_);
            if (connStatus_) {
                connStatus_->setStyleSheet(
                    QStringLiteral("QLabel{color:#e05050;font-weight:bold;}"));
                connStatus_->setText(tr("No radio found"));
            }
        });
    disc->scan(1.5, 2, 1);
}

void MainWindow::armConnWatchdog() {
    if (!connWatchdog_) {
        connWatchdog_ = new QTimer(this);
        connWatchdog_->setSingleShot(true);
        connect(connWatchdog_, &QTimer::timeout, this, [this]() {
            auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
            const bool running = (st && st->isRunning()) ||
                                 (p2Bridge_ && p2Bridge_->isRunning());
            if (running) return;  // connected before the timer fired
            // Name the active rig if we can — else a general "the radio".
            const auto rp = lyra::rig::registry::rig(
                lyra::rig::registry::activeRigId());
            const QString who = (rp.isValid() && !rp.label.isEmpty())
                ? rp.label : tr("the radio");
            if (connStatus_) {
                connStatus_->setStyleSheet(
                    QStringLiteral("QLabel{color:#e05050;font-weight:bold;}"));
                connStatus_->setText(tr("No radio found"));
            }
            QMessageBox::warning(
                this, tr("No radio found"),
                tr("Lyra didn't get a response from %1.\n\n"
                   "Check that the radio is powered on, its network cable is "
                   "connected, and it's on the same network as this PC — then "
                   "press Start to try again.").arg(who));
        });
    }
    connWatchdog_->start(8000);  // ~8 s — a radio that is on answers in ~1-3 s
}

void MainWindow::disarmConnWatchdog() {
    if (connWatchdog_) connWatchdog_->stop();
}

namespace {
constexpr int kRadioWarnSecs = 15;   // amber "not responding"
int radioLostSecs() {
    return std::clamp(QSettings().value(
        QStringLiteral("radio/lostTimeoutSecs"), 30).toInt(), 20, 60);
}
} // namespace

void MainWindow::tickRadioWatch() {
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    const bool p1Running = st && st->isRunning();
    const bool p2Running = p2Bridge_ && p2Bridge_->isRunning();
    const bool deskRole = desk_ && desk_->attached() && !desk_->isHost();
    if ((!p1Running && !p2Running) || deskRole) {
        // Nothing to watch.  A "not responding" warning clears; a declared
        // loss stays until the operator reconnects (beginConnect clears it).
        radioWatchArmed_ = false;
        radioSilentTicks_ = 0;
        if (radioHealth_ == RadioHealth::Warn) {
            radioHealth_ = RadioHealth::Ok;
            updateConnState();
        }
        return;
    }
    const quint64 count = p2Running
        ? p2Bridge_->radioPacketCount()
        : static_cast<quint64>(st->totalDatagrams());
    if (!radioWatchArmed_ || count != radioWatchLast_) {
        radioWatchArmed_ = true;
        radioWatchLast_ = count;
        radioSilentTicks_ = 0;
        if (radioHealth_ != RadioHealth::Ok) {
            if (radioHealth_ == RadioHealth::Warn)
                qInfo("[radio] packets from the radio resumed");
            radioHealth_ = RadioHealth::Ok;
            updateConnState();
        }
        return;
    }
    ++radioSilentTicks_;
    if (radioSilentTicks_ < kRadioWarnSecs) return;
    const int lostSecs = radioLostSecs();
    if (radioSilentTicks_ >= lostSecs) {
        declareRadioLost();
        return;
    }
    if (radioHealth_ != RadioHealth::Warn)
        qWarning("[radio] no packets from the radio for %d s", radioSilentTicks_);
    radioHealth_ = RadioHealth::Warn;
    updateConnState();   // refreshes the seconds counter in the status text
}

void MainWindow::declareRadioLost() {
    const int secs = radioSilentTicks_;
    qWarning("[radio] no packets from the radio for %d s — radio lost, "
             "closing the session", secs);
    radioHealth_ = RadioHealth::Lost;
    radioSilentTicks_ = 0;
    radioWatchArmed_ = false;
    // Close the session cleanly (drops MOX/PTT) so Start reconnects from
    // scratch — a radio that was power-cycled won't resume streaming to
    // the old session anyway.
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    if (p2Bridge_ && p2Bridge_->isRunning())
        p2Bridge_->close();
    else if (st && st->isRunning())
        st->close();
    updateConnState();
    statusBar()->showMessage(
        tr("The radio stopped responding (no data for %1 s). Check its power "
           "and network cable, then press Start to reconnect.").arg(secs),
        30000);
}

void MainWindow::pushRadioHealth() {
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    const bool anyRunning = (st && st->isRunning()) ||
                            (p2Bridge_ && p2Bridge_->isRunning());
    const bool lost = radioHealth_ == RadioHealth::Lost;
    for (auto *cat : std::as_const(catServers_))
        cat->setRadioState(anyRunning, lost);
    // Desk value: 0 ok, 1 not responding, 2 lost, 3 stopped (nothing
    // running, not lost).  3 lets the desk offer Reconnect radio.
    const int h = lost ? 2
                : radioHealth_ == RadioHealth::Warn ? 1
                : anyRunning ? 0 : 3;
    if (desk_ && desk_->attached() && desk_->isHost()
            && h != radioHealthSent_) {
        desk_->sendRadioHealth(h);
        radioHealthSent_ = h;
    }
}

void MainWindow::updateConnState() {
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    const bool running   = st && st->isRunning();
    const bool p2Running = p2Bridge_ && p2Bridge_->isRunning();
    // A live connection (either wire path) cancels the startup watchdog.
    if (running || p2Running) disarmConnWatchdog();
    // The button reflects EITHER wire path — a live P2 session is
    // just as "running" as a live P1 stream (see onStartStop).
    const bool anyRunning = running || p2Running;
    if (startStopAction_) {
        startStopAction_->setText(anyRunning ? tr("■  Stop")
                                             : tr("▶  Start"));
    }
    const bool deskRole = desk_ && desk_->attached() && !desk_->isHost();
    // On a remote desk the button only appears as Reconnect radio, when
    // the shack's radio is lost (2) or stopped (3).
    const int deskHostHealth = deskRole ? desk_->hostRadioHealth() : 0;
    const bool deskReconnect = deskRole && !anyRunning
                               && (deskHostHealth == 2 || deskHostHealth == 3);
    const bool hideLocalStart = deskRole && !anyRunning && !deskReconnect;
    if (startStopAction_) {
        if (deskReconnect)
            startStopAction_->setText(tr("↻  Reconnect radio"));
        startStopAction_->setEnabled(!hideLocalStart);
        startStopAction_->setVisible(!hideLocalStart);
    }
    if (startStopBtn_) {
        // Green when stopped (the button says "Start"); red when running
        // (it says "Stop") — the colour signals the ACTION the click does.
        startStopBtn_->setVisible(!hideLocalStart);
        startStopBtn_->setEnabled(!hideLocalStart);
        startStopBtn_->setToolTip(deskReconnect
            ? tr("Ask the shack PC to start its radio again. Receive only; "
                 "it does not transmit.")
            : deskRole
            ? tr("This desk uses the shack radio. Detach to start a radio here.")
            : QString());
        startStopBtn_->setStyleSheet(
            anyRunning
                ? QStringLiteral("QToolButton{color:#e53935;font-weight:bold;}")
                : QStringLiteral("QToolButton{color:#4caf50;font-weight:bold;}"));
    }
    if (connStatus_) {
        // The P1 stream and the P2 bridge are mutually exclusive; show
        // whichever is live (Saturn sessions are tagged so the operator
        // knows which wire path is up).
        const bool warn = radioHealth_ == RadioHealth::Warn
                          && (running || p2Running);
        const bool lost = radioHealth_ == RadioHealth::Lost
                          && !running && !p2Running;
        const int hostHealth = deskRole ? desk_->hostRadioHealth() : 0;
        if (warn)
            connStatus_->setText(
                tr("Radio not responding (%1 s)…").arg(radioSilentTicks_));
        else if (lost)
            connStatus_->setText(tr("Radio lost — press Start to reconnect"));
        else if (running && st)
            connStatus_->setText(tr("Connected to %1").arg(st->targetIp()));
        else if (p2Running) {
            // Show the resolved marketed model (BrickSDR, Saturn, …) rather
            // than hardcoding "Saturn" — the P2 path serves the whole family.
            const QString m = p2Bridge_->modelLabel();
            connStatus_->setText(m.isEmpty()
                ? tr("Connected to %1 (P2)").arg(p2Bridge_->targetIp())
                : tr("Connected to %1 (%2, P2)").arg(p2Bridge_->targetIp(), m));
        }
        else if (deskRole) {
            const QString who = desk_->peerName().isEmpty()
                ? desk_->savedHostName() : desk_->peerName();
            const QString rig = desk_->hostRigLabel();
            if (hostHealth == 2)
                connStatus_->setText(
                    tr("Host rig · %1 · radio lost (not responding)").arg(who));
            else if (hostHealth == 1)
                connStatus_->setText(
                    tr("Host rig · %1 · radio not responding…").arg(who));
            else if (hostHealth == 3)
                connStatus_->setText(
                    tr("Host rig · %1 · radio stopped").arg(who));
            else
                connStatus_->setText(rig.isEmpty()
                    ? tr("Host rig · %1").arg(who)
                    : tr("Host rig · %1 · %2").arg(who, rig));
        }
        else
            connStatus_->setText(tr("Disconnected"));
        // Green = connected, cyan = the shack's radio, red = disconnected.
        connStatus_->setStyleSheet(
            (warn || hostHealth == 1)
                ? QStringLiteral("QLabel{color:#f0c040;font-weight:bold;}")
            : (lost || hostHealth == 2)
                ? QStringLiteral("QLabel{color:#e53935;font-weight:bold;}")
            : (running || p2Running)
                ? QStringLiteral("QLabel{color:#4caf50;font-weight:bold;}")
                : deskRole
                    ? QStringLiteral("QLabel{color:#7ec8e3;font-weight:bold;}")
                    : QStringLiteral("QLabel{color:#e53935;font-weight:bold;}"));
    }
    if (toolsMenu_)
        toolsMenu_->setAvailable(QStringLiteral("freqcal"), !deskRole);
    // A remote desk plays the shack's audio another way, with nothing to replay.
    if (auto *eng = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_))
        eng->setReplayArmed(anyRunning && !deskRole);
    if (replayAct_) {
        replayAct_->setVisible(!deskRole);
    }
    if (replaySaveAct_) {
        replaySaveAct_->setVisible(!deskRole);
    }
    replayRunning_ = anyRunning;
    updateReplayChips();
    if (deskRole) {
        if (QDockWidget *d = docks_.value(QStringLiteral("freqcal"))) {
            if (d->isVisible()) d->hide();
        }
    }
    if (st)
        st->setSuppressLocalTxBadge(deskRole);
    if (settingsDlg_)
        settingsDlg_->setRemoteDesk(deskRole);
    if (deskMenuShown_ != deskRole) {
        deskMenuShown_ = deskRole;
        rebuildRigMenu();
    }
    pushRadioHealth();
}

void MainWindow::updateTciStatus() {
    if (!tciStatus_) return;
    if (!tci_ || !tci_->running()) {
        tciStatus_->clear();
        tciStatus_->setVisible(false);
        return;
    }
    const int n = tci_->clientCount();
    tciStatus_->setVisible(true);
    const QString lock = tci_->remoteLockText();
    if (n > 0) {
        tciStatus_->setText(tr("● TCI: %1").arg(n));
        tciStatus_->setStyleSheet(QStringLiteral("color:#4caf50;font-weight:bold;"));
        tciStatus_->setToolTip(tr("%n TCI client(s) connected", "", n));
    } else {
        tciStatus_->setText(tr("● TCI"));
        tciStatus_->setStyleSheet(QStringLiteral("color:#f0c040;"));
        tciStatus_->setToolTip(tr("TCI server listening — no clients connected"));
    }
    if (!lock.isEmpty())
        tciStatus_->setToolTip(tciStatus_->toolTip() + QLatin1Char('\n') + lock);
}

bool MainWindow::event(QEvent *e) {
    // Block dock-separator resizing while panels are locked.  QMainWindow sets
    // a split cursor on the main window when the pointer is over a draggable
    // dock separator (its own hit-test); if a press lands there while locked,
    // swallow it so the separator-drag never starts.  This locks resizing
    // WITHOUT clamping dock sizes (which fought the layout on a locked
    // restart).  Narrow guard — only a locked left-press on a split cursor.
    if (panelsLocked_ && e->type() == QEvent::MouseButtonPress) {
        const Qt::CursorShape cs = cursor().shape();
        if (cs == Qt::SplitHCursor || cs == Qt::SplitVCursor) {
            auto *me = static_cast<QMouseEvent *>(e);
            if (me->button() == Qt::LeftButton) return true;   // eat it
        }
    }
    return QMainWindow::event(e);
}

void MainWindow::applyPanelLock(bool locked) {
    // Locked = panels can't be dragged / floated / closed (no title-bar
    // grip) AND can't be resized via the dock separators (see event()).
    // Unlocked = full feature set.  Mirrors the Python-Lyra "Lock panels".
    panelsLocked_ = locked;   // gates the separator-resize block in event()
    const QDockWidget::DockWidgetFeatures f =
        locked ? QDockWidget::NoDockWidgetFeatures : kUnlockedFeatures;
    for (auto *dock : std::as_const(docks_)) {
        // The chip-summoned tool windows (TX DSP rack: Speech / EQ /
        // Combinator / Plating, RX EQ, CW console, CW decoder) are floating
        // tool windows reached from the header chip-strip — they are NOT part
        // of the lockable main layout.  Locking them removed their features
        // (so the CW console + decoder became unreachable) AND froze their
        // size, so the chips could no longer open them.  Always keep them
        // fully featured + unfrozen, regardless of the lock, so the launchers
        // keep working.  Mirrors DockDragController's float-only predicate.
        const QString on = dock->objectName();
        if (isChipSummonedPanel(on)) {
            // A chip panel currently housed in a grouped rack re-tiles / tabs
            // INSIDE the rack (Movable + Closable) but never floats OUT of it —
            // the rack's own no-tear-out controller manages that, so leave its
            // features alone regardless of the main-window lock.
            if (qobject_cast<lyra::ui::PanelRack *>(dock->window())) {
                dock->setFeatures(QDockWidget::DockWidgetMovable
                                  | QDockWidget::DockWidgetClosable);
                continue;
            }
            dock->setFeatures(kUnlockedFeatures);
            if (QWidget *tb = dock->titleBarWidget()) {
                tb->setCursor(moveCursor());   // rack docks always draggable
                if (auto *fb = tb->findChild<QToolButton *>(QStringLiteral("dockFloat")))
                    fb->setVisible(true);
                if (auto *cb = tb->findChild<QToolButton *>(QStringLiteral("dockClose")))
                    cb->setVisible(true);
            }
            continue;
        }
        dock->setFeatures(f);
        // Our custom title bar's float/close buttons aren't governed by
        // the dock feature flags, so toggle them by hand to match the
        // locked state.  The "?" help badge stays available either way.
        if (QWidget *tb = dock->titleBarWidget()) {
            // Locked → plain arrow (not draggable); unlocked → move cursor.
            tb->setCursor(locked ? QCursor(Qt::ArrowCursor) : moveCursor());
            if (auto *fb = tb->findChild<QToolButton *>(
                    QStringLiteral("dockFloat")))
                fb->setVisible(!locked);
            if (auto *cb = tb->findChild<QToolButton *>(
                    QStringLiteral("dockClose")))
                cb->setVisible(!locked);
        }
        // Lock disables move / float / close (and the drag-to-dock gesture via
        // DockWidgetMovable) — it deliberately does NOT clamp dock sizes.  An
        // earlier setFixedSize()-on-lock froze each dock and, on a locked
        // restart, fought the maximize/layout — collapsing the window to title
        // strips, or stranding the panels at a sub-window size with a big void.
        // Resizing via the (now clearly visible) dock separators stays allowed
        // while locked; that's a fair trade for a layout that always restores
        // correctly.
    }
}

// Explicit operator-driven layout saves (View ▸ Save my layout / Save to slot N)
// are refused out loud during a LYRA_TEST_SIZE run rather than silently no-op'd —
// the title bar says LAYOUT SAVING DISABLED, and that has to be the whole truth.
void MainWindow::refuseLayoutWrite() {
    statusBar()->showMessage(
        tr("Layout saving is disabled for this session (safe boot, or a "
           "LYRA_TEST_SIZE diagnostic) so it can't overwrite your real "
           "layout."), 6000);
}

// Clamp the window into the screen it landed on.  A geometry saved on a screen
// that no longer exists (or is now smaller) otherwise restores a window that is
// partly or wholly off the desktop — unreachable title bar, panels laid out for
// pixels that aren't there.
void MainWindow::fitWindowToScreen() {
    // frameGeometry() only knows the window decoration once the window exists.
    // restoreLayout() runs from the constructor, so defer until it's on screen —
    // measuring before that gives an answer that is confidently wrong.
    if (!isVisible()) {
        QTimer::singleShot(0, this, &MainWindow::fitWindowToScreen);
        return;
    }
    const QScreen *sc = screen();
    if (!sc) sc = QGuiApplication::primaryScreen();
    if (!sc) return;
    const QRect avail = sc->availableGeometry();
    if (isMaximized() || isFullScreen()) return;   // the WM already fits those

    QRect g = frameGeometry();
    if (avail.contains(g)) return;                 // already fine — leave it alone

    g.setSize(g.size().boundedTo(avail.size()));
    if (g.right()  > avail.right())  g.moveRight(avail.right());
    if (g.bottom() > avail.bottom()) g.moveBottom(avail.bottom());
    if (g.left()   < avail.left())   g.moveLeft(avail.left());
    if (g.top()    < avail.top())    g.moveTop(avail.top());

    // frameGeometry includes the WM decoration; setGeometry works in client
    // coordinates, so carry the frame margins across.
    const QMargins deco(geometry().left()   - frameGeometry().left(),
                        geometry().top()    - frameGeometry().top(),
                        frameGeometry().right()  - geometry().right(),
                        frameGeometry().bottom() - geometry().bottom());
    setGeometry(g.marginsRemoved(deco));
    qInfo("[layout] restored window did not fit %dx%d — clamped to the screen",
          avail.width(), avail.height());
}

void MainWindow::setLayoutUseFactory(bool on) {
    if (testWindowSize().isValid() || safeBootLayout())
        return;
    layoutUseFactory_ = on;
    QSettings s;
    const QString p = layoutSlotPrefix();
    s.setValue(p + QStringLiteral("useFactory"), on);
    if (on)
        s.remove(p + QStringLiteral("windowState"));
}

void MainWindow::saveLayout() {
    if (testWindowSize().isValid()) return;   // diagnostic run — see testWindowSize()
    if (safeBootLayout()) return;             // safe boot is READ-ONLY — see safeBootLayout()
    if (lyra::backup::layoutRestoredThisRun()) return;   // keep the restored one
    // While SUB is showing the second pan, keep the session slot as the
    // pre-SUB arrangement so launch / SUB-off do not inherit the SUB docks.
    if (auto *rx2 = docks_.value(QStringLiteral("panadapter2"));
        rx2 && rx2->isVisible())
        return;
    QSettings s;
    const QString p = layoutSlotPrefix();     // this display setup's own slot
    // Grouped-rack panels are children of their rack window, not the main
    // window, so main-window saveState() naturally omits them; each rack
    // persists its own geometry/state separately.
    s.setValue(p + QStringLiteral("geometry"), saveGeometry());
    if (prefs_)
        s.setValue(p + QStringLiteral("panadapterSplit"), prefs_->panadapterSplit());
    // Factory is rebuilt on launch, not photographed.  Writing saveState()
    // here was GitHub #20: Recall factory looked fine, close saved a bad
    // blob, restart restored the corruption.
    if (layoutUseFactory_) {
        s.setValue(p + QStringLiteral("useFactory"), true);
        s.remove(p + QStringLiteral("windowState"));
        s.remove(p + QStringLiteral("dockVis"));
    } else {
        s.setValue(p + QStringLiteral("useFactory"), false);
        s.setValue(p + QStringLiteral("windowState"), saveState());
        s.setValue(p + QStringLiteral("dockVis"), captureMainDockVis(docks_));
    }
    saveLayoutUndoStack();
}

void MainWindow::restoreLayout() {
    QSettings s;
    const QString p = layoutSlotPrefix();

    // A LYRA_TEST_SIZE session shows what a FRESH machine of that size gets.  So
    // it builds the factory layout outright and never reads a saved slot — not
    // this setup's, not a migrated one, none.  Reading the store here made the
    // diagnostic depend on whatever happened to be in QSettings, which is the one
    // thing it must NOT depend on: the question is "what does a new operator
    // see?", and a new operator has nothing saved.
    if (testWindowSize().isValid()) {
        applyDefaultLayout();
        layoutSource_ = QStringLiteral("FACTORY (diagnostic run — no slot read)");
        qInfo("[layout] %s", qUtf8Printable(layoutSource_));
        applyPanelLock(s.value(QStringLiteral("ui/panelsLocked"), false).toBool());
        return;
    }

    // Safe boot (--safe / LYRA_SAFE): come up in the factory arrangement without
    // touching the saved slot, so the hatch is a guaranteed way in even when the
    // operator's remembered layout is what crashes the restore.  saveLayout()
    // bails under safe boot (see safeBootLayout()), so this is fully
    // non-destructive — their layout restores normally next normal launch.
    if (safeBootLayout()) {
        applyDefaultLayout();
        layoutSource_ =
            QStringLiteral("FACTORY (safe boot — saved layout left untouched)");
        qWarning("[layout] %s", qUtf8Printable(layoutSource_));
        applyPanelLock(s.value(QStringLiteral("ui/panelsLocked"), false).toBool());
        return;
    }

    // Repeated-startup-crash recovery (see the RHI safe-mode ladder in main()).
    // If a prior launch crashed during UI build even in the software renderer,
    // the fault is very likely a persisted window layout this build can't
    // restore (e.g. one saved by an older Lyra).  Purge the saved layout and
    // come up in the factory arrangement so a bad remembered layout can never
    // lock a tester out with no on-screen way back — every other setting is
    // kept.  One-shot: the flag is cleared here so a normal restore resumes
    // next launch.
    if (s.value(QStringLiteral("ui/uiSafeReset"), false).toBool()) {
        s.remove(QStringLiteral("ui/uiSafeReset"));
        s.sync();
        purgeSavedLayoutKeys();
        applyDefaultLayout();
        layoutSource_ =
            QStringLiteral("FACTORY (layout reset after repeated startup crash)");
        qWarning("[layout] %s", qUtf8Printable(layoutSource_));
        applyPanelLock(s.value(QStringLiteral("ui/panelsLocked"), false).toBool());
        return;
    }

    // One-time migration: an operator upgrading from a build with the single
    // global slot keeps the layout they have.  Their current setup adopts it;
    // the legacy keys are left in place (harmless, and a downgrade still works).
    if (!s.contains(p + QStringLiteral("windowState"))
        && s.contains(QStringLiteral("ui/windowState"))) {
        s.setValue(p + QStringLiteral("geometry"),
                   s.value(QStringLiteral("ui/geometry")));
        s.setValue(p + QStringLiteral("windowState"),
                   s.value(QStringLiteral("ui/windowState")));
        s.setValue(p + QStringLiteral("panadapterSplit"),
                   s.value(QStringLiteral("ui/panadapterSplit")));
        qInfo("[layout] adopted the pre-existing layout into slot '%s'",
              qUtf8Printable(layoutSlotKey()));
    }

    layoutRestoring_ = true;
    const QByteArray geo = s.value(p + QStringLiteral("geometry")).toByteArray();
    if (!geo.isEmpty()) {
        restoreGeometry(geo);   // includes the maximized/normal flag
        fitWindowToScreen();
    } else {
        // This display setup is new to us: open maximized / full screen — the
        // way the operator runs it (and old Lyra defaulted).  Once they size or
        // maximize and close, saveGeometry() persists it for THIS setup.
        setWindowState(windowState() | Qt::WindowMaximized);
    }
    const bool wantFactory =
        s.value(p + QStringLiteral("useFactory"), false).toBool();
    const QByteArray st = s.value(p + QStringLiteral("windowState")).toByteArray();
    if (wantFactory || st.isEmpty()) {
        // Rebuild factory (GitHub #20).  Do not restoreState a photograph
        // of factory — that blob is what scrambled laptops after restart.
        applyDefaultLayout();
        layoutSource_ = wantFactory
            ? QStringLiteral("FACTORY (sticky, slot '%1')").arg(layoutSlotKey())
            : QStringLiteral("FACTORY (slot '%1' was empty)").arg(layoutSlotKey());
    } else {
        hideMainDocksForRestore(docks_);
        restoreState(st);
        applyMainDockVis(docks_,
                         s.value(p + QStringLiteral("dockVis")).toMap());
        layoutUseFactory_ = false;
        layoutSource_ = QStringLiteral("restored slot '%1'").arg(layoutSlotKey());
    }
    qInfo("[layout] %s", qUtf8Printable(layoutSource_));
    // The panadapter/waterfall divider lives inside the panadapter dock's QML,
    // so QMainWindow::saveState() knows nothing about it — carry it in the slot
    // alongside.  Absent (new setup) leaves whatever Prefs loaded.
    if (prefs_) {
        const QVariant sp = s.value(p + QStringLiteral("panadapterSplit"));
        if (sp.isValid()) prefs_->setPanadapterSplit(sp);
    }
    // Apply the persisted lock state (default unlocked).
    const bool locked =
        s.value(QStringLiteral("ui/panelsLocked"), false).toBool();
    if (lockAction_) {
        lockAction_->setChecked(locked);   // fires toggled -> applyPanelLock
    } else {
        applyPanelLock(locked);
    }
}

void MainWindow::saveUserLayout() {
    // Snapshot the CURRENT arrangement into dedicated "user default"
    // keys — separate from the ui/geometry+windowState session auto-save
    // so "Restore my saved layout" always returns to THIS deliberate
    // arrangement regardless of how the panels drift between sessions.
    if (testWindowSize().isValid() || safeBootLayout()) return refuseLayoutWrite();
    QSettings s;
    s.setValue(QStringLiteral("ui/userGeometry"), saveGeometry());
    s.setValue(QStringLiteral("ui/userWindowState"), saveState());
    s.setValue(QStringLiteral("ui/userDockVis"), captureMainDockVis(docks_));
    // The panadapter/waterfall divider isn't part of saveState() — it's
    // a QML SplitView inside the dock — so snapshot it alongside.
    if (prefs_) {
        s.setValue(QStringLiteral("ui/userPanadapterSplit"),
                   prefs_->panadapterSplit());
    }
    QMessageBox::information(
        this, tr("Layout saved"),
        tr("Current panel arrangement saved as your default.\n\n"
           "View → \"Restore my saved layout\" returns to this any time. "
           "\"Reset to default layout\" always goes to the built-in "
           "arrangement."));
}

void MainWindow::restoreUserLayout() {
    QSettings s;
    const QByteArray st =
        s.value(QStringLiteral("ui/userWindowState")).toByteArray();
    if (st.isEmpty()) {
        QMessageBox::information(
            this, tr("No saved layout"),
            tr("You haven't saved a layout yet.\n\nArrange the panels how "
               "you want them, then View → \"Save current layout as my "
               "default\"."));
        return;
    }
    applyLiveDockState(st, s.value(QStringLiteral("ui/userPanadapterSplit")),
                       s.value(QStringLiteral("ui/userDockVis")).toMap());
}

// The machine-specific-key filter + the export/restore engine now live in
// lyra::backup (src/backup.{h,cpp}); the interactive section-picker restore
// dialog is lyra::ui::restoreBackupInteractive (settingsdialog.cpp).  Both the
// File menu here and the Settings → Backup & Restore tab route through them.

void MainWindow::flushLayoutToSettings() {
    // Persist the live dock arrangement + window geometry so an export or
    // snapshot taken mid-session reflects the current layout (it's otherwise
    // only written on close).  Cheap; safe to call anytime.
    saveLayout();
}

void MainWindow::exportSettings() {
    flushLayoutToSettings();   // export reflects what's on screen now
    const QString docs =
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    QString path = QFileDialog::getSaveFileName(
        this, tr("Export Lyra settings"),
        docs + QStringLiteral("/lyra-profile.lyra"),
        tr("Lyra profile (*.lyra)"));
    if (path.isEmpty()) return;
    if (!path.endsWith(QStringLiteral(".lyra"), Qt::CaseInsensitive))
        path += QStringLiteral(".lyra");
    if (!lyra::backup::exportToFile(path)) {
        QMessageBox::warning(this, tr("Export failed"),
            tr("Couldn't write the profile to:\n%1").arg(path));
        return;
    }
    QMessageBox::information(this, tr("Settings exported"),
        tr("Saved your settings (layout + preferences) to:\n%1\n\n"
           "Your radio address and the graphics backend are left out, so the "
           "file is safe to share or move to another PC.").arg(path));
}

void MainWindow::importSettings() {
    // File-menu Import → the same selective restore the Backup & Restore tab
    // uses (choose which sections to bring back), then an offered restart.
    const QString docs =
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Import Lyra settings"), docs,
        tr("Lyra profile (*.lyra);;All files (*)"));
    if (path.isEmpty()) return;
    restoreBackup(path);
}

void MainWindow::restoreBackup(const QString &path) {
    QWidget *over = settingsDlg_ && settingsDlg_->isVisible()
        ? static_cast<QWidget *>(settingsDlg_) : this;
    // Unsaved profile changes are asked about before anything is written, so
    // "Save" can never land on top of a profile the backup just restored.
    const RestoreOutcome done = restoreBackupInteractive(
        over, path, [this]() { return confirmProfileExit(); });
    if (done == RestoreOutcome::RestartNow)
        relaunch();
    else
        exitConfirmed_ = false;      // still running: ask again on the way out
}

// Start a fresh Lyra, then close this one.  --await-primary is mandatory:
// this instance still holds the single-instance lock while it tears down, so
// a plain relaunch would ping this dying window and exit (operator-observed
// 2026-09-06).  With the flag the new process waits for this one to exit.
void MainWindow::relaunch() {
    QStringList args = QCoreApplication::arguments().mid(1);
    if (!args.contains(QStringLiteral("--await-primary")))
        args << QStringLiteral("--await-primary");
    QProcess::startDetached(QCoreApplication::applicationFilePath(), args);
    close();
}

// ── Share a single layout as a small .lyralayout file ──────────────────────
// A "layout" here is just the panel arrangement (saveState()) + the
// panadapter/waterfall split — NOT window geometry, so it drops onto any
// monitor.  Export writes a tiny JSON; import applies it live.

void MainWindow::exportLayoutToFile() {
    flushLayoutToSettings();   // capture the arrangement on screen right now

    bool ok = false;
    QString name = QInputDialog::getText(
        this, tr("Export layout"),
        tr("Name this layout (shown to whoever imports it):"),
        QLineEdit::Normal, tr("My Lyra layout"), &ok).trimmed();
    if (!ok) return;
    if (name.isEmpty()) name = tr("Lyra layout");

    QString slug;
    for (const QChar c : name)
        slug += (c.isLetterOrNumber() || c == QLatin1Char(' ') ||
                 c == QLatin1Char('-') || c == QLatin1Char('_'))
                    ? c : QLatin1Char('_');
    if (slug.trimmed().isEmpty()) slug = QStringLiteral("lyra-layout");

    const QString docs =
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    QString path = QFileDialog::getSaveFileName(
        this, tr("Export Lyra layout"),
        docs + QStringLiteral("/") + slug + QStringLiteral(".lyralayout"),
        tr("Lyra layout (*.lyralayout)"));
    if (path.isEmpty()) return;
    if (!path.endsWith(QStringLiteral(".lyralayout"), Qt::CaseInsensitive))
        path += QStringLiteral(".lyralayout");

    QJsonObject o;
    o[QStringLiteral("lyraLayout")] = 1;                       // format version
    o[QStringLiteral("app")]        = QStringLiteral("lyra-cpp");
    o[QStringLiteral("name")]       = name;
    o[QStringLiteral("created")]    =
        QDateTime::currentDateTime().toString(Qt::ISODate);
    // Dock positions + open/closed + sizes, base64 so it rides in JSON.
    o[QStringLiteral("windowState")] =
        QString::fromLatin1(saveState().toBase64());
    if (prefs_)
        o[QStringLiteral("panadapterSplit")] =
            QJsonValue::fromVariant(prefs_->panadapterSplit());

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, tr("Export failed"),
            tr("Couldn't write the layout file:\n%1").arg(path));
        return;
    }
    f.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
    f.close();
    QMessageBox::information(this, tr("Layout exported"),
        tr("Saved the layout \"%1\" to:\n%2\n\n"
           "Share this file (Discord, email, …) — whoever gets it opens "
           "Settings → Backup & Restore → \"Import layout\" to use it. It "
           "carries only the panel arrangement, so it drops onto any screen "
           "size.").arg(name, path));
}

void MainWindow::importLayoutFromFile() {
    const QString docs =
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Import Lyra layout"), docs,
        tr("Lyra layout (*.lyralayout);;All files (*)"));
    if (path.isEmpty()) return;

    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, tr("Import failed"),
            tr("Couldn't read the file:\n%1").arg(path));
        return;
    }
    QJsonParseError perr{};
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &perr);
    f.close();
    if (perr.error != QJsonParseError::NoError || !doc.isObject()) {
        QMessageBox::warning(this, tr("Not a Lyra layout"),
            tr("That file isn't a valid Lyra layout file."));
        return;
    }
    const QJsonObject o = doc.object();
    const QByteArray st = QByteArray::fromBase64(
        o.value(QStringLiteral("windowState")).toString().toLatin1());
    if (!o.contains(QStringLiteral("lyraLayout")) || st.isEmpty()) {
        QMessageBox::warning(this, tr("Not a Lyra layout"),
            tr("That file doesn't contain a Lyra panel layout.\n\n"
               "(A full backup is a .lyra file — restore it under "
               "\"Restore\" instead.)"));
        return;
    }
    QString name = o.value(QStringLiteral("name")).toString().trimmed();
    if (name.isEmpty()) name = tr("(unnamed)");

    if (QMessageBox::question(this, tr("Apply this layout?"),
            tr("Apply the layout \"%1\"?\n\nYour panels will rearrange to "
               "match it. Your settings, frequency and audio are untouched.")
                .arg(name),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes)
        != QMessageBox::Yes)
        return;

    QVariant split;
    const QJsonValue spv = o.value(QStringLiteral("panadapterSplit"));
    if (!spv.isUndefined() && !spv.isNull())
        split = spv.toVariant();
    applyLiveDockState(st, split);
    flushLayoutToSettings();
    QMessageBox::information(this, tr("Layout applied"),
        tr("Now using the layout \"%1\".\n\nTo keep it in a slot for quick "
           "recall later, use View → Layouts → \"Save current layout to\".")
            .arg(name));
}

void MainWindow::refreshLayoutMenus() {
    // Refresh each slot's menu label to its saved name (or "(empty)"), and
    // disable recall for an empty slot.  Called on Layouts-menu aboutToShow.
    QSettings s;
    for (int i = 0; i < 4; ++i) {
        const int slot = i + 1;
        const QString base = QStringLiteral("layouts/%1/").arg(slot);
        QString name = s.value(base + QStringLiteral("name")).toString();
        const bool empty =
            s.value(base + QStringLiteral("windowState")).toByteArray().isEmpty();
        if (name.isEmpty()) name = tr("Layout %1").arg(slot);
        if (layoutSaveActs_[i]) {
            layoutSaveActs_[i]->setText(
                empty ? tr("Slot %1  —  (empty)").arg(slot)
                      : tr("Slot %1  —  %2").arg(slot).arg(name));
        }
        if (layoutRecallActs_[i]) {
            layoutRecallActs_[i]->setText(
                empty ? tr("Slot %1  —  (empty)").arg(slot)
                      : tr("%1  (slot %2)").arg(name).arg(slot));
            layoutRecallActs_[i]->setEnabled(!empty);
        }
    }
    refreshLayoutUndoAction();
}

void MainWindow::applyLiveDockState(const QByteArray &st, const QVariant &split,
                                   const QVariantMap &dockVis) {
    layoutRestoring_ = true;
    if (layoutSnapTimer_)
        layoutSnapTimer_->stop();
    // restoreGeometry() on a visible window crushes docks. restoreState()
    // will not hide a dock that is already open (QTBUG-44935) — that is
    // why Recall test1 left Profiles/Display up after factory. Hide the
    // main docks first, restore the blob, then apply the saved vis map.
    hideMainDocksForRestore(docks_);
    if (!restoreState(st))
        qWarning("[layout] restoreState rejected the saved dock blob");
    applyMainDockVis(docks_, dockVis);
    if (prefs_ && split.isValid())
        prefs_->setPanadapterSplit(split);
    applyPanelLock(
        QSettings().value(QStringLiteral("ui/panelsLocked"), false).toBool());
    setLayoutUseFactory(false);
    layoutCurrent_ = saveState();
    QTimer::singleShot(600, this, [this]() { layoutRestoring_ = false; });
}

void MainWindow::applyDockLayout(const QByteArray &geo, const QByteArray &st,
                                const QVariant &split, bool persistSession) {
    layoutRestoring_ = true;
    if (!geo.isEmpty() && !isVisible()) {
        restoreGeometry(geo);
        fitWindowToScreen();
    }
    if (!st.isEmpty()) {
        hideMainDocksForRestore(docks_);
        restoreState(st);
    }
    if (prefs_ && split.isValid())
        prefs_->setPanadapterSplit(split);
    applyPanelLock(
        QSettings().value(QStringLiteral("ui/panelsLocked"), false).toBool());
    QTimer::singleShot(600, this, [this, persistSession]() {
        layoutRestoring_ = false;
        if (persistSession)
            saveLayout();
    });
}

void MainWindow::capturePreSubLayout() {
    QSettings s;
    s.setValue(QStringLiteral("ui/subOff/geometry"), saveGeometry());
    s.setValue(QStringLiteral("ui/subOff/windowState"), saveState());
    if (prefs_)
        s.setValue(QStringLiteral("ui/subOff/panadapterSplit"),
                   prefs_->panadapterSplit());
}

bool MainWindow::restorePreSubLayout(QDockWidget *rx2) {
    QSettings s;
    const QByteArray st =
        s.value(QStringLiteral("ui/subOff/windowState")).toByteArray();
    if (st.isEmpty())
        return false;
    applyDockLayout(s.value(QStringLiteral("ui/subOff/geometry")).toByteArray(),
                    st,
                    s.value(QStringLiteral("ui/subOff/panadapterSplit")),
                    true);
    if (rx2)
        rx2->setVisible(false);
    s.remove(QStringLiteral("ui/subOff/geometry"));
    s.remove(QStringLiteral("ui/subOff/windowState"));
    s.remove(QStringLiteral("ui/subOff/panadapterSplit"));
    return true;
}

void MainWindow::applySubOnArrangement(QDockWidget *rx2) {
    layoutRestoring_ = true;
    if (prefs_ && prefs_->subLayoutEnabled()) {
        const int slot = prefs_->subLayoutSlot();
        QSettings s;
        const QString base = QStringLiteral("layouts/%1/").arg(slot);
        const QByteArray st =
            s.value(base + QStringLiteral("windowState")).toByteArray();
        if (!st.isEmpty()) {
            applyDockLayout(
                s.value(base + QStringLiteral("geometry")).toByteArray(),
                st,
                s.value(base + QStringLiteral("panadapterSplit")),
                false);
            rx2->setVisible(true);
            QTimer::singleShot(0, this, [this, rx2]() {
                if (rx2 && !rx2->isVisible())
                    showRx2KeepingControlHeights(rx2);
                else
                    layoutRestoring_ = false;
            });
            return;
        }
    }
    if (!rx2->isVisible())
        showRx2KeepingControlHeights(rx2);
    else
        layoutRestoring_ = false;
}

void MainWindow::syncRx2Pan() {
    auto *rx2 = docks_.value(QStringLiteral("panadapter2"));
    if (!rx2) return;
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    const bool dual = st && st->dualAdc();
    if (QAction *a = rx2->toggleViewAction()) {
        a->setVisible(dual);
        a->setEnabled(dual);
    }
    const bool want = dual && st->subEnabled();
    const bool was = rx2->isVisible();

    if (want) {
        if (!was)
            capturePreSubLayout();
        applySubOnArrangement(rx2);
        return;
    }
    if (was || !QSettings().value(QStringLiteral("ui/subOff/windowState"))
                    .toByteArray().isEmpty()) {
        if (!restorePreSubLayout(rx2)) {
            layoutRestoring_ = true;
            hideRx2ReturningHeight(rx2);
        }
    }
}

void MainWindow::showRx2KeepingControlHeights(QDockWidget *rx2) {
    auto *mainPan = docks_.value(QStringLiteral("panadapter"));
    const int winH = height();
    const int topH = mainPan ? mainPan->height() : 0;
    QList<QDockWidget *> bottoms;
    QList<int> bottomHs;
    for (auto it = docks_.cbegin(); it != docks_.cend(); ++it) {
        QDockWidget *d = it.value();
        if (!d || d == rx2 || d == mainPan) continue;
        if (!d->isVisible() || d->isFloating()) continue;
        if (dockWidgetArea(d) == Qt::BottomDockWidgetArea) {
            bottoms.append(d);
            bottomHs.append(qMax(1, d->height()));
        }
    }
    rx2->show();
    QTimer::singleShot(0, this, [this, rx2, mainPan, winH, topH, bottoms,
                                 bottomHs]() {
        if (mainPan && topH > 160) {
            const int rx2H = qBound(120, topH / 3, topH - 120);
            resizeDocks({mainPan, rx2}, {topH - rx2H, rx2H}, Qt::Vertical);
        }
        if (!bottoms.isEmpty())
            resizeDocks(bottoms, bottomHs, Qt::Vertical);
        if (height() > winH)
            resize(width(), winH);
        layoutRestoring_ = false;
        saveLayout();
    });
}

void MainWindow::hideRx2ReturningHeight(QDockWidget *rx2) {
    auto *mainPan = docks_.value(QStringLiteral("panadapter"));
    const int winH = height();
    int give = rx2->height();
    if (mainPan) give += mainPan->height();
    QList<QDockWidget *> bottoms;
    QList<int> bottomHs;
    for (auto it = docks_.cbegin(); it != docks_.cend(); ++it) {
        QDockWidget *d = it.value();
        if (!d || d == rx2 || d == mainPan) continue;
        if (!d->isVisible() || d->isFloating()) continue;
        if (dockWidgetArea(d) == Qt::BottomDockWidgetArea) {
            bottoms.append(d);
            bottomHs.append(qMax(1, d->height()));
        }
    }
    rx2->hide();
    QTimer::singleShot(0, this, [this, mainPan, winH, give, bottoms, bottomHs]() {
        if (mainPan && give > 80)
            resizeDocks({mainPan}, {give}, Qt::Vertical);
        if (!bottoms.isEmpty())
            resizeDocks(bottoms, bottomHs, Qt::Vertical);
        if (height() != winH)
            resize(width(), winH);
        layoutRestoring_ = false;
        saveLayout();
    });
}

void MainWindow::saveNamedLayout(int slot) {
    if (testWindowSize().isValid() || safeBootLayout()) return refuseLayoutWrite();
    // Photograph BEFORE the name dialog. Closing that dialog must not
    // be what we save.
    const QByteArray geo = saveGeometry();
    const QByteArray st = saveState();
    const QVariantMap vis = captureMainDockVis(docks_);
    const QVariant split = prefs_ ? prefs_->panadapterSplit() : QVariant();
    QSettings s;
    const QString base = QStringLiteral("layouts/%1/").arg(slot);
    QString cur = s.value(base + QStringLiteral("name")).toString();
    if (cur.isEmpty()) cur = tr("Layout %1").arg(slot);
    bool ok = false;
    QString name = QInputDialog::getText(
        this, tr("Save layout — slot %1").arg(slot),
        tr("Name this layout:"), QLineEdit::Normal, cur, &ok).trimmed();
    if (!ok) return;
    if (name.isEmpty()) name = tr("Layout %1").arg(slot);
    s.setValue(base + QStringLiteral("name"), name);
    s.setValue(base + QStringLiteral("geometry"), geo);
    s.setValue(base + QStringLiteral("windowState"), st);
    s.setValue(base + QStringLiteral("dockVis"), vis);
    if (split.isValid())
        s.setValue(base + QStringLiteral("panadapterSplit"), split);
    setLayoutUseFactory(false);
    statusBar()->showMessage(
        tr("Saved layout \"%1\" to slot %2.").arg(name).arg(slot), 4000);
}

void MainWindow::recallNamedLayout(int slot) {
    QSettings s;
    const QString base = QStringLiteral("layouts/%1/").arg(slot);
    const QByteArray st =
        s.value(base + QStringLiteral("windowState")).toByteArray();
    if (st.isEmpty()) {
        QMessageBox::information(
            this, tr("Empty layout slot"),
            tr("Slot %1 is empty.\n\nArrange the panels how you like, then "
               "View → Layouts → \"Save current layout to\" → slot %1.")
                .arg(slot));
        return;
    }
    applyLiveDockState(st, s.value(base + QStringLiteral("panadapterSplit")),
                       s.value(base + QStringLiteral("dockVis")).toMap());
    statusBar()->showMessage(tr("Recalled layout slot %1.").arg(slot), 4000);
}

void MainWindow::applyDefaultLayout() {
    layoutRestoring_ = true;
    // The factory arrangement — BUILT, not restored from a captured blob.
    //
    // It used to be a QMainWindow::saveState() snapshot embedded in the source.
    // A snapshot is a photograph of one machine's screen: that one was 2560px
    // wide, taken on the author's desktop, with the floating tool windows parked
    // at x = 2580..4518 — i.e. on his second monitor.  Every new operator
    // inherited it, and on a smaller screen Qt crushed the panels to make it fit.
    // Placing the docks in code instead makes the default correct at ANY window
    // size, and it stays correct when the panel set changes, with no capture-and-
    // re-embed ritual.
    //
    // The arrangement is the one that fits the published 1600x900 minimum:
    //
    //   +---------------------------------------------------------+
    //   |  PANADAPTER  +  waterfall                               |
    //   +--------------------+----------+-------------------------+
    //   |  TUNING            |  METER   |  FILTERS                |
    //   +--------------------+----------+-------------------------+
    //   |  AUDIO                                                  |
    //   +---------------------------------------------------------+
    //   |  BAND                                                   |
    //   +---------------------------------------------------------+
    //   |  TX                                                     |
    //   +---------------------------------------------------------+
    //
    // Audio (needs ~1258px) and TX (~1056px) are wide enough that nothing fits
    // beside them at 1600, so they each take a full row.  Display, Profiles and
    // Solar/Propagation are CLOSED: they don't fit alongside the rest at the
    // minimum, and the published spec says so plainly.  One click in the View
    // menu opens any of them on a bigger screen.
    auto dock = [this](const char *n) {
        return docks_.value(QLatin1String(n));
    };
    QDockWidget *pan = dock("panadapter");
    QDockWidget *tun = dock("tuning");
    QDockWidget *met = dock("meter");
    QDockWidget *flt = dock("modefilter");
    QDockWidget *aud = dock("audio");
    QDockWidget *bnd = dock("band");
    QDockWidget *tx  = dock("tx");

    // Clean slate — but only for the always-on panels.  Chip-summoned rack/CW
    // tool windows keep whatever state they're in, so a reset doesn't pop all
    // of them open in the operator's face.
    for (auto *d : std::as_const(docks_)) {
        if (isChipSummonedPanel(d->objectName())) continue;
        d->setFloating(false);
        removeDockWidget(d);   // also hides it; re-shown below if it's in the set
    }

    if (pan) { addDockWidget(Qt::TopDockWidgetArea, pan);    pan->show(); }
    if (tun) { addDockWidget(Qt::BottomDockWidgetArea, tun); tun->show(); }

    // Do the VERTICAL splits first, so each row spans the full width.  Splitting
    // row 1 horizontally first would nest the later rows INSIDE the Tuning
    // column instead of below it.
    if (tun && aud) { splitDockWidget(tun, aud, Qt::Vertical);   aud->show(); }
    if (aud && bnd) { splitDockWidget(aud, bnd, Qt::Vertical);   bnd->show(); }
    if (bnd && tx)  { splitDockWidget(bnd, tx,  Qt::Vertical);   tx->show();  }
    // Now subdivide row 1.
    if (tun && met) { splitDockWidget(tun, met, Qt::Horizontal); met->show(); }
    if (met && flt) { splitDockWidget(met, flt, Qt::Horizontal); flt->show(); }

    // Proportions.  resizeDocks normalises, so these read as ratios rather than
    // pixels — but they're the panels' honest widths and heights, so on a
    // 1600x900 screen they land at close to their natural size.  Row 1's Tuning
    // share is sized for a SPLIT VFO pair, not just simplex, so turning SPLIT on
    // doesn't shove the row out of shape.
    // Filters needs 539px for its TX-BW combo to be reachable, so give it a
    // little headroom rather than exactly its floor — the separators and frame
    // eat a few pixels, and a panel that is one combo short of usable is no
    // better than one that's half missing.  Tuning takes the slack: it has the
    // most give (its VFO-B slot only claims space when SPLIT is on).
    if (tun && met && flt)
        resizeDocks({tun, met, flt}, {800, 220, 580}, Qt::Horizontal);
    if (pan && tun && aud && bnd && tx)
        resizeDocks({pan, tun, aud, bnd, tx}, {300, 224, 122, 112, 64},
                    Qt::Vertical);

    // Factory split (invalid QVariant → the QML restores its 60/40 default,
    // proportional rather than the absolute pixel height a snapshot would bake
    // in).
    // Under safe boot the layout store is read-only — setPanadapterSplit(QVariant())
    // would remove the persisted ui/panadapterSplit key, so skip it (the operator's
    // real slot keeps its own split, restored on the next normal launch).
    if (prefs_ && !safeBootLayout()) prefs_->setPanadapterSplit(QVariant());
    setLayoutUseFactory(true);
    layoutCurrent_ = saveState();
    // Menu recall: docks are already live.  Startup waits for docksReady.
    if (docksReadyEmitted_) {
        QTimer::singleShot(800, this, [this]() {
            if (layoutUseFactory_)
                layoutCurrent_ = saveState();
            layoutRestoring_ = false;
        });
    }
}

// ── Layout undo (randol request) ─────────────────────────────────────────
// Snapshot the whole dock arrangement (saveState) before each change so a
// mis-dropped panel can be walked back.  Only the dock ARRANGEMENT is
// captured — not the panadapter/waterfall QML divider (a separate
// prefs_->panadapterSplit, which restoreState doesn't disturb) — so an undo
// puts the panels back without touching the spectrum split.
//
// The stack is PERSISTED, per display setup, alongside that setup's layout.  An
// undo that evaporates on exit is no use to an operator who only notices the
// damage the next morning — which is exactly when they notice it.
static constexpr int kLayoutUndoMax = 5;   // a few steps of headroom

void MainWindow::loadLayoutUndoStack() {
    layoutUndoStack_.clear();
    const QVariantList v =
        QSettings().value(layoutSlotPrefix() + QStringLiteral("undo")).toList();
    for (const QVariant &e : v) {
        const QByteArray b = e.toByteArray();
        if (!b.isEmpty()) layoutUndoStack_.append(b);
    }
    while (layoutUndoStack_.size() > kLayoutUndoMax)
        layoutUndoStack_.removeFirst();
}

void MainWindow::saveLayoutUndoStack() {
    if (testWindowSize().isValid() || safeBootLayout()) return;   // read-only session — writes nothing
    QVariantList v;
    v.reserve(layoutUndoStack_.size());
    for (const QByteArray &b : std::as_const(layoutUndoStack_)) v.append(b);
    QSettings().setValue(layoutSlotPrefix() + QStringLiteral("undo"), v);
}

void MainWindow::initLayoutUndo() {
    layoutSnapTimer_ = new QTimer(this);
    layoutSnapTimer_->setSingleShot(true);
    layoutSnapTimer_->setInterval(400);   // coalesce one drag's several signals
    connect(layoutSnapTimer_, &QTimer::timeout,
            this, &MainWindow::commitLayoutSnapshot);
    // Hook the two signals a drag-drop actually fires: dockLocationChanged
    // (moved to a new area / tabified) and topLevelChanged (floated/re-docked).
    // NOT visibilityChanged — that also fires on tab-clicks and would pollute
    // the stack with noise that isn't an arrangement change.
    for (auto *d : std::as_const(docks_)) {
        connect(d, &QDockWidget::dockLocationChanged,
                this, &MainWindow::onLayoutMaybeChanged);
        connect(d, &QDockWidget::topLevelChanged,
                this, &MainWindow::onLayoutMaybeChanged);
    }
    layoutCurrent_ = saveState();   // baseline = the just-restored arrangement
    loadLayoutUndoStack();          // history from this setup's previous sessions
    refreshLayoutUndoAction();
}

void MainWindow::onLayoutMaybeChanged() {
    if (layoutRestoring_) return;   // ignore signals from our own restoreState
    layoutSnapTimer_->start();      // (re)arm the debounce
}

void MainWindow::commitLayoutSnapshot() {
    if (layoutRestoring_) return;
    const QByteArray now = saveState();
    if (now == layoutCurrent_) return;             // nothing actually moved
    layoutUndoStack_.append(layoutCurrent_);       // the PRE-change arrangement
    while (layoutUndoStack_.size() > kLayoutUndoMax)
        layoutUndoStack_.removeFirst();            // drop the oldest
    layoutCurrent_ = now;
    setLayoutUseFactory(false);                    // operator moved a dock
    saveLayoutUndoStack();                         // survives a restart
    refreshLayoutUndoAction();
}

void MainWindow::undoLayoutChange() {
    if (layoutUndoStack_.isEmpty()) {
        statusBar()->showMessage(
            tr("Nothing to undo — the panel layout hasn't changed."), 3000);
        return;
    }
    layoutRestoring_ = true;
    layoutSnapTimer_->stop();                       // cancel any pending commit
    const QByteArray prev = layoutUndoStack_.takeLast();
    restoreState(prev);
    layoutCurrent_ = prev;
    setLayoutUseFactory(false);
    // restoreState resets each dock's features — re-apply the lock state, as
    // recallNamedLayout does.
    applyPanelLock(
        QSettings().value(QStringLiteral("ui/panelsLocked"), false).toBool());
    saveLayoutUndoStack();
    refreshLayoutUndoAction();
    const int left = layoutUndoStack_.size();
    statusBar()->showMessage(
        left > 0
            ? tr("Layout undone — %1 more step%2 available.")
                  .arg(left).arg(left == 1 ? QString() : QStringLiteral("s"))
            : tr("Layout undone."), 3000);
    // Clear the guard only AFTER restoreState's settling signals have drained
    // (they'd otherwise re-arm the debounce and push a spurious snapshot).
    // 600 ms > the 400 ms debounce, so any deferred dock signals are ignored.
    QTimer::singleShot(600, this, [this]() { layoutRestoring_ = false; });
}

void MainWindow::refreshLayoutUndoAction() {
    if (!layoutUndoAct_) return;
    const int n = layoutUndoStack_.size();
    layoutUndoAct_->setEnabled(n > 0);
    layoutUndoAct_->setText(n > 0 ? tr("&Undo layout change  (%1)").arg(n)
                                  : tr("&Undo layout change"));
}

// TX-rip Phase 1 (Q2): setTciMicSource / setTxDspWorker method bodies
// removed; declarations dropped in mainwindow.h.  TX wiring rebuilt per
// docs/TX_ARCHITECTURAL_MAPPING.md §10.3.

bool MainWindow::confirmProfileExit() {
    if (exitConfirmed_ || !profileUi_) return true;
    // Never hold these up with a question: Windows ending the session (or
    // the installer closing Lyra), and a radio that is transmitting.
    if (qApp->isSavingSession()) return true;
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    if (st && st->moxActive()) return true;
    // A connected desk has borrowed the live settings; they are not the
    // operator's own changes.
    if (deskUndoFilters_ || deskUndoRack_ || deskUndoTuneDrive_ || deskUndoRx_)
        return true;
    exitAsking_ = true;
    const bool leave = profileUi_->confirmExit();
    exitAsking_ = false;
    exitConfirmed_ = leave;
    return leave;
}

void MainWindow::closeEvent(QCloseEvent *event) {
    // First, while everything still runs, so Cancel leaves Lyra untouched.
    if (exitAsking_ || !confirmProfileExit()) {
        event->ignore();
        return;
    }
    if (midi_) midi_->shutdown();   // releases TX if a MIDI button holds it
    if (keys_) keys_->shutdown();   // and the same for a keyboard shortcut
    if (recorder_) recorder_->stop();   // finishes the WAV and session.json
    if (playerDlg_) playerDlg_->hide(); // stops playback
    if (qrv_)
        qrv_->flushQrtBlocking(2500);
    saveLayout();
    // Persist each grouped rack's geometry + open state so it recalls next launch.
    if (dspRack_)     dspRack_->store();
    if (optionsRack_) optionsRack_->store();

    // Task #47 — QML null-safety on shutdown teardown.
    //
    // Every QML panel binds against the C++ service-object context
    // properties exposed by makeQuick() (Stream, Wdsp, WdspEngine,
    // Prefs, Bands, BandPlan, Status, BandMemory, Gen, Time, Memory,
    // Eibi, Spots, Meter, Help, Discovery).  Those services are
    // parented to QCoreApplication and are destroyed by Qt's child
    // cleanup AFTER aboutToQuit returns — i.e. AFTER this MainWindow
    // is gone but possibly BEFORE every QQuickWidget has finished
    // tearing its scene-graph down on a deferred event.  Any binding
    // that re-evaluates in that window (e.g. a deleteLater on a
    // ListView delegate touching Stream.rx1FreqHz) reads a dangling
    // pointer.  No crash — Qt's qmlEngine warns ("Cannot read
    // property ... of null") and the noise drowns out real warnings.
    //
    // Fix: drop every QQuickWidget's QML scene synchronously HERE,
    // while every service is still alive and reachable.  setSource()
    // with an empty URL unloads the root component, releases all
    // bindings, and disconnects the scene graph — by the time this
    // returns no QML expression can fire against any service object,
    // regardless of teardown order downstream.
    //
    // Cheap (a handful of widgets), idempotent (a re-shown window
    // would have to call setSource() again anyway), and contained to
    // one path — the eventual feature owner (Profile Manager v0.2.x
    // dialog, etc.) gets the same protection for free since every
    // QQuickWidget is reached via findChildren<>.
    const auto qws = findChildren<QQuickWidget *>();
    for (auto *qw : qws) {
        if (qw) qw->setSource(QUrl());
    }

    QMainWindow::closeEvent(event);
}

// ----------------------------------------------------------------
// TX-0c-pa-debug — HL2 telemetry strip refresh.
//
// Reads the TX-0a Q_PROPERTYs (hl2TempC / hl2SupplyV / paCurrentA),
// formats "HL2: T 24.7°C  V 12.3 V  PA 0.00 A".  NaN getters (no
// telemetry frames yet, e.g. pre-Start) render as "—" so the strip
// is always coherent.  PA current goes BOLD RED at ≥50 mA — the
// operator's at-a-glance "RF on the air" indicator.  Threshold is
// safely above the worst-case noise on a NaN/zero idle reading and
// well below any keyed-bias level (HL2+ idle PA bias ≈ 200 mA on
// the operator's unit; full tune draws ~1.8 A).
//
// Updates fire from HL2Stream::statsChanged (~5 Hz via statsTimer_),
// the same signal that already drives the existing stats UI — no
// new timer, no new wake-ups, no impact on the EP2/wire cadence.
void MainWindow::refreshHl2TelemetryStrip() {
    if (!hl2TelemLabel_) return;
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    if (!st) return;

    auto fmt = [](double v, int prec, const QString &unit) -> QString {
        if (std::isnan(v)) return QStringLiteral("—");
        return QStringLiteral("%1 %2").arg(v, 0, 'f', prec).arg(unit);
    };

    const double t   = st->hl2TempC();
    const double v   = st->hl2SupplyV();
    const double pa  = st->paCurrentA();

    hl2TelemLabel_->setText(QStringLiteral("HL2: T %1  V %2  PA %3")
        .arg(fmt(t,  1, QStringLiteral("°C")))
        .arg(fmt(v,  2, QStringLiteral("V")))
        .arg(fmt(pa, 2, QStringLiteral("A"))));

    // RF-on indicator: PA current red+bold ≥50 mA.  Stays muted blue
    // when PA is idle (gateware off, MOX off, or PA-enable unchecked)
    // so the operator sees a clean transition on each keydown/keyup.
    const bool paLive = !std::isnan(pa) && pa >= 0.05;
    hl2TelemLabel_->setStyleSheet(paLive
        ? QStringLiteral("QLabel{color:#ff4040;font-family:Consolas,"
                         "Menlo,monospace;padding:0 8px;font-weight:bold;}")
        : QStringLiteral("QLabel{color:#8fa6ba;font-family:Consolas,"
                         "Menlo,monospace;padding:0 8px;}"));
}

// ----------------------------------------------------------------
// TX-0c-fsm — space-bar TOGGLE PTT (Thetis / conventional-rig behaviour).
//
// Press space once → TX on; press again → TX off.  This mirrors Thetis
// (space flips chkMOX.Checked on KeyDown, no KeyUp handling) and every
// rig with a PTT-lock — so operators need no retraining.  It flips the
// SAME shared MOX truth the TxPanel MOX button toggles
// (`Stream.requestMox(!Stream.moxActive)`), so the two are identical:
// space can un-key a MOX-button transmission and vice-versa.
//
// Why toggle over the old momentary press/hold: momentary depended on
// reliably receiving the KeyRelease — a lost release (window loses
// focus mid-transmit, a popup opens, focus moves to a field) stranded
// the radio transmitting.  A toggle has no release dependency, so that
// whole stuck-carrier class is gone.
//
// Auto-repeat presses (held key) are ignored so a held space doesn't
// cycle TX/RX.  Turning ON honours the typing/dialog/popup guards so a
// space still types into a freq overlay / QLineEdit / Settings; turning
// OFF is UNCONDITIONAL (never strand TX on).  We consume the whole space
// press/release burst we act on so a focused combo/button never sees it.
//
// Limitation (unchanged): QML TextField focus inside the embedded
// QQuickWidgets is NOT detected (Qt reports the QQuickWidget as the
// focus widget).  The only such surface is TuningPanel's freq-entry
// overlay, hidden until an explicit click — operator-controlled.

// A QML text-entry item (TextField / TextInput / TextEdit inside a
// QQuickWidget) does NOT show up as the focus WIDGET — Qt reports the host
// QQuickWidget there.  It IS the application focus OBJECT, though, so ask
// it whether it accepts text input: a focused text editor answers
// Qt::ImEnabled = true, non-text items (buttons, the panadapter) answer
// false.  This is what lets space type into the CW-console macro editor /
// free-hand field / freq-entry overlay instead of keying MOX (K4XD #13).
static bool qmlTextInputHasFocus() {
    QObject *fo = QGuiApplication::focusObject();
    if (!fo) return false;
    QInputMethodQueryEvent q(Qt::ImEnabled);
    QCoreApplication::sendEvent(fo, &q);
    return q.value(Qt::ImEnabled).toBool();
}

static bool isEditableFocus(QWidget *fw) {
    if (fw) {
        if (qobject_cast<QLineEdit *>(fw))       return true;
        if (qobject_cast<QSpinBox *>(fw))        return true;
        if (qobject_cast<QPlainTextEdit *>(fw))  return true;
        if (qobject_cast<QTextEdit *>(fw))       return true;
    }
    // Catch QML text entry the widget-type checks above miss (the focus
    // widget is the QQuickWidget, not the inner TextField).
    return qmlTextInputHasFocus();
}

// App-wide key preview (installed on qApp).  The single home for space-bar
// PTT: it runs BEFORE the focused widget's own key handling, so a focused
// QComboBox (Mode/Step) or QPushButton (band button) can't consume Space to
// open its popup / click itself the way keyPressEvent-after-focus allowed
// (Pierre HS0ZRT report).  This is the Qt equivalent of Thetis's KeyPreview.
bool MainWindow::eventFilter(QObject *watched, QEvent *event) {
    const QEvent::Type t = event->type();
    // The operator's own shortcuts come first; Space PTT keeps the space bar.
    if (keys_ && (t == QEvent::KeyPress || t == QEvent::KeyRelease
                  || t == QEvent::ShortcutOverride)) {
        auto *ke = static_cast<QKeyEvent *>(event);
        if (t == QEvent::KeyRelease) {
            if (keys_->release(ke)) return true;
        } else if (!(ke->key() == Qt::Key_Space && prefs_
                     && prefs_->spaceBarPttEnabled()
                     && !(ke->modifiers() & ~Qt::KeypadModifier))) {
            QWidget *fw = QApplication::focusWidget();
            const bool blocked = (fw && qobject_cast<QDialog *>(fw->window()))
                || QApplication::activePopupWidget()
                || QApplication::activeModalWidget();
            const bool typing = isEditableFocus(fw);
            if (t == QEvent::ShortcutOverride) {
                if (keys_->overrides(ke, typing, blocked)) {
                    ke->accept();       // not a menu shortcut: send the key on
                    return true;
                }
            } else if (keys_->press(ke, typing, blocked)) {
                return true;
            }
        }
    }
    if ((t == QEvent::KeyPress || t == QEvent::KeyRelease)
        && prefs_ && prefs_->spaceBarPttEnabled()) {
        auto *ke = static_cast<QKeyEvent *>(event);
        if (ke->key() == Qt::Key_Space) {
            // Swallow the paired release + any auto-repeat presses for a space
            // press we acted on, so a focused button/combo never reacts to the
            // space at all.  If we passed the initiating press through (typing
            // into a field), these flow through the same way.
            if (t == QEvent::KeyRelease) {
                const bool consume = spaceConsumedPress_;
                spaceConsumedPress_ = false;
                if (consume) return true;
                return QMainWindow::eventFilter(watched, event);
            }
            if (ke->isAutoRepeat()) {
                if (spaceConsumedPress_) return true;  // swallow held-key repeats
                return QMainWindow::eventFilter(watched, event);
            }
            // First (non-repeat) press: toggle MOX exactly as the MOX button
            // does — flip the one shared wire-MOX truth.
            if (desk_ && desk_->deskSide()) {
                if (desk_->voiceHeld() && desk_->moxLit() && desk_->deskOwnsKey()) {
                    desk_->requestRemoteMox(false);
                    spaceConsumedPress_ = true;
                    return true;
                }
                QWidget *fw = QApplication::focusWidget();
                const bool inDialog = fw && qobject_cast<QDialog *>(fw->window());
                if (desk_->voiceHeld() && !isEditableFocus(fw) && !inDialog
                    && !QApplication::activePopupWidget()) {
                    desk_->requestRemoteMox(true);
                    spaceConsumedPress_ = true;
                    return true;
                }
            }
            if (auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_)) {
                if (st->moxActive()) {
                    st->requestMox(false);       // un-key: ALWAYS allowed
                    spaceConsumedPress_ = true;
                    return true;
                }
                // Keying ON honours the guards so a space still types into a
                // field / behaves in a dialog / while a popup is open.  A
                // floating dock's window is a QDockWidget (not QDialog), so
                // PTT still keys from a torn-off panel.
                QWidget *fw = QApplication::focusWidget();
                const bool inDialog = fw && qobject_cast<QDialog *>(fw->window());
                if (!isEditableFocus(fw) && !inDialog
                    && !QApplication::activePopupWidget()) {
                    st->keyedBy(QStringLiteral("the space bar"));
                    st->requestMox(true);        // key ON
                    spaceConsumedPress_ = true;
                    return true;
                }
                // MOX off + typing context → let the space type a character.
            }
        }
    }
    if (t == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent *>(event);
        const int k = ke->key();
        int delta = 0;
        if (k == Qt::Key_Left)       delta = -1000;
        else if (k == Qt::Key_Right) delta =  1000;
        else if (k == Qt::Key_Up)    delta =    10;
        else if (k == Qt::Key_Down)  delta =   -10;
        if (delta != 0) {
            QWidget *fw = QApplication::focusWidget();
            const bool inDialog = fw && qobject_cast<QDialog *>(fw->window());
            const bool comboOrList = fw && (qobject_cast<QComboBox *>(fw)
                || qobject_cast<QAbstractItemView *>(fw));
            auto *fo = QGuiApplication::focusObject();
            const bool onLed = qobject_cast<lyra::ui::FreqDisplay *>(fo);
            if (!isEditableFocus(fw) && !inDialog && !comboOrList && !onLed
                && !QApplication::activePopupWidget()) {
                if (nudgeFocusedVfoHz(delta))
                    return true;
            }
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

bool MainWindow::nudgeFocusedVfoHz(int deltaHz) {
    auto *st = qobject_cast<lyra::ipc::HL2Stream *>(stream_);
    if (!st) return false;
    auto *eng = qobject_cast<lyra::dsp::WdspEngine *>(wdspEngine_);
    const int off1 = eng ? eng->markerOffsetHz() : 0;
    const int off2 = eng ? eng->markerOffsetHzRx2() : 0;
    auto clampCarrier = [](qint64 hz) {
        return quint32(std::clamp(hz, qint64(0), qint64(2'147'483'647)));
    };
    const bool rx2 = st->subEnabled() && st->focusedRx() == 2;
    if (rx2) {
        if (st->splitEnabled() || !st->subEnabled()) {
            st->setVfoBHz(clampCarrier(qint64(st->vfoBHz()) + deltaHz));
        } else {
            const qint64 carrier = qint64(st->rx2FreqHz()) + off2 + deltaHz;
            st->setRx2FreqHz(clampCarrier(carrier - off2));
        }
    } else {
        const qint64 carrier = qint64(st->rx1FreqHz()) + off1 + deltaHz;
        st->setRx1FreqHz(clampCarrier(carrier - off1));
    }
    return true;
}

void MainWindow::keyPressEvent(QKeyEvent *event) {
    // #176 — F1..F12 fire the assigned CW macro (global accelerator, like a
    // real contest keyer: works regardless of which dock has focus).  Gated to
    // CW modes (the keyer no-ops elsewhere) + not while typing in a field (so
    // editing a macro's text doesn't trip a send).  The model expands tokens
    // + drives Stream.sendCw + the live "sending" highlight.
    if (cwMacros_ && prefs_ && !event->isAutoRepeat()
        && event->key() >= Qt::Key_F1 && event->key() <= Qt::Key_F12) {
        const QString m = prefs_->mode().toUpper();
        const int fn = event->key() - Qt::Key_F1 + 1;
        if ((m == QLatin1String("CWU") || m == QLatin1String("CWL"))
            && !isEditableFocus(QApplication::focusWidget())) {
            cwMacros_->sendByFkey(fn);
            event->accept();
            return;
        }
        // #89 — in a VOICE mode, F1..F12 fire the assigned voice-keyer clip
        // (same global-accelerator idiom as the CW macros; no collision since
        // it's mode-gated).  Only when the keyer is live (B1 wired the injector)
        // and not while typing in a field.
        const bool voiceMode = (m == QLatin1String("USB") || m == QLatin1String("LSB")
            || m == QLatin1String("AM") || m == QLatin1String("SAM")
            || m == QLatin1String("DSB") || m == QLatin1String("FM"));
        if (voiceKeyer_ && voiceMode && voiceKeyer_->live()
            && !isEditableFocus(QApplication::focusWidget())) {
            voiceKeyer_->playByFkey(fn);
            event->accept();
            return;
        }
    }
    QMainWindow::keyPressEvent(event);
}

} // namespace lyra::ui
