// Lyra — QMainWindow dock shell (UI framing).
//
// The app's top-level window is a QtWidgets QMainWindow so we get the
// proven Qt docking system (movable / floatable / snappable / tabbed
// panels + saveState/restoreState layout persistence), matching the
// Python-Lyra UX.  All native C++ — Qt Widgets is a C++ module
// compiled into the binary; there is no Python and no GIL anywhere.
//
// The Vulkan scene-graph content (panadapter now; waterfall + more
// later) renders through the Qt Quick scene graph embedded INSIDE
// docks via QQuickWidget.  Control panels currently still live in the
// central QQuickWidget (Main.qml) and get peeled into their own docks
// in later steps.

#pragma once

#include <vector>
#include <QHash>
#include <QImage>
#include <QMainWindow>
#include <QList>
#include <QPoint>
#include <QStringList>
#include <QVariant>

class QAction;
class QDockWidget;
class QLabel;
class QMenu;
class QShowEvent;
class QToolButton;
class QQuickWidget;
class QTimer;
class QSystemTrayIcon;

namespace lyra::wx { class WxService; }
namespace lyra::qrv { class QrvClient; }
namespace lyra::midi { class MidiController; }
namespace lyra::keys { class KeyShortcuts; }
namespace lyra::solar { class SolarService; }
namespace lyra::wire { class P2RxBridge; }
namespace lyra::hardware { class ActiveFrontEndModel; }
namespace lyra::profile { class ProfileManager; class CompanionLauncher; }
namespace lyra::cat { class SerialPtt; class SerialCwKey; class CatServer; }
namespace lyra::tx { class ClipBank; class VoiceKeyer; }
namespace lyra::recorder { class RecorderEngine; class SessionConverter; }
namespace lyra::kiwi { struct Tune; }
namespace lyra { struct WebReceiver; }
namespace lyra::ui {

class ProfileUi;
class CwMacroModel;
class EqModel;
class SpeechModel;
class CombinatorModel;
class PlateModel;
class TunerMemory;

class Prefs;
class SettingsDialog;
class PowerCurveBox;
class Help;
class HelpHint;
class HelpCard;
class HelpDialog;
class LogDialog;
class PlayerDialog;
class KiwiDialog;
class Bands;
class BandPlan;
class StatusBus;
class TimeSync;
class BandMemory;
class AgcMemory;
class DriveWatts;
class GenSlots;
class XvtrSlots;
class TimeStations;
class MemoryStore;
class EibiStore;
class SpotStore;
class SpotHoleFeeder;
class DxClusterFeeder;
class TciServer;
class DeskLink;
class MeterModel;
class UsbBcd;
class UpdateChecker;
class WxIndicator;
class NcdxfFollow;
class DockDragController;
class AudioScopePanel;
class ChipMenu;
class SwrSweepPanel;
class PanelRack;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    // The four C++ service objects are exposed to every embedded QML
    // surface as context properties (Discovery / Stream / Wdsp /
    // WdspEngine), so each panel binds whatever it needs.
    MainWindow(QObject *discovery, QObject *stream,
               QObject *wdsp, QObject *wdspEngine,
               Prefs *prefs, lyra::wx::WxService *wx,
               lyra::profile::ProfileManager *profiles,
               QWidget *parent = nullptr);

    // TX-rip Phase 1 (Q2): setTciMicSource / setTxDspWorker removed —
    // the TX DSP subsystem is being rebuilt from empty files per the
    // signed Phase 0 architectural mapping (docs/TX_ARCHITECTURAL_MAPPING.md
    // §10.3).  Re-introduced when the new TX path lands.

    // Connect orchestration (also called from the main.cpp startup
    // auto-connect): probe <preferIp> first and open it ONLY if the
    // radio actually answers; otherwise fall back to a scan and open
    // the first radio found.  preferIp empty -> scan directly.  Prevents
    // the blind open of a stale saved IP that left the UI stuck
    // "Connecting…" to a radio that moved / changed lease / is off.
    void beginConnect(const QString &preferIp);

