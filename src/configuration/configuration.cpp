// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2019 The MMapper Authors
// Author: Ulf Hermann <ulfonk_mennhar@gmx.de> (Alve)
// Author: Marek Krejza <krejza@gmail.com> (Caligor)
// Author: Nils Schimmelmann <nschimme@gmail.com> (Jahara)

#include "configuration.h"

#include "../global/Charset.h"
#include "../global/utils.h"

#include <cassert>
#include <limits>
#include <mutex>
#include <optional>
#include <thread>

#include <QByteArray>
#include <QChar>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSslSocket>
#include <QString>
#include <QStringList>

namespace { // anonymous
std::thread::id g_thread{};
std::atomic_bool g_config_enteredMain{false};
} // namespace

#define ConstString static constexpr const char *const
ConstString SETTINGS_ORGANIZATION = "MUME";
ConstString OLD_SETTINGS_ORGANIZATION = "Caligor soft";
ConstString SETTINGS_APPLICATION = "MMapper2";
ConstString SETTINGS_FIRST_TIME_KEY = "General/Run first time";

class NODISCARD Settings final
{
private:
    static constexpr const char *const MMAPPER_PROFILE_PATH = "MMAPPER_PROFILE_PATH";

private:
    std::optional<QSettings> m_settings;

private:
    NODISCARD static bool isValid(const QFile &file)
    {
        const QFileInfo info{file};
        return !info.isDir() && info.exists() && info.isReadable() && info.isWritable();
    }

    NODISCARD static bool isValid(const QString &fileName)
    {
        const QFile file{fileName};
        return isValid(file);
    }

    static void tryCopyOldSettings();

private:
    void initSettings();

public:
    DELETE_CTORS_AND_ASSIGN_OPS(Settings);
    Settings() { initSettings(); }
    ~Settings() = default;
    explicit operator QSettings &()
    {
        if (!m_settings) {
            throw std::runtime_error("object does not exist");
        }
        return m_settings.value();
    }
};

void Settings::initSettings()
{
    if (m_settings) {
        throw std::runtime_error("object already exists");
    }

    // NOTE: mutex guards read/write access to g_path from multiple threads,
    // since the static variable can be set to nullptr on spurious failure.
    static std::mutex g_mutex;
    std::lock_guard<std::mutex> lock{g_mutex};

    static auto g_path = qgetenv(MMAPPER_PROFILE_PATH);

    if (g_path != nullptr) {
        // NOTE: QMessageLogger quotes QString by default, but doesn't quote const char*.
        const QString pathString{g_path};

        static std::once_flag attempt_flag;
        std::call_once(attempt_flag, [&pathString] {
            qInfo() << "Attempting to use settings from" << pathString
                    << "(specified by environment variable" << QString{MMAPPER_PROFILE_PATH}
                    << ")...";
        });

        if (!isValid(pathString)) {
            qWarning() << "Falling back to default settings path because" << pathString
                       << "is not a writable file.";
            g_path = nullptr;
        } else {
            try {
                m_settings.emplace(pathString, QSettings::IniFormat);
            } catch (...) {
                qInfo() << "Exception loading settings for " << pathString
                        << "; falling back to default settings...";
                g_path = nullptr;
            }
        }
    }

    if (!m_settings) {
        tryCopyOldSettings();
        m_settings.emplace(SETTINGS_ORGANIZATION, SETTINGS_APPLICATION);
    }

    static std::once_flag success_flag;
    std::call_once(success_flag, [this] {
        auto &&info = qInfo();
        info << "Using settings from" << QString{static_cast<QSettings &>(*this).fileName()};
        if (g_path == nullptr) {
            info << "(Hint: Environment variable" << QString{MMAPPER_PROFILE_PATH}
                 << "overrides the default).";
        } else {
            info << ".";
        }
    });
}

QString getSettingsFileName()
{
    Settings settings;
    return static_cast<QSettings &>(settings).fileName();
}

//
// NOTES:
//
// * Avoiding using global QSettings& getSettings() because the QSettings object
//   maintains some state, so it's better to construct a new one each time.
//
// * Declaring an object via macro instead of just calling a function is necessary
//   because we have two object construction paths, and we attempt to access the
//   value after its construction, so we can't use RVO to avoid copy/move
//   construction of the QSettings object.
//
// * Using a separate reference because macros use "conf.beginGroup()", but
//   "operator T&" is never selected when used with (non-existent) "operator.".
//   Instead, we could use "conf->beginGroup()" with "QSettings* operator->()"
//   to avoid needing to declare a QSettings& reference.

#define SETTINGS(conf) \
    Settings settings; \
    QSettings &conf = static_cast<QSettings &>(settings)

