// Top-row chip menus: ticks, availability, lit count.  No radio.
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDockWidget>
#include <QMainWindow>
#include <QMenu>
#include <QSettings>
#include <QTemporaryDir>
#include <QToolBar>
#include <QToolButton>
#include <QMouseEvent>
#include <cstdio>
#include "chipmenu.h"
using lyra::ui::ChipMenu;
static int g_fail = 0;
#define CHECK(x) do { const bool ok = (x); std::printf("%s %s\n", ok ? "ok   " : "FAIL ", #x); if (!ok) ++g_fail; } while (0)
static QToolButton *line(ChipMenu &m, const QString &t) {
    for (auto *b : m.menu()->findChildren<QToolButton *>()) if (b->text() == t) return b;
    return nullptr;
}
int main(int argc, char **argv) {
    // Windowless only when told where that plugin is: without it Qt stops on
    // a message box.
    if (qEnvironmentVariableIsSet("QT_QPA_PLATFORM_PLUGIN_PATH"))
        qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QTemporaryDir td; QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, td.path());
    app.setOrganizationName("t"); app.setApplicationName("t");
    for (int pass = 0; pass < 2; ++pass) {
        QMainWindow w; w.resize(900, 300);
        auto *tb = w.addToolBar("Main");
        auto *dock = new QDockWidget("Tuner", &w); w.addDockWidget(Qt::BottomDockWidgetArea, dock); dock->hide();
        ChipMenu m("tools", "Tools", QString(), tb);
        auto *tuner = new QToolButton(tb); tuner->setDefaultAction(dock->toggleViewAction()); m.add("tuner", tuner);
        auto *cw = new QToolButton(tb); cw->setText("CW"); cw->setCheckable(true); m.add("cw", cw);
        auto *scope = new QToolButton(tb); scope->setText("Scope"); scope->setCheckable(true); m.add("scope", scope, false);
        w.show(); app.processEvents();
        if (pass == 1) {                                    // the ticks came back
            CHECK(!m.onRow("cw") && m.onRow("scope") && m.onRow("tuner"));
            CHECK(!cw->isVisible() && scope->isVisible() && tuner->isVisible());
            break;
        }
        CHECK(tuner->isVisible() && cw->isVisible() && !scope->isVisible());
        CHECK(m.button()->text() == QString::fromUtf8("Tools ▾") && !m.button()->isChecked());
        CHECK(line(m, "Tuner") && line(m, "CW") && line(m, "Scope"));
        line(m, "Tuner")->click(); app.processEvents();     // menu opens the real panel
        CHECK(dock->isVisible() && tuner->isChecked() && line(m, "Tuner")->isChecked());
        CHECK(!m.button()->isChecked());                    // it is on the row: no count
        m.setOnRow("tuner", false); app.processEvents();
        CHECK(!tuner->isVisible() && dock->isVisible());    // off the row, panel stays open
        CHECK(m.button()->text() == QString::fromUtf8("Tools (1) ▾") && m.button()->isChecked());
        dock->close(); app.processEvents();                 // closed by its own X
        CHECK(!line(m, "Tuner")->isChecked() && !m.button()->isChecked());
        line(m, "Tuner")->click(); app.processEvents(); CHECK(dock->isVisible());
        line(m, "Tuner")->click(); app.processEvents(); CHECK(!dock->isVisible());
        cw->setChecked(true); m.setAvailable("cw", false); app.processEvents();
        CHECK(!cw->isVisible() && !m.button()->isChecked() && !m.available("cw"));
        m.setOnRow("cw", false); m.setAvailable("cw", true); app.processEvents();
        CHECK(!cw->isVisible() && m.available("cw") && m.button()->isChecked());
        auto ticks = m.menu()->findChildren<QCheckBox *>(); CHECK(ticks.size() == 3);
        ticks[2]->click(); app.processEvents(); CHECK(m.onRow("scope") && scope->isVisible());
        ticks[0]->click(); app.processEvents(); CHECK(m.onRow("tuner") && tuner->isVisible());
        CHECK(m.button()->focusPolicy() == Qt::NoFocus && cw->focusPolicy() == Qt::NoFocus);
        m.menu()->popup(QPoint(0, 0)); app.processEvents(); m.menu()->close(); app.processEvents();
        CHECK(m.button()->isChecked());                     // CW still open, not on the row
        CHECK(!m.available("nothing"));
        {   // a chip set silently, as Freq Cal and QRV are
            const QSignalBlocker q(cw); cw->setChecked(false);
        }
        m.refresh(); CHECK(!m.button()->isChecked() && !line(m, "CW")->isChecked());
        for (int i = 0; i < 40; ++i) { line(m, "Tuner")->click(); app.processEvents(); }
        CHECK(!dock->isVisible() && !tuner->isChecked());
    }
    {   // the way it is used: menu open, tick with the mouse, then click the name
        QSettings().clear();
        QMainWindow w; w.resize(900, 300); auto *tb = w.addToolBar("Main");
        ChipMenu m("tools", "Tools", QString(), tb);
        auto *d1 = new QDockWidget("CW", &w); w.addDockWidget(Qt::BottomDockWidgetArea, d1); d1->setFloating(true); d1->hide();
        auto *a = new QToolButton(tb); a->setDefaultAction(d1->toggleViewAction()); m.add("a", a);
        auto *d2 = new QDockWidget("Cal", &w); w.addDockWidget(Qt::BottomDockWidgetArea, d2); d2->setFloating(true); d2->hide();
        auto *b = new QToolButton(tb); b->setText("Cal"); b->setCheckable(true); m.add("b", b);
        QObject::connect(b, &QToolButton::toggled, d2, [d2](bool on) { on ? d2->show() : d2->hide(); });
        // Wired as Freq Cal and QRV are: set silently, menu told afterwards.
        QObject::connect(d2, &QDockWidget::visibilityChanged, b, [b](bool vis) { const QSignalBlocker q(b); b->setChecked(vis); });
        QObject::connect(d2, &QDockWidget::visibilityChanged, &m, &ChipMenu::refresh, Qt::QueuedConnection);
        w.show(); app.processEvents();
        auto hit = [&](QWidget *x) { const QPoint c = x->rect().center();
            const QPoint at = qobject_cast<QCheckBox *>(x) ? QPoint(8, c.y()) : c; const QPointF g = x->mapToGlobal(at);
            QMouseEvent dn(QEvent::MouseButtonPress, at, g, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            QMouseEvent up(QEvent::MouseButtonRelease, at, g, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
            app.sendEvent(x, &dn); app.sendEvent(x, &up); app.processEvents(); };
        auto ticks = m.menu()->findChildren<QCheckBox *>();
        struct P { const char *n; QToolButton *chip; QDockWidget *d; int i; };
        for (const P &p : {P{"CW", a, d1, 0}, P{"Cal", b, d2, 1}}) {
            std::printf("--- %s\n", p.n);
            m.menu()->popup(QPoint(0, 0)); app.processEvents();
            hit(ticks[p.i]);
            CHECK(!p.chip->isVisible()); std::printf("      chip enabled %d, name enabled %d\n", p.chip->isEnabled(), line(m, p.n)->isEnabled());
            hit(line(m, p.n)); CHECK(p.d->isVisible());           // same menu, straight after
            m.menu()->popup(QPoint(0, 0)); app.processEvents();
            hit(line(m, p.n)); CHECK(!p.d->isVisible());
            m.menu()->popup(QPoint(0, 0)); app.processEvents();
            hit(line(m, p.n)); CHECK(p.d->isVisible());           // opened again later
            p.d->close(); app.processEvents(); CHECK(!line(m, p.n)->isChecked());
            m.menu()->close();
            const QString k = p.i ? "b" : "a";                    // what a shortcut calls
            m.press(k); app.processEvents(); CHECK(p.d->isVisible());
            m.press(k); app.processEvents(); CHECK(!p.d->isVisible());
            m.setOnRow(k, true); app.processEvents(); CHECK(p.chip->isVisible() && p.chip->isEnabled());
            hit(p.chip); CHECK(p.d->isVisible()); hit(p.chip); CHECK(!p.d->isVisible());
            m.setAvailable(k, false); m.press(k); app.processEvents(); CHECK(!p.d->isVisible());
        }
    }
    if (argc > 1) {     // a picture of the row and the open menu
        const QString qss = "QToolButton{border:1px solid #3a4750;border-radius:4px;padding:2px 9px;margin:0 2px;color:#cfd8dc;background:#1c252b;}QToolButton:checked{background:#2e7d9a;border-color:#7fd6ef;color:#ffffff;font-weight:600;}";
        QSettings().clear(); app.setStyle("Fusion"); app.setStyleSheet("QWidget{background:#12181c;color:#cfd8dc;}");
        QMainWindow w; w.resize(1000, 60); auto *tb = w.addToolBar("Main"); ChipMenu m("tools", "Tools", qss, tb);
        for (const char *n : {"Tuner", "CW", "CW Dec", "Voice Keyer", "Freq Cal", "Amp View", "DIV", "QRV"}) {
            auto *b = new QToolButton(tb); b->setText(n); b->setCheckable(true); b->setStyleSheet(qss);
            const QString k = QString(n); m.add(k, b, !(k.startsWith("CW") || k.startsWith("V") || k.startsWith("F")));
            if (k == "CW") b->setChecked(true); }
        w.show(); app.processEvents(); w.grab().save(QString(argv[1]) + "_row.png");
        m.menu()->popup(QPoint(0, 0)); app.processEvents(); m.menu()->grab().save(QString(argv[1]) + "_menu.png"); m.menu()->close();
    }
    std::printf(g_fail ? "test_chipmenu: %d FAILURE(S)\n" : "test_chipmenu: ALL PASS\n", g_fail);
    return g_fail ? 1 : 0;
}
