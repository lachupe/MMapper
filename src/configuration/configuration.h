#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2019 The MMapper Authors
// Author: Ulf Hermann <ulfonk_mennhar@gmx.de> (Alve)
// Author: Marek Krejza <krejza@gmail.com> (Caligor)
// Author: Nils Schimmelmann <nschimme@gmail.com> (Jahara)

#include "../global/ConfigConsts-Computed.h"
#include "../global/ConfigConsts.h"
#include "../global/ConfigEnums.h"
#include "../global/Consts.h"
#include "../global/RuleOf5.h"

#include <cstdint>

#include <QSettings>
#include <QString>

#define SUBGROUP() \
    friend class Configuration; \
    void read(const QSettings &conf); \
    void write(QSettings &conf) const

/// MMapper's settings, read from the same file and with the same keys as MMapper's other builds
/// (see getSettingsFileName()). Only the settings the core backend uses are here.
class NODISCARD Configuration final
{
public:
    void read();
    /// Writes the settings the backend changes while it runs (see writeTo()).
    void write() const;

    void readFrom(QSettings &conf);
    void writeTo(QSettings &conf) const;

public:
    struct NODISCARD GeneralSettings final
    {
        CharacterEncodingEnum characterEncoding = CharacterEncodingEnum::LATIN1;

    private:
        void read(const QSettings &conf);
        friend class Configuration;
    } general;

    struct NODISCARD ConnectionSettings final
    {
        QString remoteServerName; /// Remote host and port settings
        uint16_t remotePort = 0u;
        uint16_t localPort = 0u; /// Port to bind to on local machine
        bool tlsEncryption = false;
        bool proxyConnectionStatus = false;
        bool proxyListensOnAnyInterface = false;
        /// The frontend protocol endpoint (loopback WebSocket); off by default.
        bool frontendEnabled = false;
        uint16_t frontendPort = 0u;

    private:
        void read(const QSettings &conf);
        friend class Configuration;
    } connection;

    struct NODISCARD ParserSettings final
    {
        char prefixChar = char_consts::C_UNDERSCORE;
        bool encodeEmoji = true;
        bool decodeEmoji = true;

    private:
        SUBGROUP();
    } parser;

    struct NODISCARD AccountSettings final
    {
        QString accountName;
        bool accountPassword = false;
        bool rememberLogin = false;

    private:
        SUBGROUP();
    } account;

    struct NODISCARD MumeClockSettings final
    {
        int64_t startEpoch = 0;

    private:
        SUBGROUP();
    } mumeClock;

public:
    DELETE_CTORS_AND_ASSIGN_OPS(Configuration);

private:
    Configuration();
    friend Configuration &setConfig();
};

#undef SUBGROUP

/// Must be called before you can call setConfig() or getConfig().
/// Please don't try to cheat it. Only call this function from main().
void setEnteredMain();
/// Returns a reference to the application configuration object.
NODISCARD Configuration &setConfig();
NODISCARD const Configuration &getConfig();
/// The file MMapper's settings are read from and written to: the profile given by
/// MMAPPER_PROFILE_PATH, or QSettings' own place (on Windows, the registry's path).
NODISCARD QString getSettingsFileName();
