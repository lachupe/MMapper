#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2019 The MMapper Authors
// Author: Nils Schimmelmann <nschimme@gmail.com> (Jahara)

#include "../global/macros.h"

NODISCARD bool isValidPrefix(char c);

template<typename T>
void send_ok(T &os)
{
    // Note: MUME uses "Ok." rahter than "OK."
    os << "Ok.\n";
}
