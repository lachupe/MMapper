// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 The MMapper Authors

#include "SessionCore.h"

#include "../external/indemma-libs/mumecore/src/core/MumeCore.h"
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
#include "../src/proxy/connectionlistener.h"
#include "../src/timers/CTimers.h"
#include "mumeproto/HostTimer.h"
#include "mumeproto/gameobserver.h"
#include "mumeproto/mumeclock.h"

#include <cstdio>
#include <cstdlib>
#include <functional>
#include <utility>

#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/x509.h>

#include <QApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QSslCertificate>
#include <QSslConfiguration>
#include <QSslKey>
#include <QSslSocket>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QUrl>
#include <QWebSocket>
#include <QWebSocketServer>

namespace {

const QByteArray TIMING_MARK_REQUEST = QByteArrayLiteral("\xff\xfd\x06");
const QByteArray TIMING_MARK_REPLY = QByteArrayLiteral("\xff\xfb\x06");
constexpr int PATIENCE_MS = 20000;
constexpr int64_t CLOCK_TICK_MS = 1000;

void pumpUntil(const char *const what, const std::function<bool()> &done)
{
    QElapsedTimer clock;
    clock.start();
    while (!done()) {
        QCoreApplication::processEvents(QEventLoop::AllEvents | QEventLoop::WaitForMoreEvents, 20);
        if (clock.elapsed() > PATIENCE_MS) {
            std::fprintf(stderr, "gave up waiting for %s\n", what);
            std::exit(2);
        }
    }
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

class NODISCARD MumeServer final : public QTcpServer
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

class NODISCARD SessionHost final : public QObject, public ProxyHost
{
private:
    mutable HotkeyManager m_hotkeys;

private:
    void virt_log(const QString & /*mod*/, const QString & /*msg*/) final {}
    void virt_setMode(MapModeEnum /*mode*/) final {}
    HotkeyManager &virt_getHotkeyManager() const final { return m_hotkeys; }
    QObject &virt_asQObject() final { return *this; }
};

class NODISCARD CanvasHost final : public MapCanvasHost
{
private:
    void virt_requestCanvasUpdate() final {}
    qreal virt_hostDevicePixelRatio() const final { return 1.0; }
    qreal virt_hostLogicalDpi() const final { return 96.0; }
    QSize virt_hostSize() const final { return QSize{640, 480}; }
    void virt_setHostCursor(Qt::CursorShape /*shape*/) final {}
};

class NODISCARD TickedTimer final : public mumeproto::HostTimer
{
private:
    std::function<void()> &m_due;

public:
    TickedTimer(std::function<void()> &due, std::function<void()> onTimeout)
        : m_due{due}
    {
        m_due = std::move(onTimeout);
    }
    ~TickedTimer() final { m_due = nullptr; }

    void start(int /*ms*/) final {}
    void stop() final {}
};

MapData *g_mapData = nullptr;
PrespammedPath *g_path = nullptr;

} // namespace

void enterSessionTest(int &argc, char **const argv)
{
    if (qApp != nullptr) {
        return;
    }
    static QTemporaryDir settings;
    const QString profile = settings.filePath(QStringLiteral("session-test.ini"));
    if (!settings.isValid() || !QFile{profile}.open(QIODevice::WriteOnly)) {
        std::fprintf(stderr, "no folder for the test's settings\n");
        std::exit(2);
    }
    qputenv("MMAPPER_PROFILE_PATH", profile.toUtf8());
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static QApplication app{argc, argv};
    setEnteredMain();
    OpenGLConfig::setBackendType(OpenGLProber::BackendType::GL);
}

MapData &sessionMapData()
{
    return deref(g_mapData);
}

PrespammedPath &sessionPath()
{
    return deref(g_path);
}

namespace mmapper {

struct MumeCore::Impl final
{
    GameObserver observer;
    GameObserver canvasObserver;
    std::function<void()> clockTick;
    std::optional<int64_t> clockTicked;
    MapData mapData{nullptr};
    Mmapper2PathMachine pathMachine{mapData, nullptr};
    PrespammedPath path{nullptr};
    Mmapper2Group group{nullptr};
    RemoteEdit remoteEdit{nullptr};
    MumeClock clock{getConfig().mumeClock.startEpoch,
                    observer,
                    [this](
                        std::function<void()> onTimeout) -> std::unique_ptr<mumeproto::HostTimer> {
                        return std::make_unique<TickedTimer>(clockTick, std::move(onTimeout));
                    },
                    nullptr};
    CTimers timers{nullptr};
    CanvasHost canvasHost;
    MapCanvas canvas{mapData, canvasObserver, path, group, canvasHost};
    SessionHost host;
    MumeServer mume;
    QPointer<QSslSocket> link;
    std::unique_ptr<ConnectionListener> listener;
    std::unique_ptr<FrontendServer> frontend;
    std::unique_ptr<QWebSocket> peer;
    Signal2Lifetime lifetime;

