// First start of a side-by-side test copy (own LYRA_APP_NAME): bring over the
// normal Lyra's settings and small files, once. Only reads the normal ones.
#pragma once
#include <QString>
class QSettings;

namespace lyra::testcopy {

struct Paths {
    QString normalData;      // normal Lyra's app-data folder
    QString testData;        // the test copy's app-data folder
    QString normalProfiles;  // captured noise profiles
    QString testProfiles;
};

// Returns how many settings were copied; -1 when nothing was done because the
// test copy already has settings or the normal Lyra has none.
int importSettings(QSettings &normal, QSettings &test, const Paths &p);

// Call right after the application name is set. Does nothing in normal Lyra.
void runOnFirstStart();

}  // namespace lyra::testcopy
