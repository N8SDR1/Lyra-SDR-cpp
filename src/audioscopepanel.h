// Lyra — Audio Scope panel: the audio as a waveform and as a spectrum.
//
// Receive audio, and your finished transmit audio while you are keyed.  It
// only looks (dsp/AudioScope.h), and only while it is on screen.
#pragma once

#include <QElapsedTimer>
#include <QString>
#include <QWidget>

#include <functional>
#include <vector>

#include "dsp/AudioScope.h"

class QComboBox;
class QMenu;
class QTimer;
class QToolButton;

namespace lyra::ui {

class AudioScopePanel : public QWidget {
    Q_OBJECT
public:
    // What the radio is doing now; asked once per picture.
    struct State {
        bool    tx      = false;    // on the air
        bool    rx2     = false;    // RX2 has the focus (SUB on)
        QString rxMode, txMode;
        int     rxLoHz = 100, rxHiHz = 3000;    // filter edges, as audio
        int     txLoHz = 100, txHiHz = 3000;
    };

    explicit AudioScopePanel(lyra::dsp::AudioScopeFeed *feed,
                             QWidget *parent = nullptr);
    ~AudioScopePanel() override;

    void setStateSource(std::function<State()> fn) { state_ = std::move(fn); }

    bool held() const { return hold_; }
    const lyra::dsp::AudioScopeAnalysis &analysis() const { return an_; }
    int  rangeDb() const { return range_; }
    bool comparing() const { return !refDb_.empty(); }
    QMenu *optionsMenu() const { return menu_; }
    // One picture's worth of work.  The timer calls it; tests may too.
    void tick();

    // A round number of Hz that fits audio up to `hiHz` with some room.
    static int spanFor(int hiHz);

signals:
    // The panel was opened (true) or closed or covered (false).
    void runningChanged(bool on);

protected:
    void showEvent(QShowEvent *e) override;
    void hideEvent(QHideEvent *e) override;
    void paintEvent(QPaintEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void contextMenuEvent(QContextMenuEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
    QSize sizeHint() const override { return {460, 330}; }

private:
    void buildMenu();
    void setHold(bool on);
    void setCompare(bool on);
    QRect viewRect() const;
    QRect waveRect() const;      // empty when not shown
    QRect specRect() const;
    void  setRange(int db);
    void paintWave(class QPainter &p, const QRect &r) const;
    void paintSpectrum(class QPainter &p, const QRect &r) const;

    lyra::dsp::AudioScopeFeed    *feed_ = nullptr;
    lyra::dsp::AudioScopeAnalysis an_;
    std::function<State()>        state_;

    QTimer      *timer_   = nullptr;
    QWidget     *bar_     = nullptr;
    QToolButton *options_ = nullptr;
    QToolButton *holdBtn_ = nullptr;
    QToolButton *cmpBtn_  = nullptr;
    QComboBox   *time_    = nullptr;
    QMenu       *menu_    = nullptr;

    // Choices, kept.
    int show_   = 0;        // 0 both, 1 waveform, 2 spectrum
    int source_ = 0;        // 0 follow the radio, 1 receive, 2 transmit
    int peakMode_ = 1;      // 0 off, 1 slow fall, 2 stays
    int smooth_ = 1;        // 0 light, 1 medium, 2 heavy
    int topDb_  = 1;        // 1 = automatic, else dBFS at the top
    int range_  = 70;       // dB from top to bottom of the spectrum
    int marks_  = 4;        // hot points named, 0 = none
    int timeMs_ = 20;

    // The picture.
    State                     now_;
    lyra::dsp::AudioScopeFeed::Source src_ = lyra::dsp::AudioScopeFeed::Rx1;
    std::vector<float>        block_, wave_, refDb_;
    double                    wavePk_ = 0.05, specTop_ = -20.0;
    double                    peakDb_ = -140.0, avgDb_ = -140.0;
    double                    shownPeak_ = -140.0, shownAvg_ = -140.0;
    bool                      live_ = false;
    bool                      hold_ = false;
    std::uint64_t             seen_ = 0;
    std::uint64_t             from_ = 0;    // audio before this is stale
    QElapsedTimer             quiet_;
    QPoint                    mouse_{-1, -1};
    QMenu                    *rangeMenu_ = nullptr;
};

}  // namespace lyra::ui
