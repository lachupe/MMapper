#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 The MMapper Authors

#include "../src/global/macros.h"

#include <QObject>

class NODISCARD_QOBJECT TestSharedInput final : public QObject
{
    Q_OBJECT

public:
    TestSharedInput() = default;
    ~TestSharedInput() override = default;

private Q_SLOTS:
    void telnetFirstSharedAndEchoTest();
    void frontendFirstHandoverAndLastQuitterTest();
};
