// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 The MMapper Authors

#include "TestSharedInput.h"

#include "../src/client/HotkeyManager.h"
#include "../src/configuration/configuration.h"
#include "../src/display/mapcanvas.h"
#include "../src/display/prespammedpath.h"
#include "../src/frontend/FrontendServer.h"
#include "../src/global/utils.h"
#include "../src/group/mmapper2group.h"
#include "../src/mapdata/mapdata.h"
#include "../src/mpi/remoteedit.h"
#include "../src/opengl/OpenGLConfig.h"
#include "../src/pathmachine/mmapper2pathmachine.h"
#include "../src/proxy/ProxyHost.h"
#include "../src/proxy/VirtualSocket.h"
#include "../src/proxy/connectionlistener.h"
#include "../src/timers/CTimers.h"
#include "mumeproto/GmcpMessage.h"
#include "mumeproto/HostTimer.h"
#include "mumeproto/gameobserver.h"
#include "mumeproto/mumeclock.h"

#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <vector>

#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/x509.h>

#include <QApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QSslCertificate>
#include <QSslConfiguration>
#include <QSslKey>
#include <QSslSocket>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>
#include <QWebSocket>
#include <QtTest/QtTest>

namespace {

constexpr int PATIENCE_MS = 10000;

NODISCARD bool pumpUntil(const std::function<bool()> &done, const int timeoutMs = PATIENCE_MS)
{
    QElapsedTimer clock;
    clock.start();
    while (!done()) {
        QCoreApplication::processEvents(QEventLoop::AllEvents | QEventLoop::WaitForMoreEvents, 20);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        if (clock.elapsed() > timeoutMs) {
            return false;
        }
    }
    return true;
}

NODISCARD QSslConfiguration makeServerTls()
{
    const std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> key{EVP_EC_gen("P-256"),
                                                                  &EVP_PKEY_free};
    const std::unique_ptr<X509, decltype(&X509_free)> cert{X509_new(), &X509_free};
    ASN1_INTEGER_set(X509_get_serialNumber(cert.get()), 1);
    X509_gmtime_adj(X509_getm_notBefore(cert.get()), -3600);
    X509_gmtime_adj(X509_getm_notAfter(cert.get()), 86400);
    X509_set_pubkey(cert.get(), key.get());
    X509_sign(cert.get(), key.get(), EVP_sha256());

    const auto pem = [](const auto &write) {
        const std::unique_ptr<BIO, decltype(&BIO_free)> bio{BIO_new(BIO_s_mem()), &BIO_free};
        write(bio.get());
        char *data = nullptr;
        const auto size = BIO_get_mem_data(bio.get(), &data);
        return QByteArray{data, static_cast<qsizetype>(size)};
    };
    const QByteArray certPem = pem([&cert](BIO *const bio) { PEM_write_bio_X509(bio, cert.get()); });
    const QByteArray keyPem = pem([&key](BIO *const bio) {
        PEM_write_bio_PrivateKey(bio, key.get(), nullptr, nullptr, 0, nullptr, nullptr);
    });
    QSslConfiguration tls = QSslConfiguration::defaultConfiguration();
    tls.setPeerVerifyMode(QSslSocket::VerifyNone);
    tls.setLocalCertificate(QSslCertificate{certPem});
    tls.setPrivateKey(QSslKey{keyPem, QSsl::Ec});
    return tls;
}

class NODISCARD TlsMudServer final : public QTcpServer
{
public:
    std::function<void(QSslSocket &)> onSocket;

private:
    void incomingConnection(const qintptr descriptor) final
    {
        static const QSslConfiguration tls = makeServerTls();
        auto *const socket = new QSslSocket{this};
        socket->setSslConfiguration(tls);
        if (socket->setSocketDescriptor(descriptor)) {
            onSocket(*socket);
        }
    }
};

class NODISCARD TestHost final : public QObject, public ProxyHost
{
private:
    mutable HotkeyManager m_hotkeys;

private:
    void virt_log(const QString & /*mod*/, const QString & /*msg*/) final {}
    void virt_setMode(MapModeEnum /*mode*/) final {}
    HotkeyManager &virt_getHotkeyManager() const final { return m_hotkeys; }
    QObject &virt_asQObject() final { return *this; }
};

class NODISCARD TestCanvasHost final : public MapCanvasHost
{
private:
    void virt_requestCanvasUpdate() final {}
    qreal virt_hostDevicePixelRatio() const final { return 1.0; }
    qreal virt_hostLogicalDpi() const final { return 96.0; }
    QSize virt_hostSize() const final { return QSize{640, 480}; }
    void virt_setHostCursor(Qt::CursorShape /*shape*/) final {}
};

struct NODISCARD FrontendPeer final
{
    QWebSocket socket;
    std::vector<GmcpMessage> messages;
    bool connected = false;