    bool docksAreReady() const { return docksReadyEmitted_; }

signals:
    // Emitted once all deferred QML docks have finished loading. Auto-start
    // must wait for this — opening the radio during QQuickWidget/Vulkan
    // construction freezes the panadapter.
    void docksReady();

public:
    // Startup "radio never answered" watchdog. armConnWatchdog() starts a
    // one-shot timer when a connect is initiated; a successful connection
    // (runningChanged) or a manual Stop cancels it via disarmConnWatchdog();
    // on timeout it pops a message (the operator likely powered the radio
    // off, or it's on the wrong network).
    void armConnWatchdog();
    void disarmConnWatchdog();

    // Radio-lost monitor.  Once a second, checks that packets are still
    // arriving from the connected radio (P1 EP6 datagrams / P2 status).
    // 15 s of silence → amber "Radio not responding"; the operator-set
    // timeout (radio/lostTimeoutSecs, 20..60 s, default 30) → the radio
    // is declared lost: the session closes, the status turns red, CAT
    // answers only PS0; and a remote desk is told.  Counted in timer
    // ticks, not wall time, so a long UI freeze can't trip it on its own.
    void tickRadioWatch();
    void declareRadioLost();
    void pushRadioHealth();   // CAT + remote desk

    // Exposed so main.cpp's early aboutToQuit teardown handler can
    // close the P2 session before destroy_cmaster() tears down the
    // router/DSP state the session's IQ callbacks dispatch into.
    lyra::wire::P2RxBridge *p2Bridge() const { return p2Bridge_; }

    // Transient status-bar bus (QML `Status` + C++ advisories).
    StatusBus *statusBus() const { return statusBus_; }

    // Share JUST the panel layout as a small .lyralayout file (driven from
    // Settings → Backup & Restore → "Share a layout").  Arrangement only —
    // no window size/position, so a layout is monitor-independent and safe to
    // swap between users.  Import applies it live (panels rearrange) — no
    // restart.  Public so the Settings dialog can invoke them.
    void exportLayoutToFile();
    void importLayoutFromFile();

protected:
    void closeEvent(QCloseEvent *event) override;
    // Ask about unsaved profile changes.  False = stay in Lyra.
    bool confirmProfileExit();
    bool exitConfirmed_ = false;   // already asked on this way out
    bool exitAsking_ = false;      // the question is on screen
    void showEvent(QShowEvent *event) override;
    // While panels are locked, swallow dock-separator resize presses so the
    // layout can't be re-proportioned by accident (the point of Lock).  Done
    // by event interception — NOT by clamping dock sizes (that fought the
    // window layout and collapsed panels on a locked restart).
    bool event(QEvent *event) override;
    // Custom dock title bars (makeDockTitleBar) replace QDockWidget's built-in
    // title bar — and with it Qt's native drag-to-dock.  DockDragController
    // (installed as the title bars' event filter) restores drag/float/dock/
    // snap/tabify; double-click float-toggle lives there too.
    // #176 CW-macro / #89 voice-keyer F1..F12 global accelerators.  Space-bar
    // PTT is NOT here — a focused QComboBox / QPushButton consumes Space
    // (opens its popup / clicks) before keyPressEvent ever runs, so it goes
    // through the app-wide eventFilter below (previews the key like Thetis's
    // KeyPreview) instead.  F-keys stay here: widgets don't consume F1..F12,
    // so they propagate up regardless of focus.
    void keyPressEvent(QKeyEvent *event) override;

