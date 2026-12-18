#include "config.hpp"
#include "i18n.hpp"
#include "mainwindow.hpp"

#include <QApplication>
#include <QIcon>
#include <QLockFile>
#include <QMessageBox>
#include <QStandardPaths>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("Aetherion");
    QCoreApplication::setApplicationName(qs(cfg::APP_ID));
    QCoreApplication::setApplicationVersion(APP_VERSION);
    QGuiApplication::setDesktopFileName(qs(cfg::APP_ID));
    QApplication::setWindowIcon(QIcon(":/aetherion-welcome.svg"));

    // Autostart plus a click in the menu must not give two windows running pacman side by side.
    QLockFile lock(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) + '/' + qs(cfg::APP_ID)
                   + ".lock");
    lock.setStaleLockTime(0);
    if (!lock.tryLock() && lock.error() == QLockFile::LockFailedError) {
        QMessageBox::information(nullptr, qs(cfg::DISTRO_NAME),
                                 tx({"Centrum Powitalne jest już otwarte.", "The Welcome Center is already open."}));
        return 0;
    }

    MainWindow window;
    window.show();
    return app.exec();
}