    explicit FrontendPeer(const quint16 port)
    {
        QObject::connect(&socket, &QWebSocket::connected, &socket, [this]() { connected = true; });
        QObject::connect(&socket, &QWebSocket::disconnected, &socket, [this]() {
            connected = false;
        });
        QObject::connect(&socket,
                         &QWebSocket::textMessageReceived,
                         &socket,
                         [this](const QString &frame) {
                             messages.push_back(GmcpMessage::fromRawBytes(frame.toUtf8()));
                         });
        socket.open(QUrl{QStringLiteral("ws://127.0.0.1:%1").arg(port)});
    }

    void subscribe()
    {
        socket.sendTextMessage(QStringLiteral(
            R"(Core.Supports.Set ["MMapper.Session 1","MMapper.Input 1","MMapper.Terminal 1"])"));
    }

    void sendCommand(const QString &text)
    {
        QJsonObject obj;
        obj["text"] = text;
        const QByteArray json = QJsonDocument{obj}.toJson(QJsonDocument::Compact);
        socket.sendTextMessage(QStringLiteral("MMapper.Input.Command ") + QString::fromUtf8(json));
    }

    void clear() { messages.clear(); }

    NODISCARD std::optional<QJsonObject> findPayload(
        const std::string_view name, const std::function<bool(const QJsonObject &)> &pred = {}) const
    {
        for (const GmcpMessage &msg : messages) {
            if (msg.getName().getStdStringUtf8() != name || !msg.getJson().has_value()) {
                continue;
            }
            const QJsonObject obj = QJsonDocument::fromJson(msg.getJson()->toQByteArray()).object();
            if (!pred || pred(obj)) {
                return obj;
            }
        }
        return std::nullopt;
    }

    NODISCARD std::optional<QJsonObject> lastPayload(const std::string_view name) const
    {
        for (auto it = messages.rbegin(); it != messages.rend(); ++it) {
            if (it->getName().getStdStringUtf8() == name && it->getJson().has_value()) {
                return QJsonDocument::fromJson(it->getJson()->toQByteArray()).object();
            }
        }
        return std::nullopt;
    }
};

struct NODISCARD ClassicPeer final
{
    VirtualSocket socket;
    QByteArray received;

    explicit ClassicPeer(ConnectionListener &listener)
    {
        QObject::connect(&socket, &QIODevice::readyRead, &socket, [this]() {
            received.append(socket.readAll());
        });
        auto peer = std::make_unique<VirtualSocket>();
        socket.connectToPeer(peer.get());
        listener.startClient(std::move(peer));
    }

    void sendLine(const QByteArray &line) { socket.write(line + "\r\n"); }
    void clear() { received.clear(); }
    void disconnect() { socket.disconnectFromHost(); }
};

struct NODISCARD SharedHarness final
{
    GameObserver observer;
    GameObserver canvasObserver;
    MapData mapData{nullptr};
    Mmapper2PathMachine pathMachine{mapData, nullptr};
    PrespammedPath path{nullptr};
    Mmapper2Group group{nullptr};
    RemoteEdit remoteEdit{nullptr};
    MumeClock clock{getConfig().mumeClock.startEpoch,
                    observer,
                    mumeproto::hostTimerFactory<QTimer>(),
                    nullptr};
    CTimers timers{nullptr};
    TestCanvasHost canvasHost;
    MapCanvas canvas{mapData, canvasObserver, path, group, canvasHost};
    TestHost host;
    TlsMudServer mudServer;
    QPointer<QSslSocket> mudSocket;
    int mudConnections = 0;
    bool mudConnected = false;
    QByteArray receivedByMud;
    std::unique_ptr<ConnectionListener> listener;
    std::unique_ptr<FrontendServer> frontend;

