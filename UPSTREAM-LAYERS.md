# Upstream and local code in the MMapper core

What in this branch (`exp/core-backend`) comes from upstream MMapper unchanged, what is upstream code we changed, and
what is ours alone. Kept for later use: splitting the core into an "upstream, copied as-is" layer and our own layer,
refreshing from upstream by copying whole files, or leaving upstream behind.

- Compared with the upstream commit this branch is based on: `965ea6f9` (the merge base with `origin/master`, which is
  `7cc85eec` now). Only `src/` C++ (`.cpp`, `.h`, `.inc`); tests, CMake and resources are not counted.
- **as-is**: identical to upstream at that commit. **changed**: an upstream file that differs; the number is lines added
  plus removed, so a mostly-deleted file counts high. **ours**: no such file upstream (the fork's frontend and line
  readers, the library, the standalone wrapper).
- **upstream moved on**: upstream changed or moved the file after our base; a refresh would bring new content there.
- Regenerate after merges: `python3 tools/upstream_layers.py` (fetch `origin master` first).

## Totals

| Kind | Files | Lines |
|---|---|---|
| as-is | 109 | 16,072 |
| changed | 41 | 11,951 |
| ours | 104 | 25,829 |

## By directory

| Directory | as-is files / lines | changed files / lines | ours files / lines |
|---|---|---|---|
| `src` | 0 / 0 | 1 / 263 | 0 / 0 |
| `src/clock` | 2 / 412 | 2 / 713 | 0 / 0 |
| `src/configuration` | 0 / 0 | 2 / 111 | 0 / 0 |
| `src/core` | 0 / 0 | 0 / 0 | 4 / 457 |
| `src/frontend` | 0 / 0 | 0 / 0 | 34 / 7,636 |
| `src/global` | 75 / 11,538 | 9 / 3,975 | 2 / 315 |
| `src/map` | 8 / 1,129 | 4 / 495 | 0 / 0 |
| `src/mpi` | 0 / 0 | 2 / 133 | 1 / 33 |
| `src/observer` | 0 / 0 | 2 / 495 | 0 / 0 |
| `src/parser` | 8 / 437 | 7 / 2,168 | 54 / 16,897 |
| `src/proxy` | 16 / 2,556 | 12 / 3,598 | 3 / 152 |
| `src/standalone` | 0 / 0 | 0 / 0 | 6 / 339 |

## Reading it

- **Taken as-is** (candidates for a copied, never-edited upstream layer): most of `src/global/` (string, ANSI,
  character-set, flag and signal helpers), the telnet and GMCP engine in `src/proxy/` (`AbstractTelnet`,
  `telnetfilter`, `TextCodec`, `GmcpMessage/Module/Utils`, the socket interfaces), `src/clock/` and the small value
  types in `src/map/`.
- **Changed upstream files**: lightly (`MudTelnet`, `UserTelnet`: only the emoji step removed) or deeply (the session
  wiring `proxy.cpp`, `connectionlistener`, `mumesocket`; `mumexmlparser*` with our hooks into the line readers; the cut
  `abstractparser*`; `configuration`; `gameobserver.h`; `main.cpp`). Merges from upstream conflict here.
- **Ours**: `src/frontend/` (packages, replay, Log ranking, command runner), the line readers in `src/parser/` (combat,
  trade, character, rooms, doors, followers, login, …), `src/core/` (the library) and `src/standalone/`.
- `src/parser/` is mostly ours: only the XML parser, the command queue and the cut user parser come from upstream.

## Every file

### as-is (109 files)