ConstString GRP_ACCOUNT = "Account";
ConstString GRP_CONNECTION = "Connection";
ConstString GRP_GENERAL = "General";
ConstString GRP_MUME_CLOCK = "Mume Clock";
ConstString GRP_PARSER = "Parser";

Configuration::Configuration()
{
    read(); // read the settings or set them to the default values
}

ConstString KEY_ACCOUNT_NAME = "account name";
ConstString KEY_ACCOUNT_PASSWORD = "account password";
ConstString KEY_CHARACTER_ENCODING = "Character encoding";
ConstString KEY_COMMAND_PREFIX_CHAR = "Command prefix character";
ConstString KEY_EMOJI_ENCODE = "encode emoji";
ConstString KEY_EMOJI_DECODE = "decode emoji";
ConstString KEY_PROXY_LOCAL_PORT = "Local port number";
ConstString KEY_MUME_START_EPOCH = "Mume start epoch";
ConstString KEY_PROXY_CONNECTION_STATUS = "Proxy connection status";
ConstString KEY_PROXY_LISTENS_ON_ANY_INTERFACE = "Proxy listens on any interface";
ConstString KEY_FRONTEND_ENABLED = "Frontend protocol enabled";
ConstString KEY_FRONTEND_PORT = "Frontend protocol port";
ConstString KEY_MUME_REMOTE_PORT = "Remote port number";
ConstString KEY_REMEMBER_LOGIN = "remember login";
ConstString KEY_SERVER_NAME = "Server name";
ConstString KEY_TLS_ENCRYPTION = "TLS encryption";

void Settings::tryCopyOldSettings()
{
    QSettings sNew(SETTINGS_ORGANIZATION, SETTINGS_APPLICATION);
    if (!sNew.allKeys().contains(SETTINGS_FIRST_TIME_KEY)) {
        const QSettings sOld(OLD_SETTINGS_ORGANIZATION, SETTINGS_APPLICATION);
        if (!sOld.allKeys().isEmpty()) {
            qInfo() << "Copying old config" << sOld.fileName() << "to" << sNew.fileName() << "...";
            for (const QString &key : sOld.allKeys()) {
                sNew.setValue(key, sOld.value(key));
            }
        }
    }
    // News 2340, changing domain from fire.pvv.org to mume.org:
    sNew.beginGroup(GRP_CONNECTION);
    if (sNew.value(KEY_SERVER_NAME, "").toString().contains("pvv.org")) {
        sNew.setValue(KEY_SERVER_NAME, "mume.org");
    }
    sNew.endGroup();
}

NODISCARD static bool isValidCharacterEncoding(const CharacterEncodingEnum encoding)
{
    switch (encoding) {
    case CharacterEncodingEnum::ASCII:
    case CharacterEncodingEnum::LATIN1:
    case CharacterEncodingEnum::UTF8:
        return true;
    }
    return false;
}

NODISCARD static CharacterEncodingEnum sanitizeCharacterEncoding(const uint32_t input)
{
    const auto encoding = static_cast<CharacterEncodingEnum>(input);
    if (isValidCharacterEncoding(encoding)) {
        return encoding;
    }

    qWarning() << "invalid CharacterEncodingEnum:" << input;
    return CharacterEncodingEnum::LATIN1;
}

NODISCARD static uint16_t sanitizeUint16(const int input, const uint16_t defaultValue)
{
    static constexpr const auto MIN = static_cast<int>(std::numeric_limits<uint16_t>::min());
    static constexpr const auto MAX = static_cast<int>(std::numeric_limits<uint16_t>::max());

    if (isClamped(input, MIN, MAX)) {
        return static_cast<uint16_t>(input);
    }

    qWarning() << "invalid uint16: " << input;
    return defaultValue;
}

#define GROUP_CALLBACK(callback, name, ref) \
    do { \
        conf.beginGroup(name); \
        ref.callback(conf); \
        conf.endGroup(); \
    } while (false)

void Configuration::read()
{
    if (IS_DEBUG_BUILD) {
        qDebug() << "Reading configuration.";
    }
    SETTINGS(conf);
    readFrom(conf);
}

void Configuration::write() const
{
    if (IS_DEBUG_BUILD) {
        qDebug() << "Writing configuration.";
    }
    SETTINGS(conf);
    writeTo(conf);
}

void Configuration::readFrom(QSettings &conf)
{
    GROUP_CALLBACK(read, GRP_GENERAL, general);
    GROUP_CALLBACK(read, GRP_CONNECTION, connection);
    GROUP_CALLBACK(read, GRP_ACCOUNT, account);
    GROUP_CALLBACK(read, GRP_PARSER, parser);
    GROUP_CALLBACK(read, GRP_MUME_CLOCK, mumeClock);
}