    SharedHarness()
    {
        mudServer.onSocket = [this](QSslSocket &sock) {
            ++mudConnections;
            mudSocket = &sock;
            QObject::connect(&sock, &QSslSocket::encrypted, &sock, [this, &sock]() {
                if (mudSocket == &sock) {
                    mudConnected = true;
                }
            });
            QObject::connect(&sock, &QIODevice::readyRead, &sock, [this, &sock]() {
                receivedByMud.append(sock.readAll());
            });
            QObject::connect(&sock, &QAbstractSocket::disconnected, &sock, [this, &sock]() {
                if (mudSocket == &sock) {
                    mudConnected = false;
                }
                sock.deleteLater();
            });
            sock.startServerEncryption();
        };
        const bool listened = mudServer.listen(QHostAddress::LocalHost, 0);
        assert(listened);
        std::ignore = listened;

        auto &cfg = setConfig();
        cfg.general.mapMode = MapModeEnum::PLAY;
        cfg.connection.remoteServerName = QStringLiteral("127.0.0.1");
        cfg.connection.remotePort = mudServer.serverPort();
        cfg.connection.tlsEncryption = true;
        cfg.connection.proxyConnectionStatus = true;
        cfg.connection.echoFrontendToClient = true;

        listener = std::make_unique<ConnectionListener>(
            mapData, pathMachine, path, group, remoteEdit, clock, timers, canvas, observer, &host);
        frontend = std::make_unique<FrontendServer>(observer, mapData, *listener, &host);
        const bool wsListened = frontend->listen(0);
        assert(wsListened);
        std::ignore = wsListened;
    }

    ~SharedHarness()
    {
        frontend.reset();
        listener.reset();
        if (mudSocket != nullptr) {
            mudSocket->disconnectFromHost();
        }
        mudServer.close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }

    void sendFromMud(const QByteArray &bytes)
    {
        assert(mudSocket != nullptr);
        mudSocket->write(bytes);
        mudSocket->flush();
    }
};

} // namespace

