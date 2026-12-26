// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 The MMapper Authors

#include "FrontendServer.h"

#include "../configuration/PasswordConfig.h"
#include "../configuration/configuration.h"
#include "../global/ConfigConsts.h"
#include "../global/TextUtils.h"
#include "../global/utils.h"
#include "../map/RoomHandle.h"
#include "../mapdata/mapdata.h"
#include "../proxy/connectionlistener.h"
#include "FrontendHostRoom.h"
#include "FrontendLogRulesFile.h"
#include "mumeproto/FrontendMessages.h"
#include "mumeproto/TradeMessages.h"
#include "mumeproto/gameobserver.h"
#include "mumeproto/mumeclock.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <optional>
#include <tuple>

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QWebSocket>
#include <QWebSocketServer>

namespace {

/// Largest frame we will parse. A frontend only ever sends short control messages, so
/// anything larger is either a bug or an attempt to exhaust memory.
constexpr const qint64 MAX_FRAME_BYTES = 64 * 1024;

/// Milliseconds on a clock that only moves forward, for spacing out announcements.
NODISCARD int64_t steadyNowMs()
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

NODISCARD CommandRequest playerRequest(const JsonObj &payload, const QString &text)
{
    static const QStringList senders{QStringLiteral("typed"),
                                     QStringLiteral("button"),
                                     QStringLiteral("alias"),
                                     QStringLiteral("action"),
                                     QStringLiteral("script"),
                                     QStringLiteral("dialog"),
                                     QStringLiteral("read")};
    CommandRequest request;
    request.text = text;
    request.id = payload.getString("id").value_or(QString{});
    if (request.id.size() > CommandList::MAX_ID_CHARS) {
        request.id.clear();
    }
    const QString sender = payload.getString("sender").value_or(QString{});
    request.sender = senders.contains(sender) ? sender : senders.front();
    request.source = payload.getString("source").value_or(QString{}).left(CommandList::MAX_ID_CHARS);
    return request;
}

} // namespace

