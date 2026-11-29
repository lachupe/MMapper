// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2019 The MMapper Authors
// Author: Ulf Hermann <ulfonk_mennhar@gmx.de> (Alve)
// Author: Marek Krejza <krejza@gmail.com> (Caligor)
// Author: Nils Schimmelmann <nschimme@gmail.com> (Jahara)

// MMapper's core: a headless backend for a frontend such as mume3d. It connects to MUME, offers
// the local telnet proxy port for a MUD client, parses what MUME sends, and publishes it over
// the frontend protocol's local WebSocket. It keeps no map and shows no window.

#include "./clock/mumeclock.h"
#include "./configuration/configuration.h"
#include "./global/ConfigConsts-Computed.h"
#include "./global/ConfigConsts.h"
#include "./global/Version.h"
#include "./global/WinSock.h"
#include "./global/emojis.h"
#include "./observer/gameobserver.h"
#include "./proxy/connectionlistener.h"

#ifndef MMAPPER_NO_FRONTEND
#include "./frontend/FrontendServer.h"
#endif

#include <csignal>
#include <cstdio>
#include <memory>
#include <optional>

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDebug>
#include <QTimer>

namespace {

volatile std::sig_atomic_t g_quitRequested = 0;

void onQuitSignal(int /*signal*/)
{
    g_quitRequested = 1;
}

NODISCARD std::optional<uint16_t> parsePort(const QString &text)
{
    bool ok = false;
    const uint value = text.toUInt(&ok);
    if (!ok || value == 0 || value > 65535) {
        return std::nullopt;
    }
    return static_cast<uint16_t>(value);
}

/// Applies the command line to the settings read from the file. Returns false, having said why,
/// for a value that is not one.
NODISCARD bool applyCommandLine(const QCommandLineParser &parser,
                                const QCommandLineOption &host,
                                const QCommandLineOption &port,
                                const QCommandLineOption &allowInsecure,
                                const QCommandLineOption &proxyPort,
                                const QCommandLineOption &listenAny,
                                const QCommandLineOption &frontendPort,
                                const QCommandLineOption &noFrontend)
{
    auto &connection = setConfig().connection;
    const auto readPort = [&parser](const QCommandLineOption &option, uint16_t &into) {
        if (!parser.isSet(option)) {
            return true;
        }
        const auto value = parsePort(parser.value(option));
        if (!value) {
            std::fprintf(stderr,
                         "mmapper-core: --%s needs a port number from 1 to 65535\n",
                         qPrintable(option.names().constFirst()));
            return false;
        }
        into = *value;
        return true;
    };

    if (parser.isSet(host)) {
        connection.remoteServerName = parser.value(host);
    }
    if (!readPort(port, connection.remotePort) || !readPort(proxyPort, connection.localPort)) {
        return false;
    }
    if (parser.isSet(allowInsecure)) {
        connection.tlsEncryption = false;
    }
    if (parser.isSet(listenAny)) {
        connection.proxyListensOnAnyInterface = true;
    }
    if (parser.isSet(frontendPort)) {
        if (!readPort(frontendPort, connection.frontendPort)) {
            return false;
        }
        connection.frontendEnabled = true;
    }
    if (parser.isSet(noFrontend)) {
        connection.frontendEnabled = false;
    }
    return true;
}

} // namespace

