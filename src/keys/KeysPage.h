// Lyra — Settings → Keyboard page.

#pragma once

#include "keys/KeyShortcuts.h"

#include <QLineEdit>
#include <QWidget>

#include <functional>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QPushButton;
class QTableWidget;

namespace lyra::keys {

// Shows the key that was pressed in it.
class KeyBox : public QLineEdit {
    Q_OBJECT
public:
    explicit KeyBox(QWidget *parent = nullptr);
    QKeyCombination key() const { return key_; }
    void setKey(QKeyCombination k);
signals:
    void keyPressed(QKeyCombination k);
protected:
    bool event(QEvent *e) override;
private:
    QKeyCombination key_{Qt::Key_unknown};
};

class KeysPage : public QWidget {
    Q_OBJECT
public:
    KeysPage(KeyShortcuts *k, std::function<bool()> spaceIsPtt,
             QWidget *parent = nullptr);

private:
    void refreshTable(int select = -1);
    void syncForm();
    void showNote();
    bool readForm(int replacing, Shortcut *out);

    KeyShortcuts   *k_;
    std::function<bool()> spaceIsPtt_;
    QCheckBox      *enable_;
    QTableWidget   *table_;
    KeyBox         *key_;
    QLabel         *note_;
    QComboBox      *action_;
    QLabel         *argLabel_;
    QLineEdit      *arg_;
    QLabel         *dirLabel_;
    QComboBox      *dir_;
    QLabel         *valueLabel_;
    QDoubleSpinBox *value_;
    QPushButton    *update_;
    QPushButton    *remove_;
};

} // namespace lyra::keys
