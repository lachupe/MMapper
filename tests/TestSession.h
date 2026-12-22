#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 The MMapper Authors

#include "../src/global/macros.h"

#include <QObject>

class NODISCARD_QOBJECT TestSession final : public QObject
{
    Q_OBJECT

public:
    TestSession();
    ~TestSession() final;

private Q_SLOTS:
    void echoTest();
    void positionTest();
    void mapperKeepsItsRoomTest();
    void logTest();
    void markupTest();
    void rentOfferTest();
    void roomExitsInHiddenReadTest();
    void colouredTellInQuietTest();
    void mapperCommandTest();
    void retireTest();
    void unnamedActionTest();
};
