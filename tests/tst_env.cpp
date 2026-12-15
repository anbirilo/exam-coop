#include <QtTest>

#include "env.h"

// Тесты чтения переменных окружения (Промпт 6, п.4)
class tst_env : public QObject {
    Q_OBJECT

private slots:
    void returnsValueWhenSet();
    void returnsDefaultWhenUnset();
    void cleanup();

private:
    static const char* testVar() { return "GAME_TEST_ENV_OR"; }
};

void tst_env::returnsValueWhenSet()
{
    qputenv(testVar(), QByteArrayLiteral("custom-value"));
    QCOMPARE(envOr(testVar(), QStringLiteral("fallback")), QStringLiteral("custom-value"));
    qunsetenv(testVar());
}

void tst_env::returnsDefaultWhenUnset()
{
    qunsetenv(testVar());
    QCOMPARE(envOr(testVar(), QStringLiteral("fallback")), QStringLiteral("fallback"));
}

void tst_env::cleanup()
{
    // Не оставляем переменную между тестами
    qunsetenv(testVar());
}

QTEST_MAIN(tst_env)
#include "tst_env.moc"