| File | Lines | Upstream moved on |
|---|---|---|
| `src/clock/mumemoment.cpp` | 313 |  |
| `src/clock/mumemoment.h` | 99 |  |
| `src/global/AnsiOstream.cpp` | 378 |  |
| `src/global/AnsiOstream.h` | 256 |  |
| `src/global/Array.h` | 70 |  |
| `src/global/Badge.cpp` | 71 |  |
| `src/global/Badge.h` | 19 |  |
| `src/global/CaseUtils.cpp` | 276 |  |
| `src/global/CaseUtils.h` | 41 |  |
| `src/global/CharUtils.cpp` | 87 |  |
| `src/global/CharUtils.h` | 168 |  |
| `src/global/Charset-Utf16.cpp` | 144 |  |
| `src/global/Charset-Utf8.cpp` | 944 |  |
| `src/global/Charset.cpp` | 1110 |  |
| `src/global/Charset.h` | 888 |  |
| `src/global/ConfigConsts-Computed.h` | 82 |  |
| `src/global/Consts.cpp` | 19 |  |
| `src/global/Consts.h` | 118 |  |
| `src/global/EnumIndexedArray.cpp` | 33 |  |
| `src/global/EnumIndexedArray.h` | 132 |  |
| `src/global/Flags.cpp` | 80 |  |
| `src/global/Flags.h` | 348 |  |
| `src/global/HideQDebug.cpp` | 147 |  |
| `src/global/HideQDebug.h` | 56 |  |
| `src/global/JsonArray.h` | 97 |  |
| `src/global/JsonDoc.h` | 63 |  |
| `src/global/JsonObj.cpp` | 77 |  |
| `src/global/JsonObj.h` | 88 |  |
| `src/global/JsonValue.cpp` | 55 |  |
| `src/global/JsonValue.h` | 57 |  |
| `src/global/LineUtils.cpp` | 133 |  |
| `src/global/LineUtils.h` | 76 |  |
| `src/global/MakeQPointer.h` | 33 |  |
| `src/global/NullPointerException.cpp` | 11 |  |
| `src/global/NullPointerException.h` | 17 |  |
| `src/global/PrintUtils.cpp` | 156 |  |
| `src/global/PrintUtils.h` | 229 |  |
| `src/global/RAII.cpp` | 33 |  |
| `src/global/RAII.h` | 28 |  |
| `src/global/RuleOf5.h` | 61 |  |
| `src/global/SendToUser.cpp` | 143 |  |
| `src/global/SendToUser.h` | 36 |  |
| `src/global/Signal2.h` | 129 |  |
| `src/global/StringView.cpp` | 560 |  |
| `src/global/StringView.h` | 179 |  |
| `src/global/TaggedInt.h` | 102 |  |
| `src/global/TaggedString.cpp` | 40 |  |
| `src/global/TaggedString.h` | 213 |  |
| `src/global/TextUtils.cpp` | 257 | yes |
| `src/global/TextUtils.h` | 95 | yes |
| `src/global/Version.h` | 9 |  |
| `src/global/View.h` | 75 |  |
| `src/global/WeakHandle.cpp` | 100 |  |
| `src/global/WeakHandle.h` | 132 |  |
| `src/global/WinSock.cpp` | 90 |  |
| `src/global/WinSock.h` | 17 |  |
| `src/global/bits.h` | 63 |  |
| `src/global/concepts.cpp` | 19 |  |
| `src/global/concepts.h` | 121 |  |
| `src/global/entities.cpp` | 705 |  |
| `src/global/entities.h` | 81 |  |
| `src/global/enums.h` | 136 |  |
| `src/global/hash.h` | 29 |  |
| `src/global/io.cpp` | 163 |  |
| `src/global/io.h` | 125 |  |
| `src/global/logging.cpp` | 66 |  |
| `src/global/logging.h` | 126 |  |
| `src/global/macros.h` | 48 |  |
| `src/global/mm_source_location.h` | 13 |  |
| `src/global/parserutils.cpp` | 68 |  |
| `src/global/parserutils.h` | 21 |  |
| `src/global/string_view_utils.cpp` | 161 |  |
| `src/global/string_view_utils.h` | 58 |  |
| `src/global/tests.cpp` | 31 |  |
| `src/global/tests.h` | 14 |  |
| `src/global/utils.cpp` | 141 |  |
| `src/global/utils.h` | 491 |  |
| `src/map/CommandId.cpp` | 191 |  |
| `src/map/CommandId.h` | 40 |  |
| `src/map/PromptFlags.cpp` | 27 |  |
| `src/map/PromptFlags.h` | 140 |  |
| `src/map/roomid.cpp` | 40 |  |
| `src/map/roomid.h` | 92 |  |
| `src/map/sanitizer.cpp` | 562 |  |
| `src/map/sanitizer.h` | 37 |  |
| `src/parser/Abbrev.cpp` | 86 |  |
| `src/parser/Abbrev.h` | 38 |  |
| `src/parser/Action.cpp` | 45 |  |
| `src/parser/Action.h` | 95 |  |
| `src/parser/CommandQueue.cpp` | 52 |  |
| `src/parser/CommandQueue.h` | 58 |  |
| `src/parser/LineFlags.h` | 47 |  |
| `src/parser/SendToUserSourceEnum.h` | 16 |  |
| `src/proxy/AbstractSocket.h` | 33 |  |
| `src/proxy/AbstractTelnet.cpp` | 1109 |  |
| `src/proxy/AbstractTelnet.h` | 283 |  |
| `src/proxy/GmcpMessage.cpp` | 88 |  |
| `src/proxy/GmcpModule.cpp` | 77 |  |
| `src/proxy/GmcpUtils.cpp` | 84 |  |
| `src/proxy/GmcpUtils.h` | 15 |  |
| `src/proxy/TaggedBytes.h` | 95 |  |
| `src/proxy/TcpSocket.cpp` | 59 |  |
| `src/proxy/TcpSocket.h` | 30 |  |
| `src/proxy/TextCodec.cpp` | 187 |  |
| `src/proxy/TextCodec.h` | 48 |  |
| `src/proxy/UserTelnet.h` | 81 |  |
| `src/proxy/VirtualSocket.h` | 38 |  |
| `src/proxy/telnetfilter.cpp` | 279 |  |
| `src/proxy/telnetfilter.h` | 50 |  |