void TestSharedInput::telnetFirstSharedAndEchoTest()
{
    SharedHarness h;

    // 1. Classic client connects first.
    ClassicPeer classic{*h.listener};
    QVERIFY(pumpUntil([&]() { return h.mudConnections == 1 && h.mudConnected; }));

    // 2. Frontend #1 joins -> gets "shared" role.
    FrontendPeer f1{h.frontend->serverPort()};
    QVERIFY(pumpUntil([&]() { return f1.connected; }));
    f1.subscribe();
    QVERIFY(pumpUntil([&]() {
        const auto st = f1.lastPayload("MMapper.Session.State");
        return st.has_value() && st->value("role").toString() == "shared";
    }));

    // 3. Frontend #2 joins -> stays "observing" and its input is refused with "read-only".
    FrontendPeer f2{h.frontend->serverPort()};
    QVERIFY(pumpUntil([&]() { return f2.connected; }));
    f2.subscribe();
    QVERIFY(pumpUntil([&]() {
        const auto st = f2.lastPayload("MMapper.Session.State");
        return st.has_value() && st->value("role").toString() == "observing";
    }));
    f2.clear();
    f2.sendCommand("south");
    QVERIFY(pumpUntil([&]() {
        return f2
            .findPayload("MMapper.Session.Error",
                         [](const QJsonObject &obj) {
                             return obj.value("code").toString() == "read-only";
                         })
            .has_value();
    }));

    // 4. Classic client sends a command -> MUME gets it, frontends get MMapper.Input.Echo (source: telnet).
    h.receivedByMud.clear();
    f1.clear();
    f2.clear();
    classic.sendLine("look");
    QVERIFY(pumpUntil([&]() { return h.receivedByMud.contains("look"); }));
    QVERIFY(pumpUntil([&]() {
        return f1
            .findPayload("MMapper.Input.Echo",
                         [](const QJsonObject &obj) {
                             return obj.value("source").toString() == "telnet"
                                    && obj.value("text").toString() == "look";
                         })
            .has_value();
    }));
    QVERIFY(pumpUntil([&]() {
        return f2
            .findPayload("MMapper.Input.Echo",
                         [](const QJsonObject &obj) {
                             return obj.value("source").toString() == "telnet"
                                    && obj.value("text").toString() == "look";
                         })
            .has_value();
    }));

    // 5. Shared frontend sends a command -> MUME gets it, classic client gets "> north\r\n",
    //    frontends get MMapper.Input.Echo (source: frontend).
    h.receivedByMud.clear();
    classic.clear();
    f1.clear();
    f1.sendCommand("north");
    QVERIFY(pumpUntil([&]() { return h.receivedByMud.contains("north"); }));
    QVERIFY(pumpUntil([&]() { return classic.received.contains("> north\r\n"); }));
    QVERIFY(pumpUntil([&]() {
        return f1
            .findPayload("MMapper.Input.Echo",
                         [](const QJsonObject &obj) {
                             return obj.value("source").toString() == "frontend"
                                    && obj.value("text").toString() == "north";
                         })
            .has_value();
    }));

    // 6. Disabling echoFrontendToClient suppresses "> <cmd>\r\n" to the classic client.
    setConfig().connection.echoFrontendToClient = false;
    h.receivedByMud.clear();
    classic.clear();
    f1.clear();
    f1.sendCommand("east");
    QVERIFY(pumpUntil([&]() { return h.receivedByMud.contains("east"); }));
    QVERIFY(pumpUntil([&]() {
        return f1
            .findPayload("MMapper.Input.Echo",
                         [](const QJsonObject &obj) {
                             return obj.value("source").toString() == "frontend"
                                    && obj.value("text").toString() == "east";
                         })
            .has_value();
    }));
    QVERIFY(!classic.received.contains("> east"));
    setConfig().connection.echoFrontendToClient = true;

    // 7. Password mode (IAC WILL ECHO): text is omitted from MMapper.Input.Echo and NEVER echoed to telnet.
    f1.clear();
    h.sendFromMud(QByteArrayLiteral("\xff\xfb\x01"));
    QVERIFY(pumpUntil([&]() {
        const auto st = f1.lastPayload("MMapper.Session.State");
        return st.has_value() && !st->value("echo").toBool();
    }));

    h.receivedByMud.clear();
    classic.clear();
    f1.clear();
    f1.sendCommand("secret_frontend_pw");
    QVERIFY(pumpUntil([&]() { return h.receivedByMud.contains("secret_frontend_pw"); }));
    QVERIFY(pumpUntil([&]() {
        return f1
            .findPayload("MMapper.Input.Echo",
                         [](const QJsonObject &obj) {
                             return obj.value("source").toString() == "frontend"
                                    && !obj.contains("text");
                         })
            .has_value();
    }));
    QVERIFY(!classic.received.contains("secret_frontend_pw"));
    QVERIFY(!classic.received.contains("> "));

    h.receivedByMud.clear();
    f1.clear();
    classic.sendLine("secret_telnet_pw");
    QVERIFY(pumpUntil([&]() { return h.receivedByMud.contains("secret_telnet_pw"); }));
    QVERIFY(pumpUntil([&]() {
        return f1
            .findPayload("MMapper.Input.Echo",
                         [](const QJsonObject &obj) {
                             return obj.value("source").toString() == "telnet"
                                    && !obj.contains("text");
                         })
            .has_value();
    }));

    // Restore echo (IAC WONT ECHO).
    f1.clear();
    h.sendFromMud(QByteArrayLiteral("\xff\xfc\x01"));
    QVERIFY(pumpUntil([&]() {
        const auto st = f1.lastPayload("MMapper.Session.State");
        return st.has_value() && st->value("echo").toBool();
    }));
}

