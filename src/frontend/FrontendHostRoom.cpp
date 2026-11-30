// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 The MMapper Authors

#include "FrontendHostRoom.h"

#include "../map/ExitDirection.h"
#include "../map/Map.h"
#include "../map/RawExit.h"
#include "../map/RoomFingerprint.h"
#include "../map/RoomHandle.h"
#include "../map/coordinate.h"
#include "../map/mmapper2room.h"

#include <optional>
#include <utility>

namespace {

NODISCARD mumeproto::MapRidableEnum ridable(const RoomRidableEnum ridable)
{
    switch (ridable) {
    case RoomRidableEnum::RIDABLE:
        return mumeproto::MapRidableEnum::RIDABLE;
    case RoomRidableEnum::NOT_RIDABLE:
        return mumeproto::MapRidableEnum::NOT_RIDABLE;
    case RoomRidableEnum::UNDEFINED:
        break;
    }
    return mumeproto::MapRidableEnum::UNDEFINED;
}

NODISCARD mumeproto::HostRoomRef refOf(const RoomHandle &room)
{
    mumeproto::HostRoomRef ref;
    ref.serverId = room.getServerId();
    ref.externalId = room.getIdExternal();
    ref.ridable = ridable(room.getRidableType());
    return ref;
}

} // namespace

namespace frontend_host {

mumeproto::HostRoom hostRoom(const RoomHandle &room)
{
    mumeproto::HostRoom out;
    out.serverId = room.getServerId();
    out.name = room.getName().toQString();
    out.area = room.getArea().toQString();
    out.terrain = room.getTerrainType();

    out.id = room.getId();
    out.externalId = room.getIdExternal();
    out.ridable = ridable(room.getRidableType());
    out.fingerprint = room_fingerprint::compute(room);
    const Coordinate &pos = room.getPosition();
    out.grid = mumeproto::HostGridPosition{pos.x, pos.y, pos.z};

    const Map map = room.getMap();
    for (const ExitDirEnum dir : ALL_EXITS_NESWUD) {
        const RawExit &exit = room.getExit(dir);
        if (!exit.exitIsExit()) {
            continue;
        }
        mumeproto::HostExit &to = out.exits[dir];
        to.exists = true;
        // The map keeps MUME's GMCP flag "hidden" as this door flag (mumexmlparser-gmcp.cpp).
        to.hidden = exit.getDoorFlags().isHidden();
        // The target with the lowest externalId, as the fingerprint takes it.
        std::optional<RoomHandle> target;
        for (const RoomId id : exit.getOutgoingSet()) {
            if (RoomHandle candidate = map.findRoomHandle(id)) {
                if (!target.has_value() || candidate.getIdExternal() < target->getIdExternal()) {
                    target.emplace(std::move(candidate));
                }
            }
        }
        if (target.has_value()) {
            to.to = refOf(*target);
        }
    }
    return out;
}

} // namespace frontend_host
