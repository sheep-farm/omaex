#include "backend.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QProcess>
#include <QRect>
#include <QSettings>
#include <QTextStream>

namespace {
const auto windowGeometrySetting = QStringLiteral("window/geometry");
}

Backend::Backend(QObject *parent) : QObject(parent) {
    QDir().mkpath(shortcutsDir());

    reloadShortcutNames();
    watchShortcuts();
    connect(&m_shortcutsWatcher, &QFileSystemWatcher::directoryChanged, this, [this]() {
        reloadShortcutNames();
        watchShortcuts();
    });

    loadOmarchyTheme();
    watchOmarchyTheme();
    connect(&m_themeWatcher, &QFileSystemWatcher::fileChanged, this, [this]() {
        loadOmarchyTheme();
        watchOmarchyTheme();
    });
    connect(&m_themeWatcher, &QFileSystemWatcher::directoryChanged, this, [this]() {
        loadOmarchyTheme();
        watchOmarchyTheme();
    });
}

void Backend::setCommand(const QString &command) {
    if (m_command == command)
        return;
    m_command = command;
    emit commandChanged();
}

// Shortcuts live as executable shell scripts in ~/.config/omaex/shortcuts/.
// Typing "@name" (optionally followed by arguments) runs
// ~/.config/omaex/shortcuts/name.sh with those arguments, so frequent
// commands can be given a short, memorable alias instead of being typed
// out in full every time.
QString Backend::shortcutsDir() {
    return QDir::homePath() + QStringLiteral("/.config/omaex/shortcuts");
}

void Backend::reloadShortcutNames() {
    const QDir dir(shortcutsDir());
    QStringList names;
    for (const QFileInfo &info : dir.entryInfoList({QStringLiteral("*.sh")}, QDir::Files, QDir::Name))
        names << info.completeBaseName();

    if (names == m_shortcutNames)
        return;

    m_shortcutNames = names;
    emit shortcutNamesChanged();
}

void Backend::watchShortcuts() {
    const QStringList watched = m_shortcutsWatcher.directories();
    if (!watched.isEmpty())
        m_shortcutsWatcher.removePaths(watched);
    m_shortcutsWatcher.addPath(shortcutsDir());
}

void Backend::notifyError(const QString &message) {
    QProcess::startDetached(QStringLiteral("notify-send"),
                            {QStringLiteral("-u"), QStringLiteral("low"),
                             QStringLiteral("Omaex"), message});
}

void Backend::runCommand() {
    const QString command = m_command.trimmed();
    if (command.isEmpty())
        return;

    if (command.startsWith(QLatin1Char('@'))) {
        const int splitAt = command.indexOf(QLatin1Char(' '));
        const QString name = command.mid(1, splitAt < 0 ? -1 : splitAt - 1).trimmed();
        const QString arguments = splitAt < 0 ? QString() : command.mid(splitAt + 1);

        if (name.isEmpty()) {
            notifyError(QStringLiteral("No shortcut name given after @"));
        } else {
            const QString scriptPath = shortcutsDir() + QLatin1Char('/') + name + QStringLiteral(".sh");
            if (!QFile::exists(scriptPath)) {
                notifyError(QStringLiteral("Shortcut not found: %1").arg(scriptPath));
            } else {
                const QString quotedPath = QStringLiteral("'%1'")
                    .arg(QString(scriptPath).replace(QLatin1Char('\''), QStringLiteral("'\\''")));
                const QString shellCommand = QStringLiteral("sh %1 %2").arg(quotedPath, arguments);
                QProcess::startDetached(QStringLiteral("/bin/sh"), {QStringLiteral("-c"), shellCommand});
            }
        }
    } else {
        QProcess::startDetached(QStringLiteral("/bin/sh"), {QStringLiteral("-c"), command});
    }

    m_command.clear();
    emit commandChanged();
}

QVariantMap Backend::windowGeometry() const {
    const QSettings settings;
    QRect geometry = settings.value(windowGeometrySetting).toRect();

    if (!geometry.isValid()) {
        geometry = QRect(
            settings.value(QStringLiteral("window/x"), 0).toInt(),
            settings.value(QStringLiteral("window/y"), 0).toInt(),
            settings.value(QStringLiteral("window/width"), 0).toInt(),
            settings.value(QStringLiteral("window/height"), 0).toInt());
    }

    QVariantMap map;
    map.insert(QStringLiteral("valid"), geometry.isValid() && geometry.width() > 0 && geometry.height() > 0);
    map.insert(QStringLiteral("x"), geometry.x());
    map.insert(QStringLiteral("y"), geometry.y());
    map.insert(QStringLiteral("width"), geometry.width());
    map.insert(QStringLiteral("height"), geometry.height());
    map.insert(QStringLiteral("maximized"),
               settings.value(QStringLiteral("window/maximized"), false).toBool());
    return map;
}

