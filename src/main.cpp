// sonata — write a request for your agents and keep it on the board.

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QUrl>

#include "backend.h"
#include "theme.h"
#include "translator.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("sonata"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));

    // Matches the window to sonata.desktop, so the compositor (Wayland app_id)
    // and the launcher pick up the installed icon.
    app.setDesktopFileName(QStringLiteral("sonata"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("sonata")));

    QQuickStyle::setStyle(QStringLiteral("Material"));

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes. SONATA_LANGUAGE points
    // a headless check at a fixture so it does not switch the desktop language.
    Translator translator(qEnvironmentVariable("SONATA_LANGUAGE"));
    app.installTranslator(&translator);

    // SONATA_THEME and SONATA_BOARD do the same for the accent and the board
    // file, so a screenshot can use the default accent and made-up requests.
    Theme theme(qEnvironmentVariable("SONATA_THEME"));
    Backend backend(qEnvironmentVariable("SONATA_BOARD"));

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    QObject::connect(&translator, &Translator::changed, &backend, &Backend::retranslate);
    engine.rootContext()->setContextProperty(QStringLiteral("translator"), &translator);
    engine.rootContext()->setContextProperty(QStringLiteral("theme"), &theme);
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
    // help or quit, so a headless check can open that layer. Empty in normal use.
    engine.rootContext()->setContextProperty(QStringLiteral("shotPage"), qEnvironmentVariable("SONATA_PAGE"));

    // SONATA_SHOT saves the window and quits. The README image is taken this
    // way, offscreen, so it never includes the live desktop.
    const QString shot = qEnvironmentVariable("SONATA_SHOT");
    if (!shot.isEmpty()) {
        QObject::connect(&engine, &QQmlApplicationEngine::objectCreated, &app,
                         [shot, &app](QObject *object, const QUrl &) {
                             auto *window = qobject_cast<QQuickWindow *>(object);
                             if (!window)
                                 return;
                             QTimer::singleShot(400, window, [window, shot, &app] {
                                 const bool saved = window->grabWindow().save(shot);
                                 app.exit(saved ? 0 : 1);
                             });
                         });
    }

    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