    // App-wide key preview.  Installed on qApp so space-bar PTT is seen
    // BEFORE the focused control (combo/button) can swallow it — Press routes
    // to stream.requestMox(true), release to requestMox(false).  Suppressed
    // while typing (QLineEdit/QSpinBox/…), while a modal dialog or a combo
    // popup is open, and when space-bar PTT is disabled; auto-repeat ignored.
    // Arrow keys (when not typing / not on the VFO LED) nudge the focused
    // VFO: Left/Right ±1 kHz, Up/Down ±10 Hz.
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    // Crash-guard tightening: cleared to true the moment ANY QML panel
    // renders its first frame (see makeQuick).  That proves the graphics /
    // RHI / scene-graph path built + rendered OK, so the graphics
    // safe-mode ladder's "startup pending" sentinel is dropped early — a
    // crash AFTER first paint (e.g. a DSP/network fault) is then not
    // mis-attributed to graphics.  One-shot guard.
    bool gfxSentinelCleared_ = false;
    bool docksReadyEmitted_ = false;
    bool connectInFlight_ = false;
    bool quickSourcesPending_ = true;
    QStringList dockQmlOrder_;
    // Build a QQuickWidget that hosts <qmlFile> from the Lyra QML
    // module, with the four service objects set as context properties
    // BEFORE the source loads.
    QQuickWidget *makeQuick(const QString &qmlFile);
    bool nudgeFocusedVfoHz(int deltaHz);
    // setSource + min-height / collapse wiring.  Must NOT run inside the
    // MainWindow ctor: QQuickWidget::setSource on the software scene-graph
    // can block forever before the native window exists (Intel UHD hang,
    // log stops at "building docks").  Called after the first showEvent.
    void finishQuickSource(QQuickWidget *qw, const QString &qmlFile);
    void loadDeferredQuickSources();
    // #201 — grab the panadapter+waterfall to a PNG in the active session
    // folder (driven by RecorderEngine::snapshotDue while recording).
    void captureRecorderSnapshot();
    void saveRecorderSnapshotImage(const QImage &img);
    // Wrap a QML panel in a movable/floatable/closable QDockWidget,
    // register it in docks_, and dock it into <area>.  <topic> drives
    // the title-bar "?" badge (Help guide / Settings).
    // resizable: add a bottom-right QSizeGrip (visible while floating) so the
    // panel is easy to grab + resize without hunting the thin window border.
    QDockWidget *addQuickDock(const QString &objectName,
                              const QString &title,
                              const QString &qmlFile,
                              const QString &topic,
                              Qt::DockWidgetArea area,
                              bool resizable = false);
    // Same as addQuickDock but hosts a plain QtWidgets widget (e.g. the
    // solar PROP strip) instead of a QML surface.
    QDockWidget *addWidgetDock(const QString &objectName,
                               const QString &title,
                               QWidget *content,
                               const QString &topic,
                               Qt::DockWidgetArea area);
    // Build a custom dock title bar: title (far left), "?" + float +
    // close (far right).  Replaces the default title bar so the help
    // badge lives in the title row, outside the panel content.
    QWidget *makeDockTitleBar(QDockWidget *dock, const QString &title,
                              const QString &topic);

