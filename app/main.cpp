#include "config.hpp"
#include "i18n.hpp"
#include "mainwindow.hpp"

#include <QApplication>
#include <QCommandLineParser>
#include <QDebug>
#include <QDir>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QSettings>
#include <QStandardPaths>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("Aetherion");
    QCoreApplication::setApplicationName(qs(cfg::APP_ID));
    QCoreApplication::setApplicationVersion(APP_VERSION);
    QGuiApplication::setDesktopFileName(qs(cfg::APP_ID));
    QApplication::setWindowIcon(QIcon(":/aetherion-welcome.svg"));
    // The program lives on in the tray after its window closes; MainWindow quits explicitly.
    app.setQuitOnLastWindowClosed(false);

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption trayOption("tray", "Start hidden with the update notifier (used by autostart).");
    parser.addOption(trayOption);
    QCommandLineOption checkHelpOption("check-help", "Self-test: options without help text and links to missing options.");
    parser.addOption(checkHelpOption);
    parser.process(app);
    const bool trayMode = parser.isSet(trayOption);
    if (parser.isSet(checkHelpOption)) {
        MainWindow window;
        const QStringList missing = window.optionsWithoutHelp();
        for (const QString &title : missing)
            qCritical().noquote() << "no help text for:" << title;
        const QStringList broken = window.brokenLinks();
        for (const QString &title : broken)
            qCritical().noquote() << "link to a missing option:" << title;
        return missing.isEmpty() && broken.isEmpty() ? 0 : 1;
    }

    // One instance only: autostart plus a menu click must not run pacman twice.
    QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtime.isEmpty())
        runtime = QDir::tempPath();
    const QString socketName = runtime + '/' + qs(cfg::APP_ID) + ".sock";

    QLocalSocket probe;
    probe.connectToServer(socketName);
    if (probe.waitForConnected(500)) {
        probe.write(trayMode ? "tray\n" : "show\n");
        probe.waitForBytesWritten(500);
        return 0;
    }
    if (trayMode && !QSettings().value("notifyUpdates", false).toBool())
        return 0;

    QLocalServer::removeServer(socketName); // stale socket of a crashed instance
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    server.listen(socketName);

    MainWindow window;
    QObject::connect(&server, &QLocalServer::newConnection, &window, [&server, &window] {
        while (QLocalSocket *client = server.nextPendingConnection()) {
            QObject::connect(client, &QLocalSocket::readyRead, client, [client, &window] {
                const QByteArray command = client->readLine().trimmed();
                if (command == "show")
                    window.bringToFront();
                else if (command == "tray")
                    window.ensureTray();
                client->disconnectFromServer();
            });
            QObject::connect(client, &QLocalSocket::disconnected, client, &QObject::deleteLater);
        }
    });

    window.ensureTray();
    if (!trayMode)
        window.show();
    return app.exec();
}
