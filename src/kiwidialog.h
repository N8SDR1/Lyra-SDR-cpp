// Lyra — Web receiver panel: listen live on a KiwiSDR that follows Lyra.
//
// A QDialog on purpose: the app-wide Space-to-talk key ignores dialogs, so
// Space on a button here cannot key the radio.
#pragma once

#include "kiwi/KiwiReceiver.h"
#include "webreceivers.h"

#include <QDialog>

#include <functional>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;
class QSlider;
class QTimer;

namespace lyra::ui {

class KiwiDialog : public QDialog {
    Q_OBJECT
public:
    explicit KiwiDialog(QWidget *parent = nullptr);

    // What Lyra is tuned to now.
    void setTuneProvider(std::function<lyra::kiwi::Tune()> fn);
    void setBrowserOpener(std::function<void(const lyra::WebReceiver &)> fn) {
        openBrowser_ = std::move(fn);
    }
    void listenTo(const lyra::WebReceiver &r);
    void tuneChanged();
    void setTransmitting(bool on) { rx_.setTransmitting(on); }

signals:
    // The radio's own audio should be quiet: the operator listens here.
    void radioQuiet(bool on);
    void speakerLevel(double rms);          // for Anti-VOX

private:
    enum Listen { Radio = 0, Remote = 1, Both = 2 };
    void refreshList();
    void connectPicked();
    void applyListen();
    void refresh();
    void setNote(const QString &text, bool bad = false);

    lyra::kiwi::KiwiReceiver rx_;
    std::function<lyra::kiwi::Tune()> tune_;
    std::function<void(const lyra::WebReceiver &)> openBrowser_;
    QVector<lyra::WebReceiver> list_;
    bool quietSent_ = false;

    QComboBox    *pick_ = nullptr;
    QPushButton  *connect_ = nullptr;
    QLabel       *station_ = nullptr, *live_ = nullptr, *note_ = nullptr;
    QRadioButton *listen_[3] = {};
    QCheckBox    *follow_ = nullptr, *muteTx_ = nullptr;
    QSlider      *volume_ = nullptr;
    QComboBox    *device_ = nullptr;
    QLineEdit    *name_ = nullptr;
    QTimer       *poll_ = nullptr;
};

}  // namespace lyra::ui