FrontendServer::FrontendServer(GameObserver &observer,
                               MapData &mapData,
                               ConnectionListener &listener,
                               QObject *const parent)
    : QObject{parent}
    , m_observer{observer}
    , m_mapData{mapData}
    , m_listener{listener}
    , m_commands{observer,
                 [this](const QString &line) { sendLineToSession(line); },
                 [this](const GmcpMessage &msg) { publish(msg); },
                 {},
                 mumeproto::hostTimerFactory<QTimer>(),
                 [this]() { return m_session.isSending(); }}
    , m_runner{observer, m_commands, [this](const GmcpMessage &msg) { publish(msg); }}
    , m_importantLog{[this](const GmcpMessage &msg) { publish(msg); }, *this}
    , m_publishers{observer, *this, *this, m_replay}
    , m_loginMemory{*this}
    , m_passwordConfig{std::make_unique<PasswordConfig>()}
    , m_logRulesPath{QFileInfo{getSettingsFileName()}.absoluteDir().filePath(
          QStringLiteral("MMapper-log-rules.json"))}
{
    // The keychain's answers to a login stored for MMapper.Session.RememberLogin. Its errors are
    // its own words, never the pass phrase; neither is the pass phrase logged anywhere here.
    connect(m_passwordConfig.get(), &PasswordConfig::sig_passwordSaved, this, [this]() {
        if (m_storingAccount.name.isEmpty()) {
            return;
        }
        auto &account = setConfig().account;
        account.accountName = m_storingAccount.name;
        account.accountPassword = m_storingAccount.passwordStored;
        account.rememberLogin = m_storingAccount.rememberLogin;
        getConfig().write();
        log(QString("Remembered the login of account '%1' in the keychain")
                .arg(m_storingAccount.name));
        m_storingAccount = mumeproto::HostAccount{};
        m_loginMemory.stored();
        publishSessionState();
    });
    connect(m_passwordConfig.get(), &PasswordConfig::sig_error, this, [this](const QString &error) {
        if (m_storingAccount.name.isEmpty()) {
            return;
        }
        m_storingAccount = mumeproto::HostAccount{};
        log(QString("Could not remember the login: %1").arg(error));
        m_loginMemory.failed(error);
        publishSessionState();
    });

    // The prioritised Log: the shipped rules and the user's file beside MMapper's settings.
    // Whether the room is outdoors is the game's to decide (it has the map, FEAT.423 decision 4).
    m_importantLog.loadDefaults();
    m_importantLog.loadUserRules();
    log(QString("Log rules: %1 defaults, user file %2")
            .arg(m_importantLog.rules().defaultCount())
            .arg(m_logRulesPath));
    m_observer.sig2_lineFacts.connect(m_lifetime, [this](const LineFacts &facts) {
        m_importantLog.receiveFacts(facts);
    });
    m_observer.sig2_realPrompt.connect(m_lifetime, [this]() { m_importantLog.receivePrompt(); });

    // The viewer setting is in MMapper.Session.State.
    m_runner.setViewerChanged([this]() { publishSessionState(); });

    // Whatever map MainWindow has by now counts as loaded; a map loaded later calls onMapLoaded().
    m_mapIdentity.loaded(m_mapData.getCurrentMap(), m_mapData.getFileName());
    m_sessionStateTimer.setSingleShot(true);
    connect(&m_sessionStateTimer, &QTimer::timeout, this, &FrontendServer::publishSessionState);
    connect(&m_mapData, &MapData::sig_onDataChanged, this, &FrontendServer::onMapChanged);

    // This build's own handlers first, so that they run before mumeproto's on the same signal.
    registerOwnHandlers();
    m_publishers.start();

    // Queued on purpose: the signal is emitted while the old session is still being torn
    // down, so the slot only actually frees up once the event loop has unwound.
    connect(&m_listener,
            &ConnectionListener::sig_clientDisconnected,
            this,
            &FrontendServer::offerSession,
            Qt::QueuedConnection);

    m_listener.setFrontendHandoverCallback([this]() { return handleFrontendHandoverRequest(); });
    connect(&m_listener,
            &ConnectionListener::sig_frontendHandedOverToClassic,
            this,
            &FrontendServer::onHandedOverToClassic);
    connect(&m_listener,
            &ConnectionListener::sig_classicHandedOverToFrontend,
            this,
            &FrontendServer::onHandedOverToFrontend);
    connect(&m_listener, &ConnectionListener::sig_inputEcho, this, &FrontendServer::onInputEcho);
}

FrontendServer::~FrontendServer()
{
    m_listener.setFrontendHandoverCallback({});
    for (Client &client : m_clients) {
        if (client.socket != nullptr) {
            client.socket->disconnect(this);
            client.socket->close();
            client.socket->deleteLater();
        }
    }
    m_clients.clear();
}

bool FrontendServer::listen(const quint16 port)
{
    if (m_server != nullptr) {
        return m_server->isListening();
    }

    m_server = new QWebSocketServer(QStringLiteral("MMapper Frontend"),
                                    QWebSocketServer::NonSecureMode,
                                    this);

    if (!m_server->listen(QHostAddress::LocalHost, port)) {
        log(QString("Failed to listen on 127.0.0.1:%1 (%2)").arg(port).arg(m_server->errorString()));
        delete m_server;
        m_server = nullptr;
        return false;
    }

    connect(m_server, &QWebSocketServer::newConnection, this, &FrontendServer::onNewConnection);
    log(QString("Listening on ws://127.0.0.1:%1").arg(m_server->serverPort()));
    return true;
}

void FrontendServer::log(const QString &msg)
{
    // Also to the terminal: the frontend is driven by an external program, and its state
    // transitions are the first thing to check when that program misbehaves.
    qInfo() << "[frontend]" << msg;
    emit sig_log("Frontend", msg);
}

bool FrontendServer::isListening() const
{
    return m_server != nullptr && m_server->isListening();
}

quint16 FrontendServer::serverPort() const
{
    return (m_server != nullptr) ? m_server->serverPort() : 0u;
}