### changed (41 files)

| File | Lines | Changed lines | Upstream moved on |
|---|---|---|---|
| `src/parser/AbstractParser-Commands.cpp` | 101 | 1388 | yes |
| `src/configuration/configuration.cpp` | 42 | 1181 | yes |
| `src/parser/abstractparser.cpp` | 136 | 1093 | yes |
| `src/parser/mumexmlparser.cpp` | 1115 | 807 |  |
| `src/configuration/configuration.h` | 69 | 465 | yes |
| `src/proxy/proxy.cpp` | 944 | 375 | yes |
| `src/main.cpp` | 263 | 359 |  |
| `src/global/AnsiTextUtils.cpp` | 2332 | 355 |  |
| `src/parser/abstractparser.h` | 193 | 320 | yes |
| `src/observer/gameobserver.h` | 337 | 299 | yes |
| `src/map/mmapper2room.cpp` | 167 | 296 |  |
| `src/map/mmapper2room.h` | 83 | 260 |  |
| `src/parser/mumexmlparser-gmcp.cpp` | 331 | 152 |  |
| `src/proxy/GmcpMessage.h` | 249 | 130 |  |
| `src/parser/mumexmlparser.h` | 172 | 113 |  |
| `src/global/thread_utils.h` | 22 | 102 |  |
| `src/observer/gameobserver.cpp` | 158 | 94 | yes |
| `src/proxy/connectionlistener.cpp` | 75 | 93 | yes |
| `src/proxy/connectionlistener.h` | 73 | 76 | yes |
| `src/proxy/proxy.h` | 267 | 76 | yes |
| `src/global/Color.cpp` | 239 | 48 |  |
| `src/global/ConfigConsts.h` | 29 | 36 |  |
| `src/proxy/mumesocket.h` | 191 | 34 |  |
| `src/global/AnsiTextUtils.h` | 1121 | 32 |  |
| `src/parser/AbstractParser-Actions.cpp` | 120 | 29 |  |
| `src/proxy/MudTelnet.cpp` | 674 | 28 | yes |
| `src/proxy/GmcpModule.h` | 131 | 25 |  |
| `src/map/ExitDirection.cpp` | 182 | 20 | yes |
| `src/proxy/UserTelnet.cpp` | 275 | 17 |  |
| `src/global/thread_utils.cpp` | 75 | 12 |  |
| `src/global/Color.h` | 122 | 11 |  |
| `src/mpi/mpifilter.h` | 71 | 8 | yes |
| `src/global/ConfigEnums.h` | 10 | 7 | yes |
| `src/mpi/mpifilter.cpp` | 62 | 7 | yes |
| `src/map/ExitDirection.h` | 63 | 5 | yes |
| `src/proxy/VirtualSocket.cpp` | 98 | 5 |  |
| `src/clock/mumeclock.h` | 172 | 3 |  |
| `src/clock/mumeclock.cpp` | 541 | 2 |  |
| `src/global/View.cpp` | 25 | 2 |  |
| `src/proxy/MudTelnet.h` | 103 | 2 | yes |
| `src/proxy/mumesocket.cpp` | 518 | 2 |  |