    void buildDocks();
    void buildMenus();
    void buildToolbar();
    // Header Start/Stop: connect to the saved radio (or scan + auto-open
    // the first found) when stopped; close the stream when running.
    void onStartStop();
    // True if either wire path (Protocol 1 stream or Protocol 2 bridge)
    // has a radio running.
    bool radioRunning() const;
    // Broadcast-scan and open the first radio reported; resets the
    // connecting state (no longer sits on "Scanning…") if none found.
    void scanAndOpenFirst();
    void updateConnState();   // reflect stream running state into the UI
    void updateTciStatus();   // header TCI connected/client-count indicator
    void tickClocks();        // 1 Hz: refresh the header local + UTC clocks
    void showClockMenu(const QPoint &global);   // right-click clocks → drift check
    // GitHub update notification.  manual=true (Help → Check for Updates)
    // always reports a result; manual=false (startup) is quiet unless an
    // unseen, non-skipped newer release exists (then a once-per-version
    // modal + a persistent toolbar indicator).
    void checkForUpdates(bool manual);
    void onUpdateAvailable(const QString &tag, const QString &url,
                           const QString &body);
    void onNoUpdate();
    void onUpdateCheckFailed(const QString &reason);
    void applyPanelLock(bool locked);
    void refuseLayoutWrite();          // LYRA_TEST_SIZE run: say no, out loud
    // The session layout is stored per DISPLAY SETUP (see layoutSlotKey() in
    // mainwindow.cpp): each monitor configuration keeps its own geometry, dock
    // arrangement, panadapter split and undo history, so a session on a smaller
    // screen can never overwrite the layout built for a bigger one.
    void saveLayout();                 // session auto-save (on close)
    void restoreLayout();              // session auto-restore (on launch)
    void fitWindowToScreen();          // clamp a restored window onto its screen
    void dumpDockMinimums();           // LYRA_DUMP_MINS=1 → lyra_min_sizes.txt
    void flushLayoutToSettings();      // persist live geometry+dock state now
                                       // (so export/snapshot reflect the screen)
    // Operator-driven layout management (View menu), mirroring old Lyra:
    void saveUserLayout();             // snapshot current as "my default"
    void restoreUserLayout();          // jump back to the saved default
    void applyDefaultLayout();         // factory arrangement (built-in)
    // Four operator-designed, named layout slots (+ the Lyra factory default
    // = 5 recallable arrangements).  Save snapshots the current dock state
    // into slot 1-4 under a chosen name; recall restores it.  Persisted under
    // QSettings "layouts/<slot>/{name,geometry,windowState,panadapterSplit}".
    void saveNamedLayout(int slot);
    void recallNamedLayout(int slot);
    // Live recall (window already shown): restoreState only. Applying
    // saveGeometry() on a visible QMainWindow is what exploded named
    // slots after factory had already stuck (GitHub #20 follow-up).
    void applyLiveDockState(const QByteArray &st, const QVariant &split,
                            const QVariantMap &dockVis = {});
    void refreshLayoutMenus();         // refresh slot labels on menu open
    // Two-converter radios only: SUB adds a second spectrum dock. Qt
    // otherwise grows the bottom control docks. Steal height from the
    // main pan instead, and optionally recall a Settings-chosen named
    // layout. SUB off restores the full pre-SUB snapshot (geometry +
    // docks + pan split) — the same restore View → Recall uses.
    void syncRx2Pan();
    void showRx2KeepingControlHeights(QDockWidget *rx2);
    void hideRx2ReturningHeight(QDockWidget *rx2);
    void capturePreSubLayout();
    bool restorePreSubLayout(QDockWidget *rx2);
    void applySubOnArrangement(QDockWidget *rx2);
    void applyDockLayout(const QByteArray &geo, const QByteArray &st,
                         const QVariant &split, bool persistSession);
    // Multi-rig: the menu-bar "Rig" dropdown — rebuilt from the rig
    // registry on open; switch = set active rig + restart-to-load.
    void rebuildRigMenu();
    void switchRig(const QString &rigId);
    void noteDeskFilters();
    void noteDeskRack();
    void noteDeskRx();
    void restoreDeskSession();
    void applyDeskProfile(const QByteArray &json);
    void pushDeskPs();
    void pushDeskPlot();
    void addRigInteractive();
    void renameActiveRig();
    QMenu *rigMenu_ = nullptr;
    // Layout undo (randol request): snapshot the dock arrangement before each
    // change so a bad drag-drop can be walked back a step or two (View →
    // Layouts → Undo layout change).  A dock move / float / dock arms a debounce
    // that coalesces one drag's several signals into a single snapshot; undo
    // restores the previous arrangement, so a mis-dropped panel goes back where
    // it came from.  The stack is PERSISTED per display setup: an operator
    // usually notices the damage the next morning, not before they close.
    void initLayoutUndo();             // wire signals + baseline (after restore)
    void onLayoutMaybeChanged();       // a dock moved/floated → arm the debounce
    void commitLayoutSnapshot();       // debounce fired → push the pre-change state
    void undoLayoutChange();           // pop + restore one step
    void refreshLayoutUndoAction();    // enable/relabel the menu action
    void loadLayoutUndoStack();        // this setup's history, from QSettings
    void saveLayoutUndoStack();        // persist it
    // Export/import the full settings profile (layout + all prefs) to a
    // portable .lyra file — backup, transfer to another machine, or
    // instant recovery after layout tinkering.  Machine-specific keys
    // (graphics backend) are deliberately NOT carried.
    void exportSettings();
    void importSettings();
    void restoreBackup(const QString &path);
    void relaunch();
    QString whyNoTestCarrier() const;   // SWR sweep, power curve; empty = may transmit
    void setUpPowerCurve(PowerCurveBox *box);
    std::vector<double> driveWattsNow() const;
    void setUpDriveWatts();
    void ensureSettingsDialog();   // construct settingsDlg_ if needed (lazy tabs; no startup warmup)
    void openSettings();
    void showQrvPanel();
    void saveReplay();        // last two minutes of receive audio -> a recording
    void updateReplayChips(); // greyed out while stopped or switched off
    void togglePanel(const QString &name);   // same as its top-row button
    void tuneQrvSpot(qint64 hz, const QString &mode);
    // Per-panel "?" badge targets (driven by the Help bridge).
    void showHelp(const QString &topic);        // open the User Guide at topic
    void openSettingsTopic(const QString &topic);// Settings tab, or guide fallback
    // Right-click → guide-section help for header toggle chips with no dock.
    void attachChipHelp(class QToolButton *chip, const QString &topic);

