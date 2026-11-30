// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2019 The MMapper Authors

#include "testclock.h"

#include "../src/clock/ClockStrings.h"
#include "../src/configuration/configuration.h"
#include "mumeproto/mumemoment.h"

#include <QtTest/QtTest>

TestClock::TestClock()
{
    setEnteredMain();
}

TestClock::~TestClock() = default;

void TestClock::clockStringsTest()
{
    // Spot-check a couple of enum -> string mappings used by
    // MumeClockWidget (see ClockStrings.h/.cpp).
    QCOMPARE(clockstrings::moonPhaseEmoji(MumeMoonPhaseEnum::FULL_MOON),
             QString::fromUtf8("\xF0\x9F\x8C\x95"));
    QCOMPARE(clockstrings::moonPhaseEmoji(MumeMoonPhaseEnum::UNKNOWN), QString());

    QCOMPARE(clockstrings::seasonText(MumeSeasonEnum::WINTER), QStringLiteral("Winter"));
    QCOMPARE(clockstrings::seasonText(MumeSeasonEnum::UNKNOWN), QString());

    QCOMPARE(clockstrings::weatherEmoji(PromptWeatherEnum::RAIN),
             QString::fromUtf8("\xF0\x9F\x8C\xA7"));
    QCOMPARE(clockstrings::weatherTooltip(PromptWeatherEnum::RAIN), QStringLiteral("Rainy"));
    QCOMPARE(clockstrings::weatherEmoji(PromptWeatherEnum::NICE), QString());
    QCOMPARE(clockstrings::weatherTooltip(PromptWeatherEnum::NICE), QString());

    QCOMPARE(clockstrings::fogEmoji(PromptFogEnum::HEAVY_FOG),
             QString::fromUtf8("\xF0\x9F\x8C\xAB\xF0\x9F\x8C\xAB"));
    QCOMPARE(clockstrings::fogTooltip(PromptFogEnum::HEAVY_FOG), QStringLiteral("Heavy Fog"));
    QCOMPARE(clockstrings::fogEmoji(PromptFogEnum::NO_FOG), QString());
}

QTEST_MAIN(TestClock)