void FrontendServer::onNewConnection()
{
    while (m_server != nullptr && m_server->hasPendingConnections()) {
        QWebSocket *const socket = m_server->nextPendingConnection();
        if (socket == nullptr) {
            continue;
        }

        connect(socket, &QWebSocket::textMessageReceived, this, [this, socket](const QString &s) {
            onTextMessage(socket, s);
        });
        connect(socket, &QWebSocket::disconnected, this, [this, socket]() {
            onDisconnected(socket);
        });

        m_clients.push_back(Client{socket, FrontendSubscriptions{}, QStringLiteral("unnamed")});
        // Offered the session straight away, so that a frontend used on its own is a
        // complete client rather than a viewer waiting for someone else to log in.
        std::ignore = tryTakeSession(m_clients.back());
        const char *roleName = "observing";
        switch (roleFor(m_clients.back())) {
        case FrontendRoleEnum::DRIVING:
            roleName = "driving";
            break;
        case FrontendRoleEnum::SHARED:
            roleName = "shared";
            break;
        case FrontendRoleEnum::OBSERVING:
            roleName = "observing";
            break;
        }
        log(QString("Frontend connected, %1 (%2 total)").arg(roleName).arg(m_clients.size()));
        emit sig_clientCountChanged(static_cast<int>(m_clients.size()));
    }
}

void FrontendServer::onDisconnected(QWebSocket *const socket)
{
    const bool wasDriver = m_driver == socket;
    const bool hadClassic = m_listener.hasClassicClient();
    if (wasDriver) {
        releaseSession();
    }
    utils::erase_if(m_clients, [socket](const Client &c) { return c.socket == socket; });
    updateViewerClaim();
    log(QString("Frontend disconnected (%1 remaining)").arg(m_clients.size()));
    emit sig_clientCountChanged(static_cast<int>(m_clients.size()));
    socket->deleteLater();

    if (wasDriver && hadClassic && !m_clients.empty()) {
        offerSession();
    }
    // Otherwise, the freed session is picked up by offerSession(), once the proxy teardown
    // started by releaseSession() has finished and ConnectionListener reports the slot free again.
}

void FrontendServer::offerSession()
{
    if (m_driver != nullptr && !m_session.isAttached() && !m_listener.hasClient()) {
        // The classic session that the shared frontend was attached to has ended.
        m_driver = nullptr;
        m_loginMemory.reset();
        m_runner.setDriving(false);
        updateViewerClaim();
    }
    if (m_driver != nullptr || m_clients.empty()) {
        return;
    }
    log("Session slot freed; offering it to a waiting frontend");
    if (tryTakeSession(m_clients.front())) {
        publishSessionState();
    }
}

FrontendServer::Client *FrontendServer::findClient(QWebSocket *const socket)
{
    const auto it = std::find_if(m_clients.begin(), m_clients.end(), [socket](const Client &c) {
        return c.socket == socket;
    });
    return (it == m_clients.end()) ? nullptr : &*it;
}

void FrontendServer::onTextMessage(QWebSocket *const socket, const QString &frame)
{
    Client *const client = findClient(socket);
    if (client == nullptr) {
        return;
    }

    const QByteArray raw = frame.toUtf8();
    if (raw.size() > MAX_FRAME_BYTES) {
        // Oversized framing is not a normal bad request; drop the connection.
        log(QString("Frontend sent %1 bytes; closing").arg(raw.size()));
        socket->close();
        return;
    }

    const GmcpMessage msg = GmcpMessage::fromRawBytes(raw);
    if (msg.getName().getStdStringUtf8().empty()) {
        sendTo(*client, frontend_messages::makeError("malformed", "Could not parse message"));
        return;
    }

    if (msg.isCoreHello()) {
        if (const auto &optDoc = msg.getJsonDocument()) {
            if (const auto optObj = optDoc->getObject()) {
                client->name = optObj->getString("client").value_or(QStringLiteral("unnamed"));
            }
        }
        log(QString("Frontend identified as '%1'%2")
                .arg(client->name, m_driver == socket ? " (driving)" : ""));
        return;
    }

    if (client->subscriptions.applySupports(msg)) {
        updateViewerClaim();
        // Subscribing is what makes a frontend usable, so bring it up to date immediately
        // rather than making it wait for the next thing to happen in the game.
        replayTo(*client);
        return;
    }

    if (msg.isCoreSupportsSet() || msg.isCoreSupportsAdd() || msg.isCoreSupportsRemove()) {
        sendTo(*client,
               frontend_messages::makeError("invalid-supports",
                                            "Core.Supports payload must be an array"));
        return;
    }

    if (msg.isMMapperInputCommand()) {
        handleInput(*client, msg);
        return;
    }

    if (msg.isMMapperCommandDrop()) {
        handleCommandDrop(*client, msg);
        return;
    }

    if (msg.isMMapperInputQuiet()) {
        handleQuiet(*client, msg);
        return;
    }

    if (msg.isMMapperTerminalFilter()) {
        handleFilter(*client, msg);
        return;
    }

    if (msg.isMMapperSessionRememberLogin()) {
        handleRememberLogin(*client, msg);
        return;
    }

    if (msg.isMMapperTradeRequest() || msg.isMMapperTradeCancel()) {
        handleTrade(*client, msg);
        return;
    }

    if (ImportantLog::handles(msg)) {
        handleLog(*client, msg);
        return;
    }

    sendTo(*client,
           frontend_messages::makeError("unsupported",
                                        QString("'%1' is not accepted by this endpoint")
                                            .arg(msg.getName().toQString())));
}

