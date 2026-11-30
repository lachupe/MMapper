// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 The MMapper Authors
#pragma once

// The JSON helpers every frontend message builder shares (ARCH.29). Those both builds share are mumeproto's
// (mumeproto/FrontendJson.h); how a package names a room is this build's own.

#include "../global/TextUtils.h"
#include "../global/macros.h"
#include "../map/RoomHandle.h"
#include "mumeproto/FrontendJson.h"
#include "mumeproto/GmcpMessage.h"

#include <cstdint>
#include <optional>

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>

namespace frontend_json {

/// How every package names a room (ARCH.12): MMapper's id in its map file, always, and MUME's own where the game
/// supplied one -- omitted rather than zeroed, so that a client can tell "unknown" from a legitimate id. The
/// session-local `id` is deliberately not part of it, and the fingerprint is added where a package carries it
/// (MMapper.Map.Position).
///
/// Where the object goes is each package's own and unchanged: its top level for MMapper.Map.Position and
/// MMapper.Room.Contents (putRoomRef()), `room` for MMapper.Weather.Ground, and an exit's entry for the room it
/// leads to. MMapper.Room.Door and MMapper.Room.Look carry a bare `room` number of the parser, not a RoomHandle.
NODISCARD inline QJsonObject roomRef(const RoomHandle &room)
{
    QJsonObject ref;
    ref["externalId"] = static_cast<qint64>(room.getIdExternal().asUint32());
    if (const ServerRoomId serverId = room.getServerId(); serverId != INVALID_SERVER_ROOMID) {
        ref["serverId"] = static_cast<qint64>(serverId.asUint32());
    }
    return ref;
}

/// roomRef(room)'s keys written into `obj`.
inline void putRoomRef(QJsonObject &obj, const RoomHandle &room)
{
    const QJsonObject ref = roomRef(room);
    for (auto it = ref.begin(); it != ref.end(); ++it) {
        obj.insert(it.key(), it.value());
    }
}

} // namespace frontend_json
