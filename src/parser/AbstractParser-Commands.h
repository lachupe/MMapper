#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2019 The MMapper Authors
// Author: Nils Schimmelmann <nschimme@gmail.com> (Jahara)

#include "Abbrev.h"
#include "DoorAction.h"

#include <QByteArray>

extern const Abbrev cmdHelp;
extern const Abbrev cmdSet;
extern const Abbrev cmdTime;

NODISCARD QByteArray getCommandName(DoorActionEnum action);
NODISCARD Abbrev getParserCommandName(DoorActionEnum action);