bool FrontendServer::tryTakeSession(const Client &client)
{
    if (m_driver != nullptr) {
        return m_driver == client.socket;
    }
    if (m_session.attach(m_listener)) {
        m_driver = client.socket;
        m_runner.setDriving(true);
        updateViewerClaim();
        log(QString("Frontend '%1' is driving the session").arg(client.name));
        return true;
    }
    if (m_listener.hasClassicClient()) {
        m_driver = client.socket;
        m_runner.setDriving(true);
        updateViewerClaim();
        log(QString("Frontend '%1' joined the classic session in shared mode").arg(client.name));
        return true;
    }
    return false;
}

void FrontendServer::releaseSession()
{
    if (m_driver == nullptr) {
        return;
    }
    const bool wasAttached = m_session.isAttached();
    m_driver = nullptr;
    // Whatever login was held for remembering was this frontend's.
    m_loginMemory.reset();
    // Nothing more can be sent for an operation; it stops where it is.
    m_runner.setDriving(false);
    updateViewerClaim();
    if (wasAttached) {
        // Closing the session ends the MUME connection, exactly as closing a telnet client does.
        m_session.detach();
        log("Frontend released the session");
    } else {
        log("Shared frontend left the classic session");
    }
}

FrontendServer::FrontendRoleEnum FrontendServer::roleFor(const Client &client) const
{
    if (m_driver == nullptr || m_driver != client.socket) {
        return FrontendRoleEnum::OBSERVING;
    }
    return m_session.isAttached() ? FrontendRoleEnum::DRIVING : FrontendRoleEnum::SHARED;
}

void FrontendServer::sendLineToSession(const QString &line)
{
    if (m_session.isAttached()) {
        m_session.sendLine(line);
    } else if (m_listener.hasClassicClient()) {
        m_listener.injectFrontendLine(line);
    }
}

std::unique_ptr<AbstractSocket> FrontendServer::handleFrontendHandoverRequest()
{
    if (m_driver == nullptr || m_session.isAttached()) {
        return nullptr;
    }
    return m_session.prepareHandover();
}

void FrontendServer::onHandedOverToClassic()
{
    m_session.detach();
    updateViewerClaim();
    log("Classic client joined; active frontend transitioned to shared mode");
    publishSessionState();
}

void FrontendServer::onHandedOverToFrontend()
{
    updateViewerClaim();
    log("Classic client closed; active frontend transitioned to driving mode");
    publishSessionState();
}

void FrontendServer::onInputEcho(const InputSourceEnum source,
                                 const QString &text,
                                 const bool echoOn)
{
    QJsonObject obj;
    switch (source) {
    case InputSourceEnum::Telnet:
        obj["source"] = QStringLiteral("telnet");
        break;
    case InputSourceEnum::Frontend:
        obj["source"] = QStringLiteral("frontend");
        break;
    case InputSourceEnum::MMapper:
        obj["source"] = QStringLiteral("mmapper");
        break;
    }
    if (echoOn) {
        obj["text"] = text;
    }
    const QByteArray json = QJsonDocument{obj}.toJson(QJsonDocument::Compact);
    broadcast(GmcpMessage{GmcpMessageName{"MMapper.Input.Echo"}, GmcpJson{QString::fromUtf8(json)}});
}

