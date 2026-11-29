// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2019 The MMapper Authors
// Author: Ulf Hermann <ulfonk_mennhar@gmx.de> (Alve)
// Author: Marek Krejza <krejza@gmail.com> (Caligor)
// Author: Nils Schimmelmann <nschimme@gmail.com> (Jahara)

#include "configuration.h"

#include <atomic>
#include <cassert>
#include <thread>

#include <QSslSocket>

namespace { // anonymous
std::thread::id g_thread{};
std::atomic_bool g_config_enteredMain{false};
} // namespace

Configuration::Configuration()
{
#ifndef Q_OS_WASM
    // REVISIT: This should be true if WebSocket mode is enabled?
    connection.tlsEncryption = QSslSocket::supportsSsl();
#else
    connection.tlsEncryption = true;
#endif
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