int main(int argc, char **argv)
{
    setEnteredMain();
    // A backend's log is its standard error, also when that is a pipe or a file (Qt would send
    // it to the system journal then).
    if (!qEnvironmentVariableIsSet("QT_FORCE_STDERR_LOGGING")) {
        qputenv("QT_FORCE_STDERR_LOGGING", "1");
    }
    if constexpr (IS_DEBUG_BUILD) {
        // see http://doc.qt.io/qt-5/qtglobal.html#qSetMessagePattern
        // also allows environment variable QT_MESSAGE_PATTERN
        qSetMessagePattern("[%{time} %{threadid}] %{type} in %{function}: %{message}");
    }

    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("mmapper-core"));
    QCoreApplication::setApplicationVersion(QString::fromUtf8(getMMapperVersion()));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        "MMapper's headless core: connects to MUME, offers the telnet proxy port and publishes "
        "the frontend protocol. Options override MMapper's settings file for this run only.");
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption host{"mume-host",
                                  "MUME's host (settings: Connection/Server name).",
                                  "host"};
    const QCommandLineOption port{"mume-port",
                                  "MUME's port (settings: Connection/Remote port number).",
                                  "port"};
    const QCommandLineOption allowInsecure{"allow-insecure",
                                           "Allow a plain-text connection when no encrypted one "
                                           "can be made (settings: TLS encryption off). TLS is "
                                           "always tried first."};
    const QCommandLineOption proxyPort{"proxy-port",
                                       "The local telnet proxy port (settings: Local port number).",
                                       "port"};
    const QCommandLineOption listenAny{"listen-any",
                                       "The proxy port listens on every interface, not only "
                                       "localhost."};
    const QCommandLineOption frontendPort{"frontend-port",
                                          "Turns the frontend WebSocket on, on this loopback "
                                          "port (settings: Frontend protocol enabled/port).",
                                          "port"};
    const QCommandLineOption noFrontend{"no-frontend", "Turns the frontend WebSocket off."};
    for (const auto *option :
         {&host, &port, &allowInsecure, &proxyPort, &listenAny, &frontendPort, &noFrontend}) {
        parser.addOption(*option);
    }
    parser.process(app);

    if (!applyCommandLine(
            parser, host, port, allowInsecure, proxyPort, listenAny, frontendPort, noFrontend)) {
        return 2;
    }

    auto tryLoadingWinSock = std::make_unique<WinSock>();
    tryLoadEmojis(QStringLiteral(":/emojis/short-codes.json"));

    const auto &connection = getConfig().connection;
    qInfo().noquote() << "[core] MUME" << connection.remoteServerName << connection.remotePort
                      << (connection.tlsEncryption ? "(encrypted only)" : "(plain text allowed)");

    GameObserver observer;
    MumeClock clock{getConfig().mumeClock.startEpoch, observer, nullptr};
    ConnectionListener listener{clock, observer, nullptr};
    QObject::connect(&listener,
                     &ConnectionListener::sig_log,
                     &app,
                     [](const QString &mod, const QString &msg) {
                         qInfo().noquote() << "[" + mod + "]" << msg;
                     });
    try {
        listener.listen();
    } catch (const std::exception &e) {
        qCritical().noquote() << "[core] Cannot listen on the proxy port" << connection.localPort
                              << ":" << e.what();
        return 1;
    }
    qInfo().noquote() << "[core] Proxy port" << connection.localPort
                      << (connection.proxyListensOnAnyInterface ? "on every interface"
                                                                : "on localhost");

#ifndef MMAPPER_NO_FRONTEND
    std::unique_ptr<FrontendServer> frontend;
    if (connection.frontendEnabled) {
        frontend = std::make_unique<FrontendServer>(observer, listener, nullptr);
        frontend->setClock(clock);
        if (!frontend->listen(connection.frontendPort)) {
            return 1;
        }
    } else {
        qInfo() << "[core] The frontend WebSocket is off (--frontend-port turns it on)";
    }
#endif

    // Ctrl-C and SIGTERM end the event loop, so that everything is torn down in order.
    std::signal(SIGINT, onQuitSignal);
    std::signal(SIGTERM, onQuitSignal);
    QTimer quitPoll;
    QObject::connect(&quitPoll, &QTimer::timeout, &app, []() {
        if (g_quitRequested != 0) {
            QCoreApplication::quit();
        }
    });
    quitPoll.start(100);

    const int ret = QCoreApplication::exec();
    qInfo() << "[core] Exiting.";
#ifndef MMAPPER_NO_FRONTEND
    frontend.reset();
#endif
    getConfig().write();
    return ret;
}