GmcpMessage FrontendServer::sessionStateFor(const Client &client) const
{
    const FrontendRoleEnum role = roleFor(client);
    GmcpMessage msg = frontend_messages::makeSessionState(m_publishers.upstreamConnected(),
                                                          mapIdentity(),
                                                          m_publishers.echo(),
                                                          role != FrontendRoleEnum::OBSERVING,
                                                          m_observer.getGameState(),
                                                          m_runner.viewerState(),
                                                          m_publishers.loginPrompt(),
                                                          m_loginMemory.rememberedAccount(),
                                                          m_loginMemory.unavailableReason());
    if (role == FrontendRoleEnum::SHARED && msg.getJson().has_value()) {
        QJsonObject obj = QJsonDocument::fromJson(msg.getJson()->toQByteArray()).object();
        obj["role"] = QStringLiteral("shared");
        const QByteArray json = QJsonDocument{obj}.toJson(QJsonDocument::Compact);
        return GmcpMessage{GmcpMessageTypeEnum::MMAPPER_SESSION_STATE,
                           GmcpJson{QString::fromUtf8(json)}};
    }
    return msg;
}

void FrontendServer::handleInput(Client &client, const GmcpMessage &msg)
{
    if (m_driver != client.socket) {
        sendTo(client,
               frontend_messages::makeError("read-only",
                                            "Another client owns the session; this "
                                            "connection may only observe it"));
        return;
    }
    const auto &optDoc = msg.getJsonDocument();
    const auto optObj = optDoc.has_value() ? optDoc->getObject() : std::nullopt;
    if (!optObj.has_value()) {
        sendTo(client,
               frontend_messages::makeError("invalid-command",
                                            "MMapper.Input.Command needs an object payload"));
        return;
    }
    const auto optText = optObj->getString("text");
    if (!optText.has_value()) {
        sendTo(client,
               frontend_messages::makeError("invalid-command",
                                            "MMapper.Input.Command needs a 'text' string"));
        return;
    }
    // Routed through the normal downstream path, so mapper commands, movement tracking and
    // logging see it exactly as they see input from the built-in client. The text itself is
    // never logged here: it may be a password.
    //
    // The player's line always goes at once; a trade operation holding MUME's pager answers it
    // with `q` first, and stops.
    m_runner.beforePlayerLine();
    // At MUME's own login prompts, and only while the frontend asked for it, the answer is held
    // for remembering (LoginMemory); never logged, never published.
    m_loginMemory.noteSent(m_publishers.loginPrompt().kind,
                           optText.value(),
                           m_publishers.loginPrompt().text);
    m_commands.submit(playerRequest(*optObj, optText.value()));
}

void FrontendServer::handleCommandDrop(Client &client, const GmcpMessage &msg)
{
    if (m_driver != client.socket) {
        sendTo(client,
               frontend_messages::makeError("read-only",
                                            "Another client owns the session; this "
                                            "connection may only observe it"));
        return;
    }
    const auto &optDoc = msg.getJsonDocument();
    const auto optObj = optDoc.has_value() ? optDoc->getObject() : std::nullopt;
    const QString id = optObj.has_value() ? optObj->getString("id").value_or(QString{}) : QString{};
    switch (m_commands.drop(id)) {
    case CommandList::DropEnum::TAKEN_BACK:
        break;
    case CommandList::DropEnum::STANDS:
        if (const auto state = m_commands.stateOf(id)) {
            sendTo(client, *state);
        }
        break;
    case CommandList::DropEnum::UNKNOWN:
        sendTo(client,
               frontend_messages::makeError("unknown-command",
                                            "No command with this 'id' is in the list"));
        break;
    }
}