void Configuration::writeTo(QSettings &conf) const
{
    // Only what MMapper changes while it runs: the command prefix (_set prefix), the remembered
    // login (MMapper.Session.RememberLogin) and the clock's epoch. The connection settings are
    // only read, so that a command-line override is never saved; nothing else in the file is
    // touched, so the settings MMapper's other builds keep there stay as they are.
    GROUP_CALLBACK(write, GRP_ACCOUNT, account);
    GROUP_CALLBACK(write, GRP_PARSER, parser);
    GROUP_CALLBACK(write, GRP_MUME_CLOCK, mumeClock);
}

#undef GROUP_CALLBACK

void Configuration::GeneralSettings::read(const QSettings &conf)
{
    characterEncoding = sanitizeCharacterEncoding(
        conf.value(KEY_CHARACTER_ENCODING, static_cast<uint32_t>(CharacterEncodingEnum::LATIN1))
            .toUInt());
}

void Configuration::ConnectionSettings::read(const QSettings &conf)
{
    static constexpr const int DEFAULT_PORT = 4242;

    remoteServerName = conf.value(KEY_SERVER_NAME, "mume.org").toString();
    remotePort = sanitizeUint16(conf.value(KEY_MUME_REMOTE_PORT, DEFAULT_PORT).toInt(),
                                static_cast<uint16_t>(DEFAULT_PORT));
    localPort = sanitizeUint16(conf.value(KEY_PROXY_LOCAL_PORT, DEFAULT_PORT).toInt(),
                               static_cast<uint16_t>(DEFAULT_PORT));
#ifndef Q_OS_WASM
    // REVISIT: This should be true if WebSocket mode is enabled?
    tlsEncryption = QSslSocket::supportsSsl() ? conf.value(KEY_TLS_ENCRYPTION, true).toBool()
                                              : false;
#else
    tlsEncryption = true;
#endif
    proxyConnectionStatus = conf.value(KEY_PROXY_CONNECTION_STATUS, false).toBool();
    proxyListensOnAnyInterface = conf.value(KEY_PROXY_LISTENS_ON_ANY_INTERFACE, false).toBool();

    static constexpr const int DEFAULT_FRONTEND_PORT = 4243;
    frontendEnabled = conf.value(KEY_FRONTEND_ENABLED, false).toBool();
    frontendPort = sanitizeUint16(conf.value(KEY_FRONTEND_PORT, DEFAULT_FRONTEND_PORT).toInt(),
                                  static_cast<uint16_t>(DEFAULT_FRONTEND_PORT));
}

void Configuration::AccountSettings::read(const QSettings &conf)
{
    accountName = conf.value(KEY_ACCOUNT_NAME, "").toString();
    accountPassword = conf.value(KEY_ACCOUNT_PASSWORD, false).toBool();
    rememberLogin = NO_QTKEYCHAIN ? false : conf.value(KEY_REMEMBER_LOGIN, false).toBool();
}

void Configuration::ParserSettings::read(const QSettings &conf)
{
    prefixChar = mmqt::toLatin1(
        conf.value(KEY_COMMAND_PREFIX_CHAR, QChar::fromLatin1(char_consts::C_UNDERSCORE)).toChar());
    encodeEmoji = conf.value(KEY_EMOJI_ENCODE, true).toBool();
    decodeEmoji = conf.value(KEY_EMOJI_DECODE, true).toBool();
}

void Configuration::MumeClockSettings::read(const QSettings &conf)
{
    // NOTE: old values might be stored as int32
    startEpoch = conf.value(KEY_MUME_START_EPOCH, 1517443173).toLongLong();
}

void Configuration::AccountSettings::write(QSettings &conf) const
{
    conf.setValue(KEY_ACCOUNT_NAME, accountName);
    conf.setValue(KEY_ACCOUNT_PASSWORD, accountPassword);
    conf.setValue(KEY_REMEMBER_LOGIN, rememberLogin);
}

void Configuration::ParserSettings::write(QSettings &conf) const
{
    conf.setValue(KEY_COMMAND_PREFIX_CHAR, QChar::fromLatin1(prefixChar));
    conf.setValue(KEY_EMOJI_ENCODE, encodeEmoji);
    conf.setValue(KEY_EMOJI_DECODE, decodeEmoji);
}

void Configuration::MumeClockSettings::write(QSettings &conf) const
{
    // Note: There's no QVariant(int64_t) constructor.
    conf.setValue(KEY_MUME_START_EPOCH, static_cast<qlonglong>(startEpoch));
}

void setEnteredMain()
{
    g_thread = std::this_thread::get_id();
    g_config_enteredMain = true;
}

Configuration &setConfig()
{
    assert(g_config_enteredMain);
    assert(g_thread == std::this_thread::get_id());
    static Configuration conf;
    return conf;
}

const Configuration &getConfig()
{
    return setConfig();
}
