#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2019 The MMapper Authors

#include "../src/global/macros.h"

#include <QObject>

/// The GUI's own part of the clock: the strings of the clock widget. MumeClock and MumeMoment
/// are indemma-libs' (mumeproto), tested there (mumeproto/tests/TestClock).
class NODISCARD_QOBJECT TestClock final : public QObject
{
    Q_OBJECT

public:
    TestClock();
    ~TestClock() final;

private Q_SLOTS:
    void clockStringsTest();
};