void FrontendServer::handleRememberLogin(Client &client, const GmcpMessage &msg)
{
    if (m_driver != client.socket) {
        sendTo(client,
               frontend_messages::makeError("read-only",
                                            "Another client owns the session; this "
                                            "connection may only observe it"));
        return;
    }
    const std::optional<bool> remember = parseRememberLogin(msg);
    if (!remember.has_value()) {
        sendTo(client,
               frontend_messages::makeError("invalid-remember",
                                            "MMapper.Session.RememberLogin needs an object payload "
                                            "with a boolean 'remember'"));
        return;
    }
    if (!m_loginMemory.setRequested(*remember)) {
        sendTo(client,
               frontend_messages::makeError("remember-unavailable",
                                            QString("MMapper cannot remember the login: %1")
                                                .arg(m_loginMemory.unavailableReason())));
        sendTo(client, sessionStateFor(client));
        return;
    }
    if (!*remember) {
        // LoginMemory turned the auto-login off (saveAccount()).
        publishSessionState();
    }
}

void FrontendServer::rememberAccepted()
{
    std::ignore = m_loginMemory.rememberAccepted();
}

mumeproto::HostAccount FrontendServer::account() const
{
    const auto &account = getConfig().account;
    return mumeproto::HostAccount{account.accountName,
                                  account.accountPassword,
                                  account.rememberLogin};
}

bool FrontendServer::keychainAvailable() const
{
    return !NO_QTKEYCHAIN;
}

void FrontendServer::saveAccount(const mumeproto::HostAccount &kept,
                                 std::optional<QString> passPhrase)
{
    if (!passPhrase.has_value()) {
        // No more auto-login; the keychain entry Preferences > General manages stays as it is.
        auto &account = setConfig().account;
        account.accountName = kept.name;
        account.rememberLogin = kept.rememberLogin;
        getConfig().write();
        if (!kept.rememberLogin) {
            log("The frontend turned MMapper's auto-login off");
        }
        return;
    }
    // The keychain answers later (sig_passwordSaved, sig_error); the configuration names the
    // account once it has stored the pass phrase. The keychain's key is the account's name in a
    // web build (PasswordConfig): set it first.
    m_storingAccount = kept;
    setConfig().account.accountName = kept.name;
    m_passwordConfig->setPassword(*passPhrase);
    passPhrase->fill(QLatin1Char(' '));
    passPhrase->clear();
}

mumeproto::HostUserRules FrontendServer::loadUserRules()
{
    return frontend_log_rules_file::load(m_logRulesPath);
}

bool FrontendServer::saveUserRules(const QJsonObject &json, QString *const error)
{
    return frontend_log_rules_file::save(m_logRulesPath, json, error);
}

void FrontendServer::handleTrade(Client &client, const GmcpMessage &msg)
{
    const auto &optJson = msg.getJson();
    const QJsonDocument doc = optJson.has_value() ? QJsonDocument::fromJson(optJson->toQByteArray())
                                                  : QJsonDocument{};
    const QJsonObject payload = doc.object();
    const QJsonValue idValue = payload.value("id");
    const QString id = idValue.toString();
    if (!doc.isObject() || !idValue.isString() || id.isEmpty()
        || id.size() > CommandList::MAX_ID_CHARS) {
        sendTo(client,
               frontend_messages::makeError("invalid-trade",
                                            QString("'%1' needs an object payload with an 'id' "
                                                    "string")
                                                .arg(msg.getName().toQString())));
        return;
    }

    const bool driving = m_driver != nullptr && m_driver == client.socket;
    if (!driving) {
        // Told to the observer alone: the operations everyone sees are the driving frontend's.
        if (msg.isMMapperTradeRequest()) {
            TradeOperationState refused;
            refused.id = id;
            refused.action = payload.value("action").toString();
            refused.status = TradeStatusEnum::REFUSED;
            refused.reason = QStringLiteral("observing");
            sendTo(client, makeTradeOperation(refused));
        } else {
            sendTo(client,
                   frontend_messages::makeError("read-only",
                                                "Another client owns the session; this "
                                                "connection may only observe it"));
        }
        return;
    }

    if (msg.isMMapperTradeCancel()) {
        m_runner.cancel(id);
        return;
    }

    m_runner.request(payload, tradeContext());
}

CommandRunner::Context FrontendServer::tradeContext() const
{
    CommandRunner::Context context;
    context.driving = true;
    context.connected = m_publishers.upstreamConnected();
    context.echo = m_publishers.echo();
    context.game = m_observer.getGameState();
    return context;
}

