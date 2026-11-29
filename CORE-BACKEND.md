# MMapper core backend (branch `exp/core-backend`)

An experiment: this fork of MMapper stripped down to a headless backend for mume3d. Made from
`mume3d` at `32d9445d`. The binary is `mmapper-core`. It connects to MUME (TLS, then WebSocket,
then plain telnet if allowed; MCCP), speaks telnet and GMCP, offers the telnet proxy port, parses
MUME's XML and GMCP, and publishes the `MMapper.*` packages on the frontend WebSocket. It keeps
no map, opens no window, has no commands of its own, and reads and writes no settings: what it
remembers lasts for one run.

## Commits

| SHA | What |
| --- | --- |
| `7dbfbbd3` | First cut: headless main, no GUI, no map, no path machine (with its tests and golden frames) |
| `11c4c0c5` | The GUI's leftovers, resources and packaging |
| `6472c3e1` | `--allow-insecure`, logs to stderr |
| `36775eb8` | The Log passes the sun and weather lines; outdoors is mume3d's |
| `6bffe40c` | Second cut: no MMapper commands; every line goes to MUME |
| `619bd669` | No emoji short codes; MUME's text passes unchanged |
| `a53eba45` | No settings file, no keychain; all state is for this run |
| `83897708` | Unused global helpers, the clock strings and dead mpi code |
| `1d00219e` | The GUI's CI and packaging workflows |
| (this file) | CORE-BACKEND.md |

The first cut's main commit is one commit because the GUI, the map and the path machine were
wired into each other; nothing smaller built on its own.

## Size

| | `32d9445d` (fork) | `36775eb8` (first cut) | now |
| --- | ---: | ---: | ---: |
| `src/**/*.{h,cpp}` lines | 140,963 | 55,571 | 52,293 |
| files tracked under `src/` | 1,045 | 270 | 249 |
| `tests/**/*.{h,cpp}` lines | 27,094 | 23,108 | 22,955 |

Second cut, `git diff --shortstat 36775eb8 1d00219e`: 72 files changed, 124 insertions,
14,139 deletions (1,319 of them CI workflows).

Lines per directory now: parser 19,081 · global 15,498 · frontend 7,652 · proxy 6,323 ·
map 1,624 · clock 1,124 · observer 495 · mpi 166 · configuration 116.

## What was removed

### First cut (`7dbfbbd3` .. `36775eb8`)

- **Whole directories:** `display/`, `opengl/`, `mainwindow/`, `preferences/`, `client/`,
  `media/`, `adventure/`, `roompanel/`, `viewers/`, `font/`, `group/` (MUME's `Group.*` GMCP is
  still relayed), `logger/`, `timers/`, `syntax/`, `mapdata/`, `mapfrontend/`, `mapstorage/`,
  `pathmachine/`, and in `mpi/` everything but the MUME.Client filter.
- **map/:** everything but the value types the parsers use (below).
- **global/:** the helpers only the removed code used, and the QColor helpers (no QtGui).
- **Commands:** all of MMapper's `_` commands but the few the second cut removed.
- **Observer signals** only the GUI used; the build's map/image/audio downloads, the Qt
  Widgets/OpenGL/Svg/Multimedia components, icons, fonts, shaders, bundles and CPack.

### Second cut (`6bffe40c` .. `1d00219e`)

1. **MMapper's commands** (`6bffe40c`, 728 lines): the command prefix, `_help`, `_set prefix`,
   `_time`, `_lookexits`, `_connect`, `_disconnect` and the ten door commands are gone, with the
   hints that named them ("Type _help for help", "You can type _connect to reconnect"). Files
   deleted: `parser/AbstractParser-Commands.h`, `parser/AbstractParser-Utils.{h,cpp}`,
   `parser/DoorAction.{h,cpp}`, `proxy/ProxyParserApi.{h,cpp}`; `Proxy::disconnectFromMud()` is
   gone too. Every line the player sends, one starting with `_` too, goes to MUME as it is. What
   stays of the user-side parser is the movement count: a typed `n`/`e`/.../`look` is queued
   (`CommandQueue`), because the parser reads the side of a refused move from it
   (`MMapper.Char.Refused`, `MMapper.Combat.Event` refusals) and matches each room display to
   its move. `frontend/CommandRunner` (Input.Command, Input.Quiet, trades) never called into the
   command parser: it sends lines through the same session as a typed line.