### ours (104 files)

| File | Lines |
|---|---|
| `src/core/HostMudSocket.cpp` | 81 |
| `src/core/HostMudSocket.h` | 48 |
| `src/core/MumeCore.cpp` | 230 |
| `src/core/MumeCore.h` | 98 |
| `src/frontend/CommandRunner.cpp` | 981 |
| `src/frontend/CommandRunner.h` | 315 |
| `src/frontend/FrontendJson.h` | 87 |
| `src/frontend/FrontendLoginMemory.cpp` | 96 |
| `src/frontend/FrontendLoginMemory.h` | 71 |
| `src/frontend/FrontendMessages.h` | 520 |
| `src/frontend/FrontendMessagesAccount.cpp` | 88 |
| `src/frontend/FrontendMessagesChar.cpp` | 421 |
| `src/frontend/FrontendMessagesRoom.cpp` | 189 |
| `src/frontend/FrontendMessagesSession.cpp` | 289 |
| `src/frontend/FrontendMessagesTime.cpp` | 220 |
| `src/frontend/FrontendMessagesXml.cpp` | 105 |
| `src/frontend/FrontendPeer.h` | 28 |
| `src/frontend/FrontendPublishers.cpp` | 254 |
| `src/frontend/FrontendReplayCache.cpp` | 148 |
| `src/frontend/FrontendReplayCache.h` | 75 |
| `src/frontend/FrontendReplayPolicy.cpp` | 344 |
| `src/frontend/FrontendReplayPolicy.h` | 65 |
| `src/frontend/FrontendReplayState.cpp` | 102 |
| `src/frontend/FrontendReplayState.h` | 77 |
| `src/frontend/FrontendServer.cpp` | 678 |
| `src/frontend/FrontendServer.h` | 256 |
| `src/frontend/FrontendSession.cpp` | 89 |
| `src/frontend/FrontendSession.h` | 60 |
| `src/frontend/FrontendSubscriptions.cpp` | 95 |
| `src/frontend/FrontendSubscriptions.h` | 56 |
| `src/frontend/ImportantLog.cpp` | 415 |
| `src/frontend/ImportantLog.h` | 129 |
| `src/frontend/LogRules.cpp` | 790 |
| `src/frontend/LogRules.h` | 208 |
| `src/frontend/TradeMessages.cpp` | 212 |
| `src/frontend/TradeMessages.h` | 59 |
| `src/frontend/ViewerClaim.cpp` | 60 |
| `src/frontend/ViewerClaim.h` | 54 |
| `src/global/CoreTimer.cpp` | 235 |
| `src/global/CoreTimer.h` | 80 |
| `src/mpi/RemoteSessionId.h` | 33 |
| `src/parser/AccountLines.cpp` | 465 |
| `src/parser/AccountLines.h` | 225 |
| `src/parser/CharAffects.cpp` | 389 |
| `src/parser/CharAffects.h` | 147 |
| `src/parser/CharConsider.cpp` | 202 |
| `src/parser/CharConsider.h` | 74 |
| `src/parser/CharFollowers.cpp` | 1076 |
| `src/parser/CharFollowers.h` | 365 |
| `src/parser/CharLines.cpp` | 1016 |
| `src/parser/CharLines.h` | 348 |
| `src/parser/CharNeeds.cpp` | 39 |
| `src/parser/CharNeeds.h` | 43 |
| `src/parser/CharRefused.cpp` | 494 |
| `src/parser/CharRefused.h` | 65 |
| `src/parser/ChunkFrame.cpp` | 123 |
| `src/parser/ChunkFrame.h` | 105 |
| `src/parser/CombatLines.cpp` | 1806 |
| `src/parser/CombatLines.h` | 223 |
| `src/parser/CommGroup.cpp` | 35 |
| `src/parser/CommGroup.h` | 24 |
| `src/parser/ContainerLines.cpp` | 800 |
| `src/parser/ContainerLines.h` | 209 |
| `src/parser/ExitLooks.cpp` | 242 |
| `src/parser/ExitLooks.h` | 152 |
| `src/parser/GameStateLines.cpp` | 78 |
| `src/parser/GameStateLines.h` | 60 |
| `src/parser/ItemLines.cpp` | 886 |
| `src/parser/ItemLines.h` | 242 |
| `src/parser/LineReader.cpp` | 51 |
| `src/parser/LineReader.h` | 120 |
| `src/parser/LineTags.cpp` | 289 |
| `src/parser/LineTags.h` | 172 |
| `src/parser/LineText.cpp` | 107 |
| `src/parser/LineText.h` | 59 |
| `src/parser/LoginLines.cpp` | 130 |
| `src/parser/LoginLines.h` | 113 |
| `src/parser/QuietCapture.cpp` | 282 |
| `src/parser/QuietCapture.h` | 122 |
| `src/parser/RoomContents.cpp` | 429 |
| `src/parser/RoomContents.h` | 132 |
| `src/parser/RoomDoors.cpp` | 844 |
| `src/parser/RoomDoors.h` | 263 |
| `src/parser/RoomPosition.h` | 34 |
| `src/parser/RoomSocial.cpp` | 175 |
| `src/parser/RoomSocial.h` | 33 |
| `src/parser/SocialLines.inc` | 425 |
| `src/parser/TradeLines.cpp` | 1465 |
| `src/parser/TradeLines.h` | 445 |
| `src/parser/WeatherLines.cpp` | 285 |
| `src/parser/WeatherLines.h` | 127 |
| `src/parser/XmlElement.cpp` | 424 |
| `src/parser/XmlElement.h` | 185 |
| `src/parser/XmlElementTracker.cpp` | 170 |
| `src/parser/XmlElementTracker.h` | 83 |
| `src/proxy/MudSocket.cpp` | 7 |
| `src/proxy/MudSocket.h` | 71 |
| `src/proxy/PromptNewlines.h` | 74 |
| `src/standalone/FrontendWebSocketServer.cpp` | 110 |
| `src/standalone/FrontendWebSocketServer.h` | 46 |
| `src/standalone/NetworkMudSocket.cpp` | 6 |
| `src/standalone/NetworkMudSocket.h` | 33 |
| `src/standalone/ProxyPortServer.cpp` | 88 |
| `src/standalone/ProxyPortServer.h` | 56 |