void FrontendServer::handleQuiet(Client &client, const GmcpMessage &msg)
{
    const auto &optJson = msg.getJson();
    const QJsonDocument doc = optJson.has_value() ? QJsonDocument::fromJson(optJson->toQByteArray())
                                                  : QJsonDocument{};
    const QJsonObject payload = doc.object();
    const QJsonValue idValue = payload.value("id");
    const QString id = idValue.toString();
    if (!doc.isObject() || !idValue.isString() || id.isEmpty()
        || id.size() > CommandList::MAX_ID_CHARS) {
        sendTo(client,
               frontend_messages::makeError("invalid-quiet",
                                            "MMapper.Input.Quiet needs an object payload with "
                                            "an 'id' string"));
        return;
    }

    const bool driving = m_driver != nullptr && m_driver == client.socket;
    if (!driving) {
        // Told to the observer alone, like a trade request of its.
        QuietReplyState refused;
        refused.id = id;
        refused.text = payload.value("text").toString().left(CommandRunner::MAX_ARGUMENT_CHARS);
        refused.status = TradeStatusEnum::REFUSED;
        refused.reason = QStringLiteral("observing");
        sendTo(client, makeQuietReply(refused));
        return;
    }

    // The text itself is not logged here, as no input is.
    m_runner.requestQuiet(payload, tradeContext());
}

void FrontendServer::handleLog(Client &client, const GmcpMessage &msg)
{
    const bool driving = m_driver != nullptr && m_driver == client.socket;
    const ImportantLog::Reply reply = m_importantLog.handle(msg, driving);
    for (const GmcpMessage &one : reply.toClient) {
        sendTo(client, one);
    }
    if (reply.rulesChanged) {
        // State: every subscriber is told the rules as they stand now.
        publish(m_importantLog.rulesMessage());
    }
}

void FrontendServer::handleFilter(Client &client, const GmcpMessage &msg)
{
    // Its own terminal output only, so an observing frontend may ask as well.
    if (!frontend_messages::applyTerminalFilter(msg, client.filter)) {
        sendTo(client,
               frontend_messages::makeError("invalid-filter",
                                            "MMapper.Terminal.Filter needs an object payload "
                                            "whose values are booleans"));
        return;
    }
    // The filter as it stands now, so that the frontend knows it was taken.
    sendTo(client, frontend_messages::makeTerminalFilter(client.filter));
}

void FrontendServer::publishTerminal(const TerminalOutput &out)
{
    if (out.roomDescription.empty() && !out.stat) {
        publish(frontend_messages::makeTerminalOutput(out.source, out.text, out.goAhead));
        return;
    }
    // A chunk with a room's description in it, or a line of `stat`'s reply: whole for most, and
    // without what a frontend's filter spares it for the others.
    const GmcpMessage whole = frontend_messages::makeTerminalOutput(out.source,
                                                                    out.text,
                                                                    out.goAhead);
    for (Client &client : m_clients) {
        const bool spares = (client.filter.roomDescriptions && !out.roomDescription.empty())
                            || (client.filter.stat && out.stat);
        if (!spares) {
            sendTo(client, whole);
        } else if (const auto spared = frontend_messages::makeTerminalOutput(out, client.filter)) {
            sendTo(client, *spared);
        }
    }
}

void FrontendServer::updateViewerClaim()
{
    const bool claimed = std::any_of(m_clients.begin(), m_clients.end(), [this](const Client &c) {
        return claimsViewer(c.subscriptions, m_driver != nullptr && c.socket == m_driver);
    });
    if (claimed != m_observer.isViewerClaimed()) {
        log(claimed ? "The driving frontend claims MUME's viewer"
                    : "MUME's viewer is no longer claimed");
    }
    m_observer.setViewerClaimed(claimed);
}

void FrontendServer::publish(const GmcpMessage &msg)
{
    // What a late frontend is told of the package is its row in FrontendReplayPolicy.cpp.
    m_replay.remember(msg);
    broadcast(msg);
}

void FrontendServer::broadcast(const GmcpMessage &msg)
{
    for (Client &client : m_clients) {
        sendTo(client, msg);
    }
}