2. **map/**: by the sync rule below, nothing was moved. All six files that are left are used:
   `CommandId` (the move queue), `ExitDirection`, `PromptFlags`, `mmapper2room` (terrain, room
   name/area/description/contents text), `roomid` (`ServerRoomId`) and `sanitizer`.
3. **GameObserver**: every one of its 54 `Signal2` members has a subscriber (FrontendServer,
   its publishers, CommandRunner or ImportantLog), so no signal was deleted. It stays as it is:
   it is upstream's hub, and replacing it with a sink interface would rewrite upstream code the
   sync rule asks to leave alone. (Its weather, fog, moon and season state has no reader but
   `tests/testclock.cpp`; it was left, being upstream's.)
4. **Emojis** (`619bd669`, about 790 lines of code and the 9,049-entry short-code table):
   `global/emojis.{h,cpp}`, `resources/emojis/short-codes.json`, the encode step in
   `MudTelnet::submitOneLine` and the decode step in `UserTelnet`, their two settings and
   `TestGlobal::emojiTest`. Text passes through unchanged in both directions.
5. **global/** (`83897708`, 6 files): `TabUtils`, `TextBuffer` (with `mmqt::normalizeAnsi`, its
   only user), `progresscounter` (with the `parallel_for_each` templates, their only user). The
   rest was checked with the linker's map of which archive members the binary pulls and an
   include walk: every other file is used by kept code or by its tests (`tests.*` holds
   `TEST_ASSERT`, which sanitizer, GmcpUtils and telnetfilter use; `HideQDebug` is used by
   TestGlobal and testclock; `Color` by AnsiTextUtils' colour matching). Unused functions inside
   kept upstream files (much of AnsiTextUtils, for one) were left, by the sync rule.
6. **The rest:**
   - `mpi/`: kept. MUME.Client is still negotiated (`mume.client 1`, `MUME.Client.XML`), and its
     View is what `MMapper.View.Text` and the viewer claim carry. MUME has no separate switch for
     editing: an edit MUME offers is cancelled straight away and the user told, as before. Gone:
     the unused save path (`saveRemoteEdit`) and three declarations without a body.
   - `clock/`: `ClockStrings` (the clock widget's emoji and tooltip texts) and its test are gone.
     `mumeclock` and `mumemoment` stay whole (upstream's; `MMapper.Time.State`, the Log and the
     `The current time is` / `... of the Third Age.` readers use them).
   - `configuration/`: now 116 lines, the in-memory struct below. `PasswordConfig` is gone.
   - **Keychain/DBus**: gone (`WITH_QTKEYCHAIN`, `external/qtkeychain`,
     `cmake/FindQtKeychain.cmake`, `LICENSE.QTKEYCHAIN`, `NO_QTKEYCHAIN`). RememberLogin still
     works, in memory. `ldd mmapper-core`: Qt6 Core, Network, WebSockets; no keychain, no DBus.
   - **Resources**: `core.qrc` holds only `log/rules.json` now (`:/log/rules.json`, read by
     ImportantLog); it stays, as the simplest way to ship the defaults inside the binary.
   - **CMake/CI**: the GUI's ten workflows (AppImage, AppX, Flatpak, Snap, WASM, release,
     build-test, deploy-*) are deleted; the clang-format check and dependabot stay. `WITH_ZLIB`
     now says it is for MCCP. `src/frontend/protocol_vocab.json` stays: the ProtocolVocab ctest
     reads it and mume3d's `tests/protocol_smoke.gd` checks its copy against it.
   - **No settings** (the coordinator's added ask, `a53eba45`): no QSettings, no MMapper2.conf, no
     `MMAPPER_PROFILE_PATH`, nothing written on exit; see the next section.

## No settings: what is in memory now

`Configuration` is a plain struct with MMapper's defaults (`mume.org` port 4242, TLS required
when OpenSSL is there, proxy port 4242 on localhost, frontend off on 4243, Latin-1 to the user,
the clock's built-in epoch). `main()` fills it from the command line, and nothing else ever
reads or writes a file:

- **The remembered login** (MMapper.Session.RememberLogin): once MUME accepts the login relayed
  while it was asked for, account and pass phrase go to `config.account` in memory, and the
  next connection of the same run logs in by itself (GMCP Char.Login). `remember: false` clears
  them. A new run remembers nothing.
- **The user's Log rules**: `MMapper.Log.SetRule`/`.DeleteRule` from the driving frontend change
  the in-memory user layer (and a default switched off); no `MMapper-log-rules.json`, no `.bak`.
- **The MUME clock**: what the clock learns (epoch, precision) is kept for the run only; each
  run starts from the built-in epoch and relearns precision, as each connection already did.
- **Parser settings**: the command prefix and the emoji switches are gone with their features.

### What mume3d has to take over

- **Store the user's Log rules itself and send them again** with `MMapper.Log.SetRule` (and
  `.DeleteRule` for switched-off defaults) after every start of the backend; a fresh backend has
  an empty user layer. Rule ids restart at `u1` each run.
- **Store the login itself if it wants one across runs.** `rememberedAccount` is null after
  every start until a login is remembered again; `rememberUnavailable` is never sent, and
  `remember-unavailable` never returned. The login dialog's text "MMapper keeps it in the system
  keychain" (`hud/login_dialog.gd`) is no longer true.
- **The clock** relearns precision every run (and every connection, as before); mume3d sees
  `MMapper.Time.State` start imprecise after a restart.
- **Start options** come only from the command line: `--mume-host`, `--mume-port`,
  `--allow-insecure`, `--proxy-port`, `--listen-any`, `--frontend-port` (needed to get the
  WebSocket at all), `--no-frontend`. Whatever starts the backend must pass them.
- **Reconnecting**: there is no `_connect`. When MUME closes, the session stays open and idle;
  to play again the client closes the session (telnet: disconnect; frontend: release the
  session) and opens a new one, which connects afresh.

## Protocol changes

The mume3d spec, `docs/specs/mmapper_frontend_protocol_spec.md`, has not been changed: mume3d was
read-only for this work.

### First cut

1. **`MMapper.Map.Position`** is what MUME reports, sent at the end of each room display:
   `serverId` (left out when MUME gave none), `name`, `area`, `terrain`, and `exits` keyed
   `n e s w u d` as `{"serverId": n, "hidden": true}` (each when given). Removed: `id`,
   `externalId`, `fingerprint`, `layout` and `ridable`. The last one is replayed to a later
   frontend while MUME is connected.
2. **`MMapper.Weather.Ground`**: `room` is `{"serverId": n}` only, left out without an id.
3. **`MMapper.Room.Contents`**: `externalId` removed; `serverId` from the last position.
4. **`MMapper.Session.State`**: `mapLoaded`, `mapName`, `mapRooms`, `mapGeneration` removed.
5. **`MMapper.Log`**: no wire change; rules' `outdoors` is accepted and ignored.

### Second cut (all from "no settings")

6. **`MMapper.Log.Rules`**: `file` and `fileVersion` are no longer sent.
7. **`MMapper.Log.RuleSaved`**: the errors `unwritable` and `newer-file` no longer occur
   (`invalid-rule` and `read-only` remain).
8. **`MMapper.Session.State`**: `rememberUnavailable` is never sent;
   **`MMapper.Session.Error`** `remember-unavailable` is never sent.

No package was added. Removing the commands and the emojis changes no package: the text a
`_` line or an emoji line produces is now MUME's own answer.

What mume3d reads that the first cut breaks (under `src/runtime/session`): `mume_link.gd`
(`room_key()`, `external_id()`, `room_token()` fall back to `externalId`/`fingerprint`),
`map_match.gd` (`mapName`/`mapRooms`/`mapGeneration`, `fingerprint`), `action_facts.gd`
(`ridable`), `room_contents.gd` (`external_id`, now always -1), `protocol_frames.gd` and
`features/room_dossier.gd` (old fields). The second cut adds `important_log.gd` (keeps `file`,
harmless) and `hud/login_dialog.gd` (`rememberUnavailable`, now never set; keychain wording).

## Building and running

```sh
cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_CXX_COMPILER_LAUNCHER=ccache -DCMAKE_C_COMPILER_LAUNCHER=ccache \
      -DWITH_WEBSOCKET=ON
cmake --build build --parallel
(cd build && QT_QPA_PLATFORM=offscreen ctest)

build/src/mmapper-core --frontend-port 4243
```

| option | default |
| --- | --- |
| `--mume-host <host>` | `mume.org` |
| `--mume-port <port>` | 4242 |
| `--allow-insecure` | off: TLS required. TLS is always tried first; this allows a plain-text fallback |
| `--proxy-port <port>` | 4242 |
| `--listen-any` | off: the proxy port listens on localhost only |
| `--frontend-port <port>` | the frontend WebSocket is off; this turns it on (loopback only) |
| `--no-frontend` | turns it off again |

Ctrl-C and SIGTERM shut the backend down cleanly. The log goes to stderr.

## Tests

`ctest`: **23/23 pass** (21 QTest executables, ProtocolVocab, NoAbsoluteHomePaths), with
**440 QTest cases, 0 failing** (443 after the first cut). Deleted with their code: TestGlobal's
emojiTest, testclock's clockStringsTest, TestLogRules' saveLoadTest and newerFileTest (the
rules file). Changed: TestLogRules' precedence and error-code tests (no file), a new
`userRulesTest` (in-memory rules, `u<n>` naming, no `file` key), TestFrontend's logRulesTest and
rememberLoginTest (no keychain).

## Functional checks

The scripts are outside the repository, in
`/tmp/claude-1000/-home-aza-mume/cbf166c9-8bb6-58ee-a387-7483ca507439/scratchpad/core-check/`
(`check_offline.py`, `check_live.py`, `wsclient.py`). The offline one now also types
`_help`, `_time`, `_lookexits` and `north` on the telnet port. After both runs
`~/.config/MUME/MMapper2.conf` kept its old mtime (13:11), the empty profile file stayed
empty, and `pgrep -x mmapper-core` found nothing.

### a) Offline: a fake MUME (TLS, self-signed) on 127.0.0.1:18765

```
== telnet client on the proxy port received (ANSI kept, telnet IAC removed):
  | \e[1;37;46mWelcome to MMapper!\e[0;37;46m (version v26.06.0-...-g1d00219e)\e[0m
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
== the telnet client's lines as (fake) MUME received them:
  > _help
  > _time
  > _lookexits
  > north
== frontend frames: 27 (Char.Name/StatusVars/Vitals, Room.Info, Comm.Group, 4 Log.Line, Log.Rules,
   Map.Position, Room.Contents, 2 Session.State, 11 Terminal.Output, Weather.Event, Weather.Ground)
MMapper.Session.State {"echo":true,"game":"playing",...,"rememberedAccount":null,"role":"observing","trade":1,"upstream":"connected","viewer":"unknown"}
MMapper.Map.Position {"area":"Bree","exits":{"e":{"hidden":true,"serverId":12347},"n":{"serverId":12346}},"name":"The Prancing Pony","serverId":12345,"terrain":"INDOORS"}
MMapper.Terminal.Output {"encoding":"utf-8","format":"ansi","goAhead":false,"source":"mud","text":"The Prancing Pony\r\n"}
MMapper.Room.Contents {"entered":true,"objects":[{"container":true,...,"keyword":"barrel",...}],"roomKey":"12345","seen":true,"serverId":12345,...}
MMapper.Log.Line {"about":"group","plain":"Gandalf tells the group 'all west'","priority":10,"route":"screen","rule":"d.tag.comm.gtell",...}
MMapper.Log.Rules {"defaults":1740,"disabled":[],"inactive":[...],...}   (no "file")
== checks: PASS telnet got the room, Session.State, Terminal.Output, Map.Position with serverId
   12345, Comm.Group, Log.Line, _help/_time/_lookexits/north reach MUME unchanged, no MMapper help
   in the terminal.   backend exit code 0
```

### b) Live and read-only, against mume.org:4242

A telnet client and a frontend watched for 10 seconds; nothing was typed. Then SIGINT.

```
== telnet client got 811 bytes; telnet commands: fffd18 fffd1f fffd2a fffbc9 fffb19 fff9
  |                                ***  MUME IX  ***
  |                               In progress at FIRE
  | If you have never played MUME before, type NEW to create a new character,
  | By what name do you wish to be known?
== frontend frames: Client.GUI 1, Client.Map 1, Comm.Channel.List 1, MMapper.Session.State 3, MMapper.Terminal.Output 17
   MMapper.Session.State {...,"game":"menu",...,"login":{"kind":"name","serial":1,"text":"By what name do you wish to be known?"},...}
== backend log: [core] MUME mume.org 4242 (encrypted only) ... Connection now encrypted ...
   Peer certificate common name: mume.org. ... [core] Exiting.   backend exit code 0
```

## Keeping in sync with `mume3d` and upstream

The cut is made of deletions where it could be: whole files, directories and CMake entries.
Kept files were cut locally, never moved, renamed or reformatted, so a merge from the fork's
`mume3d` branch (or upstream through it) stays a matter of re-deleting.

To merge new `mume3d` commits:

```sh
git switch exp/core-backend
git merge lachupe/mume3d
```

- **modify/delete conflicts** on anything this branch deleted: resolve by deleting again
  (`git rm <path>`). The deleted trees are `src/{display,opengl,mainwindow,preferences,client,
  media,adventure,roompanel,viewers,font,group,logger,timers,syntax,mapdata,mapfrontend,
  mapstorage,pathmachine}/`, everything in `src/map/` but CommandId, ExitDirection, PromptFlags,
  mmapper2room, roomid and sanitizer, everything in `src/mpi/` but mpifilter and
  RemoteSessionId, `src/clock/mumeclockwidget*` and `ClockStrings*`,
  `src/configuration/PasswordConfig*`, the `src/global/` files listed above (emojis, TabUtils,
  TextBuffer, progresscounter and the first cut's), `src/parser/AbstractParser-{Config,Utils}*`,
  `AbstractParser-Commands.h`, `DoorAction*`, `src/proxy/ProxyParserApi*`, the GUI's tests,
  `src/resources/` but `core.qrc`, `log/` and the licences, `external/{map,images,audio,
  qtkeychain}`, the packaging files and `.github/workflows/` but `build-clang-format.yml`.
  A new file a merge brings into one of those places goes too.
- **content conflicts** come from the kept files edited here: `src/CMakeLists.txt`,
  `tests/CMakeLists.txt`, `CMakeLists.txt`, `src/main.cpp`, `configuration/configuration.*`,
  `parser/abstractparser.*`, `parser/AbstractParser-Commands.cpp`, `proxy/proxy.*`,
  `proxy/MudTelnet.*`, `proxy/UserTelnet.cpp`, `proxy/connectionlistener.*`,
  `observer/gameobserver.*` and the fork's `frontend/` files. Keep this branch's side and add
  what the incoming change means for what is left; drop anything that brings back a setting,
  a command, the map or the GUI. Then build, run `ctest` and the two checks above.

A test merge with `git merge-tree --write-tree` (no branch or worktree touched) on 2026-11-29:
`lachupe/mume3d` is still at `32d9445d`, this branch's base, so merging it brings nothing and
conflicts nowhere. Merging upstream `origin/master` (`7cc85eec`, 5 commits beyond the fork's
base, among them a remote-editor rework) directly gives **47 conflicts: 33 modify/delete
(re-delete) and 14 content** (CMake lists, configuration, ConfigEnums, gameobserver, the user
parser, MudTelnet, connectionlistener, proxy). Before this cut (`36775eb8`) the same merge gave
45 (32 + 13); the fork's own `mume3d` branch gives 2 content conflicts against upstream.

## What does not work, or was not done

- mume3d has not been adapted, and the protocol spec in mume3d has not been updated.
- With OpenSSL available, a failed TLS handshake ends the attempt ("Unable to connect to MUME")
  and never reaches the WebSocket or plain-text fallback (upstream behaviour,
  `MumeFallbackSocket::advanceSocketType`). So `--allow-insecure` only matters without TLS.
- The frontend is off unless `--frontend-port` is given.
- `BUILD.md`, the website `docs/` and the README's upstream sections still describe the GUI.
- The `#ifdef Q_OS_WASM` paths in proxy/ and configuration/ are left as they were.
- Unused functions inside kept upstream files (AnsiTextUtils, Charset, mumeclock's text
  helpers, GameObserver's weather state) were left for the sake of cheap merges.
