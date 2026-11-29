#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 The MMapper Authors

#include "../global/EnumIndexedArray.h"
#include "../global/macros.h"
#include "../map/ExitDirection.h"
#include "../map/mmapper2room.h"
#include "../map/roomid.h"

#include <QString>

/// One exit of the room as MUME's Room.Info lists it.
struct NODISCARD RoomInfoExit final
{
    bool exists = false;
    /// MUME flags it "hidden": the player found it, but it is not on the obvious exits.
    bool hidden = false;
    /// MUME's id of the room it leads to, where Room.Info says.
    ServerRoomId to = INVALID_SERVER_ROOMID;
};
using RoomInfoExits = EnumIndexedArray<RoomInfoExit, ExitDirEnum, NUM_EXITS>;

/// Where MUME says the player is, at the end of a room display: MUME's own room id and what
/// Room.Info and the room display gave. MMapper.Map.Position publishes it as it is; nothing in
/// it comes from a map.
struct NODISCARD RoomPosition final
{
    ServerRoomId serverId = INVALID_SERVER_ROOMID;
    QString name;
    QString area;
    RoomTerrainEnum terrain = RoomTerrainEnum::UNDEFINED;
    RoomInfoExits exits{};
};
