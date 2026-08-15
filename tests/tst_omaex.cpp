#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QStandardPaths>
#include <QtTest/QtTest>

#include "../src/backend.h"

class TestOmaex : public QObject {
    Q_OBJECT

private slots:
    void commandIsClearedAfterRun();
    void emptyCommandIsIgnored();
    void geometryIsSavedAndRestored();
    void shortcutRunsMatchingScript();
    void shortcutReportsMissingScript();
    void shortcutNamesListsScripts();
};

void TestOmaex::commandIsClearedAfterRun() {
    Backend backend;
    backend.setCommand(QStringLiteral("true"));
    backend.runCommand();
    QCOMPARE(backend.command(), QString());
}

void TestOmaex::emptyCommandIsIgnored() {
    Backend backend;
    backend.setCommand(QStringLiteral("   "));
    backend.runCommand();
    QCOMPARE(backend.command(), QStringLiteral("   "));
}

void TestOmaex::geometryIsSavedAndRestored() {
    Backend backend;
    backend.saveWindowGeometry(42, 84, 520, 120, false);

    const QVariantMap geometry = backend.windowGeometry();
    QVERIFY(geometry.value(QStringLiteral("valid")).toBool());
    QCOMPARE(geometry.value(QStringLiteral("x")).toInt(), 42);
    QCOMPARE(geometry.value(QStringLiteral("y")).toInt(), 84);
    QCOMPARE(geometry.value(QStringLiteral("width")).toInt(), 520);
    QCOMPARE(geometry.value(QStringLiteral("height")).toInt(), 120);
}

void TestOmaex::shortcutRunsMatchingScript() {
    const QString shortcutsDir = QDir::homePath() + QStringLiteral("/.config/omaex/shortcuts");
    QDir().mkpath(shortcutsDir);
    const QString scriptPath = shortcutsDir + QStringLiteral("/tst_omaex_shortcut.sh");
    const QString markerPath = QDir::tempPath() + QStringLiteral("/tst_omaex_shortcut_marker.txt");
    QFile::remove(markerPath);

    QFile script(scriptPath);
    QVERIFY(script.open(QIODevice::WriteOnly | QIODevice::Text));
    script.write(QStringLiteral("#!/bin/sh\necho \"$1\" > %1\n").arg(markerPath).toUtf8());
    script.close();
    script.setPermissions(script.permissions() | QFileDevice::ExeOwner);

    Backend backend;
    backend.setCommand(QStringLiteral("@tst_omaex_shortcut world"));
    backend.runCommand();

    bool found = false;
    for (int i = 0; i < 50 && !found; ++i) {
        QTest::qWait(100);
        found = QFile::exists(markerPath);
    }
    QVERIFY(found);

    QFile marker(markerPath);
    QVERIFY(marker.open(QIODevice::ReadOnly | QIODevice::Text));
    QCOMPARE(marker.readAll().trimmed(), QByteArray("world"));

    QFile::remove(scriptPath);
    QFile::remove(markerPath);
}

void TestOmaex::shortcutReportsMissingScript() {
    Backend backend;
    backend.setCommand(QStringLiteral("@does_not_exist_shortcut"));
    backend.runCommand();
    // The command is still consumed even when the shortcut is missing.
    QCOMPARE(backend.command(), QString());
}

void TestOmaex::shortcutNamesListsScripts() {
    const QString shortcutsDir = QDir::homePath() + QStringLiteral("/.config/omaex/shortcuts");
    QDir().mkpath(shortcutsDir);
    const QString scriptPath = shortcutsDir + QStringLiteral("/tst_omaex_listed.sh");

    QFile::remove(scriptPath);
    QFile script(scriptPath);
    QVERIFY(script.open(QIODevice::WriteOnly | QIODevice::Text));
    script.write(QByteArrayLiteral("#!/bin/sh\ntrue\n"));
    script.close();

    Backend backend;
    bool found = false;
    for (int i = 0; i < 50 && !found; ++i) {
        found = backend.shortcutNames().contains(QStringLiteral("tst_omaex_listed"));
        if (!found)
            QTest::qWait(100);
    }
    QVERIFY(found);

    QFile::remove(scriptPath);
}

QTEST_GUILESS_MAIN(TestOmaex)

#include "tst_omaex.moc"