    QByteArray toMud;
    std::vector<Package> packages;
    bool mumeAnswers = false;
    int connects = 0;
    int disconnects = 0;
    int marks = 0;
    int pongs = 0;

    Impl()
    {
        g_mapData = &mapData;
        g_path = &path;
        observer.sig2_connected.connect(lifetime, [this]() { ++connects; });
        observer.sig2_disconnected.connect(lifetime, [this]() { ++disconnects; });
        mume.onSocket = [this](QSslSocket &socket) {
            link = &socket;
            QObject::connect(&socket, &QIODevice::readyRead, &socket, [this, &socket]() {
                receive(socket);
            });
            QObject::connect(&socket, &QAbstractSocket::errorOccurred, &socket, [&socket]() {
                if (socket.error() != QAbstractSocket::RemoteHostClosedError) {
                    std::fprintf(stderr, "MUME's side: %s\n", qPrintable(socket.errorString()));
                }
            });
            answer();
        };
        if (!mume.listen(QHostAddress::LocalHost)) {
            std::exit(2);
        }
        auto &connection = setConfig().connection;
        connection.remoteServerName = QStringLiteral("127.0.0.1");
        connection.remotePort = mume.serverPort();
        connection.proxyConnectionStatus = false;

        listener = std::make_unique<ConnectionListener>(
            mapData, pathMachine, path, group, remoteEdit, clock, timers, canvas, observer, &host);
        frontend = std::make_unique<FrontendServer>(observer, mapData, *listener, nullptr);
        frontend->setClock(clock);
        QObject::connect(&pathMachine,
                         &Mmapper2PathMachine::sig_playerMoved,
                         &mapData,
                         [this](const RoomId id) { mapData.setRoom(id); });
        QObject::connect(&pathMachine,
                         &Mmapper2PathMachine::sig_playerMoved,
                         frontend.get(),
                         &FrontendServer::onPlayerMoved);
        if (!frontend->listen(0)) {
            std::exit(2);
        }

        peer = std::make_unique<QWebSocket>();
        QObject::connect(peer.get(),
                         &QWebSocket::textMessageReceived,
                         peer.get(),
                         [this](const QString &frame) {
                             const qsizetype space = frame.indexOf(QLatin1Char(' '));
                             packages.push_back(Package{frame.left(space).toStdString(),
                                                        space < 0
                                                            ? std::string{}
                                                            : frame.mid(space + 1).toStdString()});
                         });
        QObject::connect(peer.get(), &QWebSocket::pong, peer.get(), [this]() { ++pongs; });
        const auto *const server = frontend->findChild<QWebSocketServer *>();
        peer->open(QUrl{QStringLiteral("ws://127.0.0.1:%1").arg(deref(server).serverPort())});
        pumpUntil("the frontend's connection",
                  [this]() { return peer->state() == QAbstractSocket::ConnectedState; });
        syncFrontend();
    }

    ~Impl()
    {
        peer->close();
        pumpUntil("the frontend to hang up", [this]() {
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
            return peer->state() == QAbstractSocket::UnconnectedState && !listener->hasClient();
        });
        frontend.reset();
        listener.reset();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        g_mapData = nullptr;
        g_path = nullptr;
    }

    DELETE_CTORS_AND_ASSIGN_OPS(Impl);

    void answer()
    {
        if (mumeAnswers && link != nullptr && link->mode() == QSslSocket::UnencryptedMode) {
            link->startServerEncryption();
        }
    }

    void receive(QSslSocket &socket)
    {
        if (!socket.isEncrypted()) {
            return;
        }
        toMud += socket.readAll();
        for (qsizetype at = toMud.indexOf(TIMING_MARK_REPLY); at >= 0;
             at = toMud.indexOf(TIMING_MARK_REPLY)) {
            toMud.remove(at, TIMING_MARK_REPLY.size());
            ++marks;
        }
    }