void Backend::saveWindowGeometry(int x, int y, int width, int height, bool maximized) {
    QSettings settings;
    settings.setValue(windowGeometrySetting, QRect(x, y, width, height));
    settings.setValue(QStringLiteral("window/x"), x);
    settings.setValue(QStringLiteral("window/y"), y);
    settings.setValue(QStringLiteral("window/width"), width);
    settings.setValue(QStringLiteral("window/height"), height);
    settings.setValue(QStringLiteral("window/maximized"), maximized);
}

void Backend::setDarkMode(bool darkMode) {
    if (m_darkMode == darkMode)
        return;

    m_darkMode = darkMode;
    loadOmarchyTheme();
    emit darkModeChanged();
}

void Backend::setTextScale(qreal textScale) {
    if (qFuzzyCompare(m_textScale, textScale))
        return;

    m_textScale = textScale;
    emit textScaleChanged();
}

void Backend::loadOmarchyTheme() {
    m_themeBackground = m_darkMode ? QStringLiteral("#101010") : QStringLiteral("#ffffff");
    m_themeForeground = m_darkMode ? QStringLiteral("#eeeeee") : QStringLiteral("#222324");
    m_themeAccent = m_darkMode ? QStringLiteral("#5584aa") : QStringLiteral("#2077b2");
    m_themeSelection = m_darkMode ? QStringLiteral("#186a9a") : QStringLiteral("#2077b2");

    const QString colorsPath = QDir::homePath()
        + QStringLiteral("/.local/state/omarchy/current/theme/colors.toml");
    QString themeMode;
    QFile file(colorsPath);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            const QString line = in.readLine().trimmed();
            if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
                continue;

            const int equals = line.indexOf(QLatin1Char('='));
            if (equals < 0)
                continue;

            const QString key = line.left(equals).trimmed();
            QString value = line.mid(equals + 1).trimmed();
            if (value.size() >= 2
                    && ((value.front() == QLatin1Char('"') && value.back() == QLatin1Char('"'))
                        || (value.front() == QLatin1Char('\'') && value.back() == QLatin1Char('\''))))
                value = value.mid(1, value.size() - 2);

            if (key == QStringLiteral("mode"))
                themeMode = value;
            else if (key == QStringLiteral("background"))
                m_themeBackground = value;
            else if (key == QStringLiteral("foreground"))
                m_themeForeground = value;
            else if (key == QStringLiteral("accent"))
                m_themeAccent = value;
            else if (key == QStringLiteral("selection"))
                m_themeSelection = value;
        }
    }

    bool themeModeKnown = false;
    bool themeIsDark = m_darkMode;
    if (themeMode == QStringLiteral("dark")) {
        themeIsDark = true;
        themeModeKnown = true;
    } else if (themeMode == QStringLiteral("light")) {
        themeIsDark = false;
        themeModeKnown = true;
    } else {
        const QColor background(m_themeBackground);
        if (background.isValid()) {
            const double luminance = 0.299 * background.redF()
                + 0.587 * background.greenF() + 0.114 * background.blueF();
            themeIsDark = luminance < 0.5;
            themeModeKnown = true;
        }
    }
    if (themeModeKnown && themeIsDark != m_darkMode) {
        m_darkMode = themeIsDark;
        emit darkModeChanged();
    }

    emit themeColorsChanged();
}

void Backend::watchOmarchyTheme() {
    const QStringList watched = m_themeWatcher.files() + m_themeWatcher.directories();
    if (!watched.isEmpty())
        m_themeWatcher.removePaths(watched);

    const QString currentDir = QDir::homePath()
        + QStringLiteral("/.local/state/omarchy/current");
    const QString themeDir = currentDir + QStringLiteral("/theme");
    const QString colorsPath = themeDir + QStringLiteral("/colors.toml");

    if (QDir(currentDir).exists())
        m_themeWatcher.addPath(currentDir);
    if (QDir(themeDir).exists())
        m_themeWatcher.addPath(themeDir);
    if (QFile::exists(colorsPath))
        m_themeWatcher.addPath(colorsPath);
}
