#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2019 The MMapper Authors
// Author: Ulf Hermann <ulfonk_mennhar@gmx.de> (Alve)
// Author: Marek Krejza <krejza@gmail.com> (Caligor)
// Author: Nils Schimmelmann <nschimme@gmail.com> (Jahara)

#include "../observer/gameobserver.h"

#include <memory>
#include <vector>

#include <QHostAddress>
#include <QPointer>
#include <QString>
#include <QTcpServer>
#include <QtCore>
#include <QtGlobal>

class ConnectionListener;
class MumeClock;
class Proxy;
class QObject;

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

class NODISCARD_QOBJECT ConnectionListener final : public QObject
{
    Q_OBJECT

public:
    void startClient(std::unique_ptr<AbstractSocket> socket);
    /// True while a downstream client owns the session. MMapper accepts only one, so this
    /// says whether startClient() would be accepted or rejected.
    NODISCARD bool hasClient() const { return m_proxy != nullptr; }

private:
    MumeClock &m_mumeClock;
    GameObserver &m_gameOberver;
    using ServerList = std::vector<QPointer<ConnectionListenerTcpServer>>;
    ServerList m_servers;
    QPointer<Proxy> m_proxy;

public:
    explicit ConnectionListener(MumeClock &, GameObserver &, QObject *parent);
    ~ConnectionListener() final;

public:
    /// Binds the proxy port (the settings' local port). Throws on failure.
    void listen();
    /// The proxy's and the parser's log messages ("mod", "message"), on sig_log.
    void log(const QString &mod, const QString &msg) { emit sig_log(mod, msg); }

private:
    void log(const QString &msg) { log("Listener", msg); }

signals:
    void sig_log(const QString &, const QString &);
    void sig_clientSuccessfullyConnected();
    /// The session slot has been given up and startClient() would be accepted again.
    /// Emitted while the old session is still being destroyed, so act on it through a
    /// queued connection rather than inspecting hasClient() straight away.
    void sig_clientDisconnected();

protected slots:
    void slot_onIncomingConnection(qintptr socketDescriptor);
};
