#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 The MMapper Authors

#include "../global/macros.h"
#include "mumeproto/Host.h"

class RoomHandle;

namespace frontend_host {

/// The room as mumeproto's packages send it (mumeproto/Host.h), all of it from MMapper's map:
/// MUME's id where the map has one, the map's own ids, name, area, terrain, riding, the room's
/// fingerprint and grid position, and each exit the room has (exitIsExit()), with the room it
/// leads to (the lowest externalId of the mapped ones), riding into that room, and the door flag
/// HIDDEN, which the map keeps from MUME's GMCP flag "hidden".
NODISCARD mumeproto::HostRoom hostRoom(const RoomHandle &room);

} // namespace frontend_host