void FrontendServer::sendTo(Client &client, const GmcpMessage &msg)
{
    if (client.socket == nullptr || !client.subscriptions.wants(msg)) {
        return;
    }
    client.socket->sendTextMessage(QString::fromUtf8(msg.toRawBytes()));
}

void FrontendServer::replayTo(Client &client)
{
    sendTo(client, sessionStateFor(client));
    // The Log's rules are state too.
    sendTo(client, m_importantLog.rulesMessage());

    m_replay.replay([&client](const GmcpMessage &msg) { sendTo(client, msg); },
                    m_publishers.currentPosition(),
                    m_publishers.upstreamConnected());
    for (const GmcpMessage &msg : m_commands.states()) {
        sendTo(client, msg);
    }
}

void FrontendServer::publishSessionState()
{
    // Whatever was waiting to be announced goes out now, in this state.
    m_sessionStateTimer.stop();
    m_mapIdentity.announced(steadyNowMs());

    // Sent per connection rather than broadcast: `role` differs between clients.
    for (Client &client : m_clients) {
        sendTo(client, sessionStateFor(client));
    }
}

void FrontendServer::scheduleSessionState()
{
    if (m_sessionStateTimer.isActive()) {
        return; // Already due, and it will say this too.
    }
    // Even with no wait it goes out on the next turn of the event loop, not now, so that what
    // happens in one go -- a new map clearing the old one, a batch of changes -- is one message.
    const int64_t delay = m_mapIdentity.announceDelayMs(steadyNowMs());
    m_sessionStateTimer.start(
        static_cast<int>(std::min<int64_t>(delay, FrontendMapIdentity::ANNOUNCE_INTERVAL_MS)));
}

void FrontendServer::onMapLoaded()
{
    m_mapIdentity.loaded(m_mapData.getCurrentMap(), m_mapData.getFileName());
    scheduleSessionState();
}

void FrontendServer::onMapSaved()
{
    if (m_mapIdentity.renamed(m_mapData.getFileName())) {
        scheduleSessionState();
    }
}

void FrontendServer::onMapChanged()
{
    if (m_mapIdentity.changed(m_mapData.getCurrentMap())) {
        scheduleSessionState();
    }
}

void FrontendServer::onPlayerMoved(const RoomId id)
{
    if (const auto room = m_mapData.findRoomHandle(id)) {
        m_positionKnown = true;
        m_publishers.publishPosition(frontend_host::hostRoom(room));
    }
}

std::optional<mumeproto::HostRoom> FrontendServer::currentRoom() const
{
    if (!m_positionKnown) {
        return std::nullopt;
    }
    if (const auto optId = m_mapData.getCurrentRoomId()) {
        if (const auto room = m_mapData.findRoomHandle(*optId)) {
            return frontend_host::hostRoom(room);
        }
    }
    return std::nullopt;
}

std::optional<mumeproto::MapIdentity> FrontendServer::mapIdentity() const
{
    return m_mapIdentity.get();
}

void FrontendServer::forgetCharacter()
{
    m_positionKnown = false;
    m_importantLog.reset();
}

void FrontendServer::registerOwnHandlers()
{
    GameObserver &o = m_observer;
    // The Log's situation: race, hit points, group, who is in the room.
    o.sig2_sentToUserGmcp.connect(m_lifetime, [this](const GmcpMessage &msg) {
        m_importantLog.receiveGmcp(msg);
    });
    const auto startOver = [this]() {
        m_loginMemory.reset();
        forgetCharacter();
    };
    o.sig2_connected.connect(m_lifetime, startOver);
    o.sig2_disconnected.connect(m_lifetime, startOver);
    o.sig2_gameStateChanged.connect(m_lifetime, [this](const GameStateEnum state) {
        if (!isInGame(state)) {
            forgetCharacter();
        }
    });
}

void FrontendServer::publishTerminalHidden(const TerminalHidden &hidden)
{
    const GmcpMessage msg = frontend_messages::makeTerminalHidden(hidden);
    for (Client &client : m_clients) {
        if (frontend_messages::wantsTerminalHidden(hidden, client.filter)) {
            sendTo(client, msg);
        }
    }
}
