#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2019 The MMapper Authors
// Author: Ulf Hermann <ulfonk_mennhar@gmx.de> (Alve)
// Author: Marek Krejza <krejza@gmail.com> (Caligor)
// Author: Nils Schimmelmann <nschimme@gmail.com> (Jahara)

#include "mumeproto/gameobserver.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

#include <QHostAddress>
#include <QPointer>
#include <QString>
#include <QTcpServer>
#include <QtCore>
#include <QtGlobal>

class ConnectionListener;
class MapCanvas;
class MapData;
class Mmapper2Group;
class RemoteEdit;
class Mmapper2PathMachine;
class MumeClock;
class CTimers;
class PrespammedPath;
class Proxy;
class QObject;
class RoomManager;

class NODISCARD_QOBJECT ConnectionListenerTcpServer final : public QTcpServer
{
    Q_OBJECT

public:
    explicit ConnectionListenerTcpServer(ConnectionListener *parent);
    ~ConnectionListenerTcpServer() final;

protected:
    void incomingConnection(qintptr socketDescriptor) override;

signals:
    void signal_incomingConnection(qintptr socketDescriptor);
};

#include "AbstractSocket.h"

enum class InputSourceEnum : uint8_t { MMapper, Telnet, Frontend };

class NODISCARD_QOBJECT ConnectionListener final : public QObject
{
    Q_OBJECT

public:
    using FrontendHandoverCallback = std::function<std::unique_ptr<AbstractSocket>()>;

    void startClient(std::unique_ptr<AbstractSocket> socket);
    NODISCARD bool startFrontendClient(std::unique_ptr<AbstractSocket> socket);
    /// True while a downstream client owns the session. MMapper accepts only one, so this
    /// says whether startFrontendClient() would be accepted or rejected.
    NODISCARD bool hasClient() const { return m_proxy != nullptr; }
    /// True while a classic telnet or built-in client owns the downstream session.
    NODISCARD bool hasClassicClient() const;
    /// True while a frontend session owns the downstream socket directly.
    NODISCARD bool isFrontendSession() const;
    /// Injects one line of input from a shared frontend into the running classic-client session.
    void injectFrontendLine(const QString &line);
    /// Registered by FrontendServer so Proxy can hand the downstream socket back to a shared
    /// frontend when the classic client disconnects.
    void setFrontendHandoverCallback(FrontendHandoverCallback callback);

    /// Used by Proxy when the classic client disconnects and a shared frontend may take over.
    NODISCARD std::unique_ptr<AbstractSocket> requestFrontendHandover();
    void notifyClassicHandedOverToFrontend();
    void notifyInputEcho(InputSourceEnum source, const QString &text, bool echoOn);

private:
    MapData &m_mapData;
    Mmapper2PathMachine &m_pathMachine;
    PrespammedPath &m_prespammedPath;
    Mmapper2Group &m_groupManager;
    RemoteEdit &m_remoteEdit;
    MumeClock &m_mumeClock;
    CTimers &m_timers;
    MapCanvas &m_mapCanvas;
    GameObserver &m_gameOberver;
    using ServerList = std::vector<QPointer<ConnectionListenerTcpServer>>;
    ServerList m_servers;
    QPointer<Proxy> m_proxy;
    FrontendHandoverCallback m_frontendHandoverCallback;

public:
    explicit ConnectionListener(MapData &,
                                Mmapper2PathMachine &,
                                PrespammedPath &,
                                Mmapper2Group &,
                                RemoteEdit &,
                                MumeClock &,
                                CTimers &,
                                MapCanvas &,
                                GameObserver &,
                                QObject *parent);
    ~ConnectionListener() final;

public:
    void listen();

private:
    void log(const QString &msg) { emit sig_log("Listener", msg); }

signals:
    void sig_log(const QString &, const QString &);
    void sig_clientSuccessfullyConnected();
    /// The session slot has been given up and startClient() would be accepted again.
    /// Emitted while the old session is still being destroyed, so act on it through a
    /// queued connection rather than inspecting hasClient() straight away.
    void sig_clientDisconnected();
    /// A classic client joined a running frontend-driven session and took the downstream socket.
    void sig_frontendHandedOverToClassic();
    /// The classic client closed while a shared frontend was attached; the frontend now drives.
    void sig_classicHandedOverToFrontend();
    /// A command was submitted from telnet, frontend, or MMapper itself.
    void sig_inputEcho(InputSourceEnum source, const QString &text, bool echoOn);

protected slots:
    void slot_onIncomingConnection(qintptr socketDescriptor);
};