    NODISCARD bool linked() const { return link != nullptr && link->isEncrypted(); }

    void syncFrontend()
    {
        const int wanted = pongs + 1;
        peer->ping();
        pumpUntil("the frontend", [this, wanted]() { return pongs >= wanted; });
        for (int i = 0; i < 3; ++i) {
            QCoreApplication::processEvents();
        }
    }

    void send(const QByteArray &bytes)
    {
        const int wanted = marks + 1;
        link->write(bytes + TIMING_MARK_REQUEST);
        pumpUntil("MMapper to read MUME's text", [this, wanted]() { return marks >= wanted; });
    }

    void sync()
    {
        syncFrontend();
        if (linked()) {
            send({});
            syncFrontend();
        }
    }

    void sendFrame(const QString &frame)
    {
        peer->sendTextMessage(frame);
        sync();
    }
};

MumeCore::MumeCore()
{
    static int argc = 1;
    static char name[] = "session";
    static char *argv[] = {name, nullptr};
    enterSessionTest(argc, argv);
    m_impl = std::make_unique<Impl>();
}

MumeCore::~MumeCore() = default;

void MumeCore::connected()
{
    Impl &impl = *m_impl;
    const int wanted = impl.connects + 1;
    impl.mumeAnswers = true;
    if (impl.connects == 0) {
        pumpUntil("MMapper's first attempt", [&impl]() { return impl.link != nullptr; });
        impl.answer();
    } else {
        impl.peer->sendTextMessage(QStringLiteral(R"(MMapper.Input.Command {"text":"%1connect"})")
                                       .arg(QLatin1Char(getConfig().parser.prefixChar)));
    }
    pumpUntil("MMapper to connect", [&impl, wanted]() {
        return impl.connects >= wanted && impl.link != nullptr && impl.link->isEncrypted();
    });
    impl.sync();
}

void MumeCore::disconnected()
{
    Impl &impl = *m_impl;
    const int wanted = impl.disconnects + 1;
    impl.link->disconnectFromHost();
    pumpUntil("MMapper to notice", [&impl, wanted]() { return impl.disconnects >= wanted; });
    impl.link->deleteLater();
    impl.link.clear();
    impl.sync();
}

void MumeCore::connectionFailed(const std::string_view /*reason*/)
{
    std::fprintf(stderr, "a failing connection is not simulated\n");
    std::exit(2);
}

void MumeCore::feedFromMud(const std::string_view bytes)
{
    m_impl->send(QByteArray{bytes.data(), static_cast<qsizetype>(bytes.size())});
    m_impl->sync();
}

std::string MumeCore::takeToMud()
{
    return std::exchange(m_impl->toMud, {}).toStdString();
}

bool MumeCore::takeCloseRequest()
{
    return false;
}

void MumeCore::sendFromFrontend(const std::string_view name, const std::string_view json)
{
    QString frame = QString::fromUtf8(name.data(), static_cast<qsizetype>(name.size()));
    if (!json.empty()) {
        frame += QLatin1Char(' ')
                 + QString::fromUtf8(json.data(), static_cast<qsizetype>(json.size()));
    }
    m_impl->sendFrame(frame);
}

void MumeCore::typeLine(const std::string_view line)
{
    QJsonObject payload;
    payload.insert("text", QString::fromUtf8(line.data(), static_cast<qsizetype>(line.size())));
    sendFromFrontend("MMapper.Input.Command",
                     QJsonDocument{payload}.toJson(QJsonDocument::Compact).toStdString());
}

std::vector<MumeCore::Package> MumeCore::takePackages()
{
    return std::exchange(m_impl->packages, {});
}

void MumeCore::tick(const int64_t nowMs)
{
    Impl &impl = *m_impl;
    if (!impl.clockTicked.has_value()) {
        impl.clockTicked = nowMs;
    } else if (nowMs - *impl.clockTicked >= CLOCK_TICK_MS && impl.clockTick) {
        impl.clockTicked = nowMs;
        impl.clockTick();
        impl.syncFrontend();
    }
}

std::optional<int64_t> MumeCore::nextTimerDueMs() const
{
    return std::nullopt;
}

bool MumeCore::loadSyncMap(std::string_view /*path*/, std::string * /*error*/)
{
    return false;
}

std::vector<std::string> MumeCore::takeLog()
{
    return {};
}

} // namespace mmapper