    // Collapsible-panel docks (EqPanel/SpeechPanel etc.): when the QML root's
    // `collapsed` property toggles, shrink the host dock to the title strip
    // (and release it on expand) so a collapsed panel isn't a strip floating
    // in a full-size dock.  SizeRootObjectToView ignores the QML
    // implicitHeight, so the dock size has to be driven from C++.
private slots:
    void syncCollapsibleDock();
private:
    // TX-0c-pa-debug — refresh the HL2 telemetry strip on the right
    // side of the status bar (T / V / PA current).  Driven by
    // HL2Stream::statsChanged (~5 Hz).  PA current goes red+bold when
    // ≥50 mA (the operator-visible "RF on the air" indicator for the
    // first-RF bench and beyond).
    void refreshHl2TelemetryStrip();

    QObject *discovery_  = nullptr;
    QObject *stream_     = nullptr;
    // Protocol 2 (Saturn / ANAN G2) RX bridge — the P2 counterpart of
    // the HL2 wire path; mutually exclusive with it (see P2RxBridge.h).
    lyra::wire::P2RxBridge *p2Bridge_ = nullptr;
    lyra::hardware::ActiveFrontEndModel *frontEnd_ = nullptr;
    // Session recorder (#201): engine + the always-visible status-bar "● REC"
    // chip (shown only while recording; click-to-stop).
    lyra::recorder::RecorderEngine *recorder_ = nullptr;
    PlayerDialog *playerDlg_ = nullptr;                       // recording player
    void openPlayer(const QString &dir);
    KiwiDialog *kiwiDlg_ = nullptr;                           // web receiver
    void openKiwi(const lyra::WebReceiver &r);
    void openWebPage(const lyra::WebReceiver &r);
    lyra::kiwi::Tune webTune() const;
    lyra::recorder::SessionConverter *converter_ = nullptr;   // #201 offline MP4
    QToolButton                    *recChip_  = nullptr;
    QAction                        *replayAct_     = nullptr;  // Replay chip
    QAction                        *replaySaveAct_ = nullptr;  // Save 2 min chip
    QAction                        *replayStopAct_ = nullptr;  // shown while it plays
    bool                            replayRunning_ = false;    // a radio is running
    QObject *wdsp_       = nullptr;
    QObject *wdspEngine_ = nullptr;
    Prefs   *prefs_      = nullptr;
    TunerMemory *tuner_  = nullptr;   // manual-ATU memory (Tuner panel)
    lyra::wx::WxService *wx_ = nullptr;
    lyra::qrv::QrvClient *qrv_ = nullptr;
    lyra::solar::SolarService *solar_ = nullptr;   // HamQSL solar/propagation
    NcdxfFollow         *ncdxfFollow_ = nullptr;   // NCDXF beacon auto-follow
    WxIndicator         *wxIndicator_ = nullptr;   // header alert badges
    QSystemTrayIcon     *tray_ = nullptr;          // lazy, for wx toasts
    // TX-0c-pa-debug — HL2 telemetry strip on the right of the status
    // bar.  Permanent widget (never displaced by transient
    // showMessage); renders "HL2: T 24.7°C  V 12.3 V  PA 0.00 A" from
    // the existing TX-0a Q_PROPERTYs.  PA current ≥50 mA → bold red
    // (operator-visible RF indicator + B-pa bench observable + the
    // §15.20 kill-test PA-bias-drop signal).
    QLabel              *hl2TelemLabel_ = nullptr;

