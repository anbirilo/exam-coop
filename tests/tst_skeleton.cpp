#include <QtTest>

#include "gamecore.h"

// Smoke-тест каркаса: библиотека gamecore собирается как динамическая
// и её экспортируемая функция видна извне (проверка линковки).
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
