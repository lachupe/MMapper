#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2019 The MMapper Authors

#include "GmcpModule.h"

class GmcpMessage;
class Proxy;

class NODISCARD ProxyMudConnectionApi final
{
private:
    Proxy &m_proxy;

public:
    explicit ProxyMudConnectionApi(Proxy &proxy)
        : m_proxy{proxy}
    {}

public:
    NODISCARD bool isConnected() const;
    void connectToMud();
    void disconnectFromMud();
};