    QHash<QString, QDockWidget *> docks_;
    QAction                    *lockAction_ = nullptr;
    bool                        panelsLocked_ = false;   // gates event() separator block
    bool                        spaceConsumedPress_ = false; // space-PTT: swallow paired release/repeats
    QAction                    *layoutRecallActs_[4]{};   // named-layout recall slots
    QAction                    *layoutSaveActs_[4]{};      // named-layout save slots
    QString                     layoutSource_;   // which layout this session came up in
    // Layout-undo state (persisted per display setup; see initLayoutUndo).
    QAction                    *layoutUndoAct_ = nullptr;   // View → Layouts → Undo
    QList<QByteArray>           layoutUndoStack_;            // pre-change states, newest last
    QByteArray                  layoutCurrent_;              // last settled arrangement
    QTimer                     *layoutSnapTimer_ = nullptr;  // debounce dock-change bursts
    bool                        layoutRestoring_ = false;    // guard our own restoreState
    // Recalling factory (or a first launch) must not persist Qt saveState()
    // as the session: that blob is a photograph and often corrupts on the
    // next start (GitHub #20, laptop DPI / undock).  Rebuild factory until
    // the operator actually moves a dock.
    bool                        layoutUseFactory_ = false;
    void setLayoutUseFactory(bool on);
    QAction                    *startStopAction_ = nullptr;   // header Start/Stop
    QToolButton                *startStopBtn_ = nullptr;      // its backing button (green/red)
    bool                        deskMenuShown_ = false;       // Rig menu rebuilt on role change
    bool                        deskCwLatched_ = false;        // host is holding a desk CW edge
    QLabel                     *connStatus_ = nullptr;        // header conn status
    QLabel                     *tciStatus_  = nullptr;        // header TCI client indicator
    QLabel                     *spottedBadge_ = nullptr;      // "you've been spotted" header badge
    QTimer                     *spottedClearTimer_ = nullptr; // auto-clears the badge
    QLabel                     *clockLocal_ = nullptr;        // header local clock
    QLabel                     *clockUtc_   = nullptr;        // header UTC/Zulu clock
    QTimer                     *clockTimer_ = nullptr;        // 1 Hz clock tick
    UpdateChecker              *updateChecker_ = nullptr;     // GitHub release check
    QAction                    *updateAction_ = nullptr;      // toolbar "update available"
    QString                     pendingUpdateUrl_;            // release page to open
    bool                        updateCheckManual_ = false;   // manual vs startup check
    QMetaObject::Connection     scanConn_;                    // one-shot scan→open
    QMetaObject::Connection     scanDoneConn_;                // one-shot scan-finished (no-radio reset)
    QMetaObject::Connection     probeConn_;                   // one-shot probe→open/scan-fallback
    QTimer                     *connWatchdog_ = nullptr;      // per-attempt "radio never answered" timer
    enum class RadioHealth { Ok = 0, Warn = 1, Lost = 2 };
    QTimer                     *radioWatch_ = nullptr;        // 1 Hz radio-lost monitor
    RadioHealth                 radioHealth_ = RadioHealth::Ok;
    bool                        radioWatchArmed_ = false;     // baseline count taken
    quint64                     radioWatchLast_ = 0;          // last packet count seen
    int                         radioSilentTicks_ = 0;        // 1 s ticks with no new packets
    int                         radioHealthSent_ = -1;        // last value pushed to CAT/desk
    // Drives drag-to-dock for the custom title bars (see makeDockTitleBar);
    // restores tear-out / move / snap-to-edge re-dock / tabify that the
    // replaced title bar removed.  Installed as each title bar's event filter.
    DockDragController         *dragController_ = nullptr;

