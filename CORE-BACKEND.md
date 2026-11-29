# MMapper core backend (branch `exp/core-backend`)

An experiment: this fork of MMapper stripped down to a headless backend for mume3d. Made from
`mume3d` at `32d9445d`. The binary is `mmapper-core`. It connects to MUME, offers the telnet
proxy port, parses MUME's XML and GMCP, and publishes the `MMapper.*` packages on the frontend
WebSocket. It keeps no map and opens no window.

## Commits

| SHA | What |
| --- | --- |
| `7dbfbbd3` | Core backend: headless main, no GUI, no map, no path machine (the main cut, with its tests and golden frames) |
| `11c4c0c5` | Drops the GUI's leftovers, resources and packaging |
| `6472c3e1` | `--allow-insecure` replaces `--tls`/`--no-tls`, logs go to stderr, two stale comments fixed |
| (this file) | CORE-BACKEND.md and a README pointer |

The main cut is a single commit. The GUI, the map and the path machine were wired into each other
(MapData needs the display code, Proxy needs the map canvas, the parser needs the map and the
group manager), so no smaller step would have built on its own.

## Size

| | before (`32d9445d`) | after |
| --- | ---: | ---: |
| `src/**/*.{h,cpp}` lines | 140,963 | 55,582 |
| files tracked under `src/` | 1,045 | 270 |
| `tests/**/*.{h,cpp}` lines | 27,094 | 23,111 |

`git diff --shortstat 32d9445d 11c4c0c5`: 905 files changed, 1,704 insertions, 101,662 deletions.

Lines per directory after the cut: parser 19,803 · global 16,962 · frontend 7,914 · proxy 6,482 ·
map 1,624 · clock 1,265 · configuration 636 · observer 495 · mpi 179.

## What was removed

