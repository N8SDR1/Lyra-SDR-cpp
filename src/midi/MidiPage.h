// Lyra — Settings → MIDI page.

#pragma once

#include "midi/MidiEngine.h"

#include <QWidget>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace lyra::midi {

class MidiController;

class MidiPage : public QWidget {
    Q_OBJECT
public:
    explicit MidiPage(MidiController *c, QWidget *parent = nullptr);

protected:
    void hideEvent(QHideEvent *e) override;   // stop learning when not visible

private:
    void refreshDevices();
    void refreshStatus();
    void refreshTable(int select = -1);
    void showMapping(const Mapping &m);
    Mapping formMapping() const;
    void syncForm();                          // show only what the action uses
    void setLearn(bool on);
    void loadFile(const QByteArray &json, const QString &fallbackName);
    void exportFile();

    MidiController *c_;
    QCheckBox      *enable_;
    QComboBox      *device_;
    QLabel         *status_;
    QTableWidget   *table_;
    QComboBox      *action_;
    QLineEdit      *label_;
    QComboBox      *type_;
    QComboBox      *channel_;
    QSpinBox       *number_;
    QLabel         *argLabel_;
    QLineEdit      *arg_;
    QLabel         *rangeLabel_;
    QWidget        *range_;
    QDoubleSpinBox *min_;
    QDoubleSpinBox *max_;
    QLabel         *wheelLabel_;
    QWidget        *wheel_;
    QComboBox      *mode_;
    QCheckBox      *fast_;
    QPushButton    *learn_;
    QPushButton    *update_;
    QPushButton    *remove_;
    QPlainTextEdit *log_;
};

} // namespace lyra::midi