    // ── Optional grouped panel racks (Settings → Visuals → Panel layout) ─────
    // Instead of each DSP / Options tool panel floating individually from its
    // own header chip, the operator can opt (per set) to house the whole set in
    // one saved "rack" window with an internal show/hide toggle per module.
    // The mode is read at startup from Prefs (dspPanelsGrouped /
    // optionsPanelsGrouped); switching it takes effect on the next launch.
    // Closing a rack HIDES it (its members go with it — nothing spills onto the
    // screen); the rack chip re-summons it.  Individual mode is byte-identical
    // to the classic chip-per-panel behaviour.
    ChipMenu    *audioMenu_        = nullptr;   // null while DSP is grouped
    ChipMenu    *toolsMenu_        = nullptr;
    PanelRack   *dspRack_          = nullptr;
    PanelRack   *optionsRack_      = nullptr;
    QToolButton *dspRackChip_      = nullptr;   // header chip toggling the DSP rack
    QToolButton *optionsRackChip_  = nullptr;   // header chip toggling the Options rack

    // Build a rack from a member objectName list; reparent those docks into it,
    // wire its close→hide + a header chip.  Returns the rack (owned by `this`).
    PanelRack *buildRack(const QString &objName, const QString &title,
                         const QStringList &members);

    SettingsDialog             *settingsDlg_ = nullptr;
    Help                       *help_    = nullptr;   // QML→C++ help bridge
    HelpHint                   *helpHint_ = nullptr;  // parked hover-help card feed
    HelpCard                   *helpCard_ = nullptr;
    HelpDialog                 *helpDlg_ = nullptr;   // in-app User Guide
    LogDialog                  *logDlg_  = nullptr;   // in-app diagnostic log
    Bands                      *bands_   = nullptr;   // amateur band table (QML)
    BandPlan                   *bandPlan_ = nullptr;  // band-plan overlay data (QML)
    StatusBus                  *statusBus_ = nullptr; // transient status messages (QML+C++)
    int                         lastBandState_ = -1;  // -1 unknown / 0 out-of-band / 1 in-band
    TimeSync                   *timeSync_ = nullptr;  // NTP clock-drift check
    DriveWatts                 *driveWatts_ = nullptr; // Drive / Tune sliders in watts (optional)
    AgcMemory                  *agcMemory_ = nullptr; // AGC per band + mode (optional)
    BandMemory                 *bandMemory_ = nullptr;// per-band mode/dB-range memory
    GenSlots                   *gen_ = nullptr;       // GEN1/2/3 general-coverage slots
    XvtrSlots                  *xvtr_ = nullptr;      // Band-dock transverter slots
    TimeStations               *time_ = nullptr;      // HF time-station TIME cycle
    MemoryStore                *memory_ = nullptr;    // frequency memory bank
    EibiStore                  *eibi_  = nullptr;     // EiBi shortwave overlay
    SpotStore                  *spots_ = nullptr;     // DX-cluster spots (TCI)
    SpotHoleFeeder             *spotHole_ = nullptr;  // SpotHole REST spot source
    DxClusterFeeder            *dxCluster_ = nullptr; // DX-cluster telnet spot source
    TciServer                  *tci_   = nullptr;     // TCI server (logger/cluster)
    lyra::midi::MidiController *midi_  = nullptr;     // MIDI control surface
    lyra::keys::KeyShortcuts   *keys_  = nullptr;     // operator's own keys
    DeskLink                   *desk_  = nullptr;     // Lyra-to-Lyra control link
    bool                        deskUndoFilters_ = false;
    bool                        deskUndoTuneDrive_ = false;
    int                         deskUndoTuneMode_ = 0;
    int                         deskUndoTunePct_ = 25;
    int                         deskUndoFixedTune_ = 25;
    bool                        deskUndoRack_ = false;
    bool                        deskUndoRx_ = false;
    QString                     deskUndoAgc_;
    bool                        deskUndoNr_ = false;
    int                         deskUndoNrMode_ = 3;
    bool                        deskUndoAepf_ = true;
    int                         deskUndoNpe_ = 0;
    bool                        deskUndoNnr_ = false;
    int                         deskUndoNnrModel_ = 0;
    double                      deskUndoNnrMask_ = -40.0;
    bool                        deskUndoNb_ = false;
    double                      deskUndoNbSt_ = 0.5;
    bool                        deskUndoAnf_ = false;
    bool                        deskUndoLms_ = false;
    double                      deskUndoLmsSt_ = 0.5;
    bool                        deskUndoApf_ = false;
    double                      deskUndoApfDb_ = 6.0;
    bool                        deskUndoSq_ = false;
    double                      deskUndoSqTh_ = 0.2;
    bool                        deskUndoRitOn_ = false;
    int                         deskUndoCw_ = 600;
    int                         deskUndoRxBw_ = 0;
    int                         deskUndoTxBw_ = 0;
    int                         deskUndoRxLo_ = 0;
    int                         deskUndoTxLo_ = 0;
    bool                        deskUndoLevelerOn_ = false;
    double                      deskUndoLevelerMax_ = 15.0;
    int                         deskUndoLevelerDecay_ = 100;
    QString                     deskUndoEq_;
    QString                     deskUndoSpeech_;
    QString                     deskUndoComb_;
    QString                     deskUndoPlate_;
    qint64                      deskPsMs_ = 0;
    qint64                      deskPlotMs_ = 0;
    lyra::cat::SerialPtt       *serialPtt_ = nullptr; // serial PTT input (WSJT-X/VarAC keys Lyra)
    lyra::cat::SerialCwKey     *serialCwKey_ = nullptr; // #171 serial CW key input
    QList<lyra::cat::CatServer *> catServers_;        // Kenwood CAT serial servers (cat1..catN)
    MeterModel                 *meter_ = nullptr;     // RX S-meter (Horizon Arc / Plasma Bar)
    EqModel                    *eqModel_ = nullptr;   // #50 TX parametric EQ (EqPanel.qml)
    EqModel                    *rxEqModel_ = nullptr; // #59 RX parametric EQ (RxEqPanel.qml)
    CwMacroModel               *cwMacros_ = nullptr;  // #176 CW macro bank (CwConsolePanel.qml + F-keys)
    lyra::tx::ClipBank         *clipBank_ = nullptr;  // #89 voice-keyer clip bank (Clips ctx prop)
    lyra::tx::VoiceKeyer       *voiceKeyer_ = nullptr;// #89 voice keyer controller (VoiceKeyerPanel.qml + F-keys)
    SpeechModel                *speechModel_ = nullptr; // #88 speech rack (SpeechPanel.qml)
    CombinatorModel            *combinatorModel_ = nullptr; // #51 combinator (CombinatorPanel.qml)
    PlateModel                 *plateModel_ = nullptr;     // #52 plate reverb (PlatePanel.qml)
    lyra::profile::ProfileManager *profiles_ = nullptr; // TX/RX profile engine (Settings→Profiles)
    lyra::profile::CompanionLauncher *companion_ = nullptr; // #193 launch digital app on profile pick
    ProfileUi                  *profileUi_ = nullptr;  // native Save-Profile dialog (front panel)
    int                         driftSeverity_ = 0;   // 0 unknown/ok .. 2 warn .. 3 bad
    UsbBcd                     *usbBcd_  = nullptr;   // USB-BCD amp band output
};

} // namespace lyra::ui