- **Whole directories:** `display/`, `opengl/`, `mainwindow/`, `preferences/`, `client/` (the
  built-in client and hotkeys), `media/`, `adventure/`, `roompanel/`, `viewers/`, `font/`,
  `group/` (the group manager; MUME's `Group.*` GMCP is still relayed as it is), `logger/`
  (AutoLogger), `timers/`, `syntax/`, `mapdata/`, `mapfrontend/`, `mapstorage/`, `pathmachine/`.
- **Remote editor:** everything in `mpi/` except the MUME.Client filter (`mpifilter`, `RemoteSessionId.h`).
- **Clock widget:** `clock/mumeclockwidget*`.
- **map/:** everything except the value types the parsers use: `CommandId`, `ExitDirection`,
  `PromptFlags`, `mmapper2room` (cut down to the terrain enum and the room name, area,
  description and contents text types) and `roomid` (`ServerRoomId`), plus `sanitizer`. Gone:
  World, Map, RoomHandle, RawRoom, RawExit, ParseEvent, ParseTree, the change and diff types,
  infomarks, room fingerprints, spatial and server-id indexes, coordinates, and the map's flag
  enums (light, align, portable, ridable, sundeath, mob and load flags, room fields).
- **global/:** helpers only the removed code used (AnsiHtml, AsyncTasks, Diff, the Imm*/Indexed*
  containers, OrderedMap/Set, NamedColors, SignalBlocker, StorageUtils, Timer, the cast helpers,
  random, unquote, window_utils, zpipe, Connections, ChangeMonitor, FixedPoint, MmQtHandle,
  QuotedQString). The `QColor` helpers in Color and AnsiTextUtils are gone too, so nothing needs QtGui.
- **The user-side parser:** it keeps `_help`, `_set prefix`, `_connect`, `_disconnect`, `_time`,
  `_lookexits` and the door commands (`_open n` and the rest). Gone: `_map`, `_room`, `_mark`,
  `_search`, `_dirs`, `_back`, `_group`, `_hotkey`, `_timer`, `_config`, `_tasks`, `_vote`,
  `_remove-secret-door-names`, `_generate-base-map`, `_set fog`/`weather`, offline mode, emulated
  exits and map notes in exits. Every other line goes to MUME. The queue of movement commands
  stays: refusals and room displays are still matched to the move they answer, with no prespam
  display.
- **Configuration:** only General (character encoding), Connection, Parser (prefix, emoji),
  Account and Mume Clock are kept, under the same keys as before. Gone: the canvas, colours,
  window, group, path machine, autolog, audio, integrated client, room panel and dialog settings,
  and the hotkeys.
- **Observer signals only the GUI used:** `sentToUserString`, the time-of-day, moon and season
  changes, the weather and fog changes, and `gainedLevel`. The state they reported is still kept.
- **Build and resources:** the map, image and audio downloads (`external/map`, `images`, `audio`),
  Dr. Mingw, the OpenGL probes, the Qt Widgets/OpenGL/Svg/Multimedia components, icons, pixmaps,
  fonts, shaders, the macOS/Windows/WASM bundles, the appdata/desktop/snap/flatpak/Docker (WASM)
  packaging and CPack. The binary compiles in only `emojis/short-codes.json` and
  `log/rules.json` (`src/resources/core.qrc`). `WITH_WEBSOCKET` is now ON by default.

`docs/` (the upstream website) and `.github/` (upstream's CI, which builds the GUI packages)
were not changed. That CI would fail on this branch.

## What remains, and why

- `proxy/`: the MUME connection (TLS, then the WebSocket fallback, then plain text if allowed;
  MCCP through zlib), telnet negotiation with GMCP, MSSP and NAWS, and the user-side telnet proxy
  port (`ConnectionListener`, `UserTelnet`). `ProxyHost` is gone: the proxy logs through the listener.
- `parser/`: `MumeXmlParser` and all the line readers behind the packages (combat, char, items,
  containers, doors, exit looks, follow, trade, weather, login and account, log tags, quiet
  capture), plus the slimmed user-input parser described above.
- `frontend/`: the WebSocket server and every `MMapper.*` builder, the replay cache, the command
  runner (trade and quiet), the prioritised Log (`ImportantLog`, `LogRules`, `rules.json`) and the
  login memory with its keychain.
- `observer/`, `clock/` (MumeClock and MumeMoment, for `MMapper.Time.State` and the `_time`
  command), `configuration/` (with `PasswordConfig`, the keychain), `mpi/` (the MUME.Client
  view/edit filter), `global/` (strings, ANSI, charset, JSON, Signal2 and the like) and the map
  value types listed above.
- MUME.Client edits: with no editor left, an edit MUME offers is cancelled straight away and the
  user is told so. A viewed text goes to the frontend as `MMapper.View.Text` while the driving
  frontend claims the viewer, as before. Otherwise it is printed to the terminal.

The binary links Qt6 Core, Network and WebSockets, plus QtKeychain, which brings in DBus.
There is no QtGui, QtWidgets or OpenGL.

## Protocol changes mume3d has to follow

The mume3d spec, `docs/specs/mmapper_frontend_protocol_spec.md`, has not been changed: mume3d was
read-only for this work. These are the changes:

1. **`MMapper.Map.Position`** is now what MUME reports, and nothing else. It goes out at the end
   of each room display, from `RoomPosition` (`src/parser/RoomPosition.h`) built from GMCP
   `Room.Info` and the XML room. Nothing tracks the position between two of MUME's reports.
   - Kept: `serverId` (left out when MUME gave none), `name`, `area`, `terrain` (the `RoomTerrainEnum`
     name from Room.Info's `environment`, `UNDEFINED` when it says nothing).
   - `exits`: one entry for each exit Room.Info lists, keyed `n e s w u d`, as
     `{"serverId": <MUME's id of the room beyond, when given>, "hidden": true (only when MUME flags it)}`.
     Before, it listed only exits to rooms on the map, as `{externalId, serverId, ridable}`.
   - **Removed:** `id` (the session handle), `externalId`, `fingerprint`, `layout`
     (`mmapper-grid` x/y/z) and `ridable`, at the top level and inside each exit.
   - Sent for every room display, including a `look`, and not only when the path machine moved the
     player. The last one is replayed to a frontend that connects later (still only while MUME is
     connected), and it is forgotten when a new connection starts.
2. **`MMapper.Weather.Ground`**: `room` is now `{"serverId": n}` only. `externalId` is removed.
   `room` is left out when MUME gave no id.
3. **`MMapper.Room.Contents`**: `externalId` is removed. `serverId` comes from the last position,
   and `roomKey` is unchanged.
4. **`MMapper.Session.State`**: `mapLoaded`, `mapName`, `mapRooms` and `mapGeneration` are removed.
   The state is no longer re-sent when the map changes.
5. **`MMapper.Log`**: no wire change. See the next section for `outdoors`.

What mume3d reads that this breaks (checked under `src/runtime/session` and its callers):
- `session/mume_link.gd`: `room_key()`, `external_id()` and `room_token()` fall back to
  `externalId` and `fingerprint`. With neither sent, a room without a MUME id has no key any more.
- `session/map_match.gd` reads `mapName`/`mapRooms`/`mapGeneration` and matches rooms by
  `fingerprint`.
- `session/action_facts.gd` reads `ridable` and each exit's `ridable` (and `externalId`) for its
  riding facts. These are now always unsaid.
- `session/room_contents.gd` keeps `external_id` from Room.Contents. It is now always -1.
- `session/protocol_frames.gd` (test frames) and `features/room_dossier.gd` show the old
  position and session fields.
- mume3d now has to place the player on its own map by `serverId`, which it already prefers.

Packages that keep their old shape and are confirmed working: `MMapper.Terminal.Output`, `Comm.Group`,
`Weather.Event`, `Room.Contents`, `Log.Line`/`Log.Rules`, `Session.State` and the GMCP relay
(Char.*, Room.Info, Client.*, Comm.Channel.*). The unit tests cover the other builders unchanged.

## The Log's `outdoors`

`LogContext.outdoors` came from the map: true unless the current room was flagged
no-sundeath (and true when unknown). Without a map it can never be known, so
`ImportantLog::context()` now always sets it to **false**, and the `setOutdoors()` hook is
gone. As a result, any rule whose `when` has `"outdoors": true` never matches. In the shipped
`rules.json` that means the troll sunrise warnings ("Sunrise petrifies trolls outdoors", "More sun
reaches orc or troll"), so those lines fall back to their plain rule. A rule with
`"outdoors": false` now always matches its other conditions. The field stays in `LogContext` so
that a later source (Room.Info's environment, say, or a frontend) could fill it.
`tests/TestLogRules.cpp::sunriseTest` checks the new behaviour.

## Building and running

```sh
cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_CXX_COMPILER_LAUNCHER=ccache -DCMAKE_C_COMPILER_LAUNCHER=ccache \
      -DWITH_WEBSOCKET=ON -DWITH_QTKEYCHAIN=ON
cmake --build build --parallel
(cd build && QT_QPA_PLATFORM=offscreen ctest)

build/src/mmapper-core --frontend-port 4243
```

Settings come from MMapper's settings file: the same file and keys as the GUI
(`~/.config/MUME/MMapper2.conf`, or the file in `MMAPPER_PROFILE_PATH`). The defaults are
unchanged: `mume.org` port 4242, TLS required, proxy port 4242 on localhost, and the frontend
**off** with port 4243. The command line overrides these for one run only:

| option | setting |
| --- | --- |
| `--mume-host <host>` | Connection/Server name |
| `--mume-port <port>` | Connection/Remote port number |
| `--allow-insecure` | turns Connection/TLS encryption off. TLS is always tried first; this only allows a plain-text fallback |
| `--proxy-port <port>` | Connection/Local port number |
| `--listen-any` | Connection/Proxy listens on any interface |
| `--frontend-port <port>` | turns the frontend WebSocket on, on this port (loopback only) |
| `--no-frontend` | turns the frontend WebSocket off |

`Configuration::write()` (on exit, on `_set prefix`, and on RememberLogin) writes only the Parser,
Account and Mume Clock groups. A command-line override is therefore never saved, and the GUI's
own settings in the same file are left alone. Ctrl-C and SIGTERM shut the backend down cleanly.
The log goes to stderr.

## Tests

`ctest`: **23/23 pass**. There are 22 test executables plus the ProtocolVocab check, with
**443 QTest cases, 0 failing**. The baseline at `32d9445d` had 38 ctest entries, all passing.

- **Deleted with the code they tested:** TestFont, TestExpandoraCommon (room matching), TestMainWindow,
  TestGroup, TestMap, TestMapStorage, TestAdventure, TestAutoLogger, TestTimer, TestRoomMob,
  TestRoomMobs, TestRoomManager, TestHotkeyManager, TestMedia, TestClient, and
  `tests/golden/room_keys.json`. Inside the tests that stay, these were deleted: TestFrontend's
  mapIdentity, mapIdentityPacing, renderPause, mapPositionRidable and mapPositionWithoutServerId;
  TestGlobal's ansi256Color, ansiToRgb (QColor), cast, diff, indexedVectorWithDefault and unquote;
  TestParser's createParseEvent, now a room-text test.
- **Rewritten for the new fields:** TestFrontend's mapPosition, groundState, roomContents,
  sessionState and goldenFrames tests, and TestLogRules' sunrise test.
- **Golden frames regenerated** (`tests/golden/frontend/`): `MMapper.Map.Position.json`,
  `MMapper.Room.Contents.json`, `MMapper.Session.State.json` and `MMapper.Weather.Ground.json`.
  Each lost only its map fields, and Map.Position gained Room.Info-style exits. The other 16 golden
  frames are unchanged.

## Functional checks

The scripts are kept outside the repository, in
`/tmp/claude-1000/-home-aza-mume/cbf166c9-8bb6-58ee-a387-7483ca507439/scratchpad/core-check/`:
`check_offline.py`, `check_live.py` and `wsclient.py`, a minimal WebSocket client because
Python's `websockets` is not installed. Neither tests/ nor mume3d/tools had a fake MUME server.
Each run uses a throwaway settings file through `MMAPPER_PROFILE_PATH`, so the user's
MMapper2.conf is never read or written.

### a) Offline

A fake MUME on 127.0.0.1:18765 speaks TLS with a throwaway self-signed certificate, because
MMapper always tries TLS first. It offers GMCP, then replays Char.Name, Char.StatusVars,
Char.Vitals, a Room.Info with `id` 12345, an XML room with an object, a prompt with GA, a group
tell, a weather line, a sunrise line and a prompt. A raw telnet client connects to the proxy
port 18766, and a WebSocket frontend on 18767 sends Core.Hello and Core.Supports.Set.

```
== GMCP the backend sent to (fake) MUME:
   Core.Hello {"arch":"x86_64","client":"MMapper","os":"Linux","package":"Source","version":"v26.06.0-archive/refactor/arch29-frontend-json-40-g6472c3e1"}
   Core.Supports.Set [ "room.known 1", "room 1", "group 1", "external.discord 1", "event 1", "room.chars 1", "comm.channel 1", "client 1", "mume.client 1", "char 1
   MUME.Client.XML { "enable": true, "silent": true }
== telnet client on the proxy port received (ANSI kept, telnet IAC removed):
  | \e[1;37;46mWelcome to MMapper!\e[0;37;46m (version v26.06.0-...)\e[0m
  | \e[1;37;46mStatus\e[0;37;46m: Connecting...\e[0m
  | \e[1;37;41mENCRYPTION WARNING\e[0;37;41m: The certificate is self-signed, and untrusted.\e[0m
  | *Welcome to the fake MUME (core-check).
  | The Prancing Pony
  | The common room of the inn is busy and loud.
  | A wooden barrel stands here.
  | Exits: north, east.
  | * HP:Fine>
  | Gandalf tells the group 'all west'
  | You see some fog coming from the north.
  | The sun rises in the east.
  | * HP:Fine>
== frontend frames: 33
     1 x Char.Name / Char.StatusVars / Char.Vitals / Room.Info (relayed GMCP)
     1 x MMapper.Comm.Group
     4 x MMapper.Log.Line
     1 x MMapper.Log.Rules
     1 x MMapper.Map.Position
     1 x MMapper.Room.Contents
     3 x MMapper.Session.State
    16 x MMapper.Terminal.Output
     1 x MMapper.Weather.Event
     1 x MMapper.Weather.Ground
MMapper.Session.State {"echo":true,"game":"playing",...,"role":"observing","trade":1,"upstream":"connected","viewer":"unknown"}
MMapper.Map.Position {"area":"Bree","exits":{"e":{"hidden":true,"serverId":12347},"n":{"serverId":12346}},"name":"The Prancing Pony","serverId":12345,"terrain":"INDOORS"}
MMapper.Terminal.Output {"encoding":"utf-8","format":"ansi","goAhead":false,"source":"mud","text":"The Prancing Pony\r\n"}
MMapper.Comm.Group {"line":"Gandalf tells the group 'all west'","speaker":"Gandalf","text":"all west"}
MMapper.Weather.Event {"changing":true,"direction":"north","kind":"fog","level":"light","text":"You see some fog coming from the north."}
MMapper.Room.Contents {"entered":true,"objects":[{"container":true,...,"keyword":"barrel","line":"A wooden barrel stands here.",...}],"roomKey":"12345","seen":true,"serverId":12345,...}
MMapper.Log.Line {"about":"group","plain":"Gandalf tells the group 'all west'","priority":10,"route":"screen","rule":"d.tag.comm.gtell",...}
== checks
   PASS  telnet got the room
   PASS  Session.State
   PASS  Terminal.Output
   PASS  Map.Position with serverId 12345
   PASS  Comm.Group
   PASS  Log.Line
== backend exit code 0
```

### b) Live and read-only, against mume.org:4242 (the default host)

A telnet client on proxy port 18776 and a frontend on 18777 watched the session for 10 seconds.
Nothing was typed into either. Both were then closed and the backend was stopped with SIGINT.

```
== telnet client got 877 bytes; telnet commands: fffd18 fffd1f fffd2a fffbc9 fffb19 fff9
  | \e[1;37;46mStatus\e[0;37;46m: Connecting...\e[0m
  |                                ***  MUME IX  ***
  |                               In progress at FIRE
  | If you have never played MUME before, type NEW to create a new character,
  | or ? for help.
  | By what name do you wish to be known?
== frontend frames: {'Client.GUI': 1, 'Client.Map': 1, 'Comm.Channel.List': 1, 'MMapper.Session.State': 1}
   MMapper.Session.State {"echo":true,"game":"menu",...,"login":{"kind":"name","serial":1,"text":"By what name do you wish to be known?"},...,"upstream":"connected",...}
   Client.GUI {"url":"https://mume.org/download/clients/mudlet/mume_gui.mpackage","version":"1"}
   Client.Map {"url":"https://mume.org/download/mapper/arda-base.xml"}
   Comm.Channel.List [{"caption":"Tales","command":"narrate","name":"tales"},...]
== backend log
   [core] MUME mume.org 4242 (encrypted only)
   [Proxy] Connection now encrypted ...
   [Proxy] Peer certificate common name: mume.org.
   [Proxy] Connection to server established ...
   [Proxy] User terminated connection ...
   [Proxy] Mud terminated connection ...
   [core] Exiting.
== backend exit code 0
```

MUME's GMCP answer (`Client.*`, `Comm.Channel.List`, sent because of the Core.Supports.Set it
received) reached the frontend in two of the three live runs. In the third, MUME sent it before
the frontend had subscribed, and those packages are not replayed. The telnet client and
`Session.State`'s `login` prompt were the same in all three runs. After each run,
`pgrep -x mmapper-core` found nothing.

## What does not work, or was not done

- mume3d has not been adapted, and the protocol spec in mume3d has not been updated (see the list above).
- With OpenSSL available, a failed TLS handshake ends the attempt with "Unable to connect to
  MUME" and never reaches the WebSocket or plain-text fallback. This is upstream behaviour,
  unchanged here (`MumeFallbackSocket::advanceSocketType`). So `--allow-insecure` only matters in
  a build without TLS support.
- The frontend is still off by default, as in the GUI. Use `--frontend-port` or the setting.
- The Log's `outdoors` is always false (see above).
- Upstream's CI workflows and the website `docs/` still describe the GUI.
- The `#ifdef Q_OS_WASM` paths in proxy/ and configuration/ are left as they were. A WASM build
  of this backend would make no sense, because the frontend server has to listen, and it was not tried.
- clang-format (run through Docker, as AGENTS.md says) also reformatted a few parser and
  frontend files that were not touched (AccountLines, CharFollowers, CharRefused, CombatLines,
  ExitLooks, RoomDoors, XmlElement, three FrontendMessages*.cpp and some tests). They were not
  formatted on the base branch.
