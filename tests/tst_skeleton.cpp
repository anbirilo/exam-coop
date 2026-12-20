#include <QtTest>

#include "gamecore.h"

class tst_skeleton : public QObject
{
    Q_OBJECT

private slots:
    void gamecoreVersionIsPositive();
};

void tst_skeleton::gamecoreVersionIsPositive()
{
    QVERIFY(gamecoreVersion() > 0);
}

QTEST_MAIN(tst_skeleton)
#include "tst_skeleton.moc"