void TestSharedInput::frontendFirstHandoverAndLastQuitterTest()
{
    SharedHarness h;

    // 1. Frontend #1 connects first -> gets "driving" role and opens MUME connection.
    FrontendPeer f1{h.frontend->serverPort()};
    QVERIFY(pumpUntil([&]() { return f1.connected; }));
    f1.subscribe();
    QVERIFY(pumpUntil([&]() { return h.mudConnections == 1 && h.mudConnected; }));
    QVERIFY(pumpUntil([&]() {
        const auto st = f1.lastPayload("MMapper.Session.State");
        return st.has_value() && st->value("role").toString() == "driving";
    }));

    // Driving frontend sends a command.
    h.receivedByMud.clear();
    f1.clear();
    f1.sendCommand("look");
    QVERIFY(pumpUntil([&]() { return h.receivedByMud.contains("look"); }));
    QVERIFY(pumpUntil([&]() {
        return f1
            .findPayload("MMapper.Input.Echo",
                         [](const QJsonObject &obj) {
                             return obj.value("source").toString() == "frontend"
                                    && obj.value("text").toString() == "look";
                         })
            .has_value();
    }));

    // 2. Classic client #1 joins -> Proxy hands downstream over without dropping MUME,
    //    and frontend transitions from "driving" to "shared".
    f1.clear();
    ClassicPeer classic1{*h.listener};
    QVERIFY(pumpUntil([&]() {
        const auto st = f1.lastPayload("MMapper.Session.State");
        return st.has_value() && st->value("role").toString() == "shared";
    }));
    QCOMPARE(h.mudConnections, 1);
    QVERIFY(h.mudConnected);

    // A second classic client is rejected while classic1 owns the downstream slot.
    ClassicPeer classicRejected{*h.listener};
    QVERIFY(pumpUntil([&]() {
        return classicRejected.received.contains("You can't connect to MMapper more than once!");
    }));
    QCOMPARE(h.mudConnections, 1);
    QVERIFY(h.mudConnected);

    // Both classic1 and shared f1 send commands to the same MUME connection.
    h.receivedByMud.clear();
    classic1.clear();
    f1.clear();
    classic1.sendLine("score");
    QVERIFY(pumpUntil([&]() { return h.receivedByMud.contains("score"); }));
    f1.sendCommand("north");
    QVERIFY(pumpUntil([&]() { return h.receivedByMud.contains("north"); }));
    QVERIFY(pumpUntil([&]() { return classic1.received.contains("> north\r\n"); }));

    // 3. Classic client #1 disconnects while shared frontend is attached ->
    //    downstream hands back to FrontendSession without dropping MUME, role becomes "driving".
    f1.clear();
    classic1.disconnect();
    QVERIFY(pumpUntil([&]() {
        const auto st = f1.lastPayload("MMapper.Session.State");
        return st.has_value() && st->value("role").toString() == "driving";
    }));
    QCOMPARE(h.mudConnections, 1);
    QVERIFY(h.mudConnected);

    h.receivedByMud.clear();
    f1.sendCommand("east");
    QVERIFY(pumpUntil([&]() { return h.receivedByMud.contains("east"); }));

    // 4. Classic client #2 joins -> f1 becomes "shared" again; then f1 disconnects ->
    //    classic client #2 and MUME keep running.
    f1.clear();
    ClassicPeer classic2{*h.listener};
    QVERIFY(pumpUntil([&]() {
        const auto st = f1.lastPayload("MMapper.Session.State");
        return st.has_value() && st->value("role").toString() == "shared";
    }));
    QCOMPARE(h.mudConnections, 1);
    QVERIFY(h.mudConnected);

    f1.socket.close();
    QVERIFY(pumpUntil([&]() { return !f1.connected && h.frontend->clientCount() == 0; }));
    QCOMPARE(h.mudConnections, 1);
    QVERIFY(h.mudConnected);

    h.receivedByMud.clear();
    classic2.sendLine("west");
    QVERIFY(pumpUntil([&]() { return h.receivedByMud.contains("west"); }));

    // 5. Last remaining client (classic2) disconnects -> MUME session ends.
    classic2.disconnect();
    QVERIFY(pumpUntil([&]() { return !h.mudConnected; }));
    QCOMPARE(h.mudConnections, 1);
}

int main(int argc, char **argv)
{
    QTemporaryDir settings;
    const QString profile = settings.filePath(QStringLiteral("shared-input-test.ini"));
    if (!settings.isValid() || !QFile{profile}.open(QIODevice::WriteOnly)) {
        std::fprintf(stderr, "no folder for the test's settings\n");
        return 2;
    }
    qputenv("MMAPPER_PROFILE_PATH", profile.toUtf8());
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app{argc, argv};
    setEnteredMain();
    OpenGLConfig::setBackendType(OpenGLProber::BackendType::GL);

    TestSharedInput tc;
    return QTest::qExec(&tc, argc, argv);
}
