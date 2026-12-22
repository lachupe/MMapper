// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 The MMapper Authors

#include "TestSession.h"

#include "../external/indemma-libs/mumecore/src/core/MumeCore.h"
#include "../src/configuration/configuration.h"
#include "../src/display/prespammedpath.h"
#include "../src/global/progresscounter.h"
#include "../src/map/Map.h"
#include "../src/map/RawRoom.h"
#include "../src/mapdata/mapdata.h"
#include "SessionCore.h"
#include "mumetext/CombatLines.h"

#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#include <QtTest/QtTest>

namespace {

NODISCARD std::string gmcp(const std::string &text)
{
    return "\xff\xfa\xc9" + text + "\xff\xf0";
}

const std::string PROMPT = "<prompt>* HP:Fine&gt;</prompt>\xff\xf9";
const std::string RENT
    = "Erienal stores your stuff in the safe, and helps you into your chamber.\r\n";
const std::string MENU = "Account> \xff\xf9";
const std::string VOID = "You have been idle, and are pulled into a void.\r\n";
const std::string ROOM
    = R"({"id":20,"name":"Common Room","environment":"building","desc":"A fire burns.",)"
      R"("exits":{"n":{"id":21}}})";
const std::string OUTPUT = "MMapper.Terminal.Output";
const std::string POSITION = "MMapper.Map.Position";
const std::string LOG = "MMapper.Log.Line";
const std::string COMBAT = "MMapper.Combat.Event";

void loadMap()
{
    ExternalRawRoom room;
    room.setId(ExternalRoomId{1});
    room.setServerId(ServerRoomId{20});
    room.setPosition(Coordinate{0, 0, 0});
    room.setName(RoomName{"Common Room"});
    room.setDescription(RoomDesc{"A fire burns.\n"});
    room.setTerrainType(RoomTerrainEnum::INDOORS);
    room.exits[ExitDirEnum::NORTH].addExitFlags(ExitFlagEnum::EXIT);
    room.status = RoomStatusEnum::Permanent;
    ProgressCounter pc;
    sessionMapData().setCurrentMap(Map::fromRooms(pc, {room}, {}).modified);
}

class NODISCARD Session final
{
private:
    mmapper::MumeCore m_core;
    std::vector<mmapper::MumeCore::Package> m_seen;

public:
    Session()
    {
        loadMap();
        m_core.sendFromFrontend("Core.Hello", R"({"client":"TestSession","version":"1"})");
        subscribe();
        connect();
    }

    void subscribe()
    {
        m_core.sendFromFrontend(
            "Core.Supports.Set",
            R"(["MMapper.Session 1","MMapper.Terminal 1","MMapper.Map 1","MMapper.Log 1",)"
            R"("MMapper.Command 1","MMapper.Trade 1","MMapper.Inn 1","MMapper.Room 1",)"
            R"("MMapper.Input 1","MMapper.Char 1","MMapper.Combat 1"])");
        take();
    }
    void connect()
    {
        m_core.connected();
        feed("\xff\xfb\xc9");
    }
    void lose()
    {
        m_core.disconnected();
        take();
    }
    void feed(const std::string &text)
    {
        m_core.feedFromMud(text);
        std::ignore = m_core.takeToMud();
        take();
    }
    std::string request(const std::string &name, const std::string &json)
    {
        m_core.sendFromFrontend(name, json);
        const std::string toMud = m_core.takeToMud();
        take();
        return toMud;
    }
    std::string input(const std::string &id, const std::string &text)
    {
        return request("MMapper.Input.Command",
                       R"({"id":")" + id + R"(","text":")" + text + R"("})");
    }
    void enter(const std::string &name)
    {
        feed(gmcp(R"(Char.Name {"name":")" + name + R"("})") + gmcp("Room.Info " + ROOM) + PROMPT);
    }

    void clear() { m_seen.clear(); }
    NODISCARD bool has(const std::string_view name, const std::string_view needle = {}) const
    {
        return find(name, needle) >= 0;
    }
    NODISCARD int find(const std::string_view name, const std::string_view needle) const
    {
        for (size_t i = 0; i < m_seen.size(); ++i) {
            if (m_seen[i].name == name && m_seen[i].json.find(needle) != std::string::npos) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    NODISCARD std::string last(const std::string_view name, const std::string_view needle) const
    {
        for (auto it = m_seen.rbegin(); it != m_seen.rend(); ++it) {
            if (it->name == name && it->json.find(needle) != std::string::npos) {
                return it->json;
            }
        }
        return {};
    }

private:
    void take()
    {
        for (auto &package : m_core.takePackages()) {
            m_seen.push_back(std::move(package));
        }
    }
};

} // namespace

TestSession::TestSession() = default;
TestSession::~TestSession() = default;

void TestSession::echoTest()
{
    Session link;
    link.feed("Account pass phrase: \xff\xfb\x01\xff\xf9");
    QVERIFY(link.has("MMapper.Session.State", R"("echo":false)"));
    link.lose();
    link.clear();
    link.connect();
    QVERIFY(link.has("MMapper.Session.State", R"("echo":true)"));
    QVERIFY(!link.has("MMapper.Session.State", R"("echo":false)"));
    link.enter("Tester");
    QVERIFY(link.input("l", "look").find("look") != std::string::npos);
    QVERIFY2(link.has("MMapper.Command.State", R"("state":"sent")"),
             "a typed line is seen leaving after a link lost at the pass phrase");
    link.feed("A common room.\r\n" + PROMPT);
    QVERIFY(link.request("MMapper.Trade.Request", R"({"id":"s","action":"shop.list"})").find("list")
            != std::string::npos);
}

void TestSession::positionTest()
{
    Session game;
    game.enter("Tester");
    QVERIFY(game.has(POSITION, "Common Room"));
    game.clear();
    game.subscribe();
    QVERIFY2(game.has(POSITION, "Common Room"), "a late frontend is told the room");

    game.feed(VOID + PROMPT);
    std::ignore = game.input("b", "stand");
    game.clear();
    game.subscribe();
    QVERIFY2(game.has(POSITION, "Common Room"), "the void forgets no room");

    game.feed(RENT + MENU);
    game.clear();
    game.subscribe();
    QVERIFY2(!game.has(POSITION), "after a rent no room is named");
    game.feed(gmcp(R"(Char.Name {"name":"Other"})") + gmcp(R"(Event.Moved {"dir":"north"})"));
    QVERIFY(!game.has(POSITION));
    game.feed(gmcp("Room.Info " + ROOM) + PROMPT);
    QVERIFY2(game.has(POSITION, "Common Room"), "the next character's own room is told");

    game.lose();
    game.clear();
    game.subscribe();
    QVERIFY2(!game.has(POSITION), "nor is a room named after a lost link");
    game.connect();
    game.enter("Other");
    QVERIFY(game.has(POSITION, "Common Room"));
}

void TestSession::mapperKeepsItsRoomTest()
{
    Session game;
    game.enter("Tester");
    const auto room = sessionMapData().getCurrentRoomId();
    QVERIFY(room.has_value());

    std::ignore = game.input("n", "north");
    QCOMPARE(sessionPath().getQueue().size(), 1);
    game.feed(RENT + MENU);
    QVERIFY2(sessionMapData().getCurrentRoomId() == room, "a rent leaves the marker on the map");
    QVERIFY2(sessionPath().getQueue().isEmpty(), "but the steps typed ahead are over");
    game.lose();
    QVERIFY2(sessionMapData().getCurrentRoomId() == room, "and so does a lost link");
    game.connect();
    game.enter("Tester");
    QVERIFY(sessionMapData().getCurrentRoomId() == room);
}

void TestSession::logTest()
{
    const std::string bell = "A bell rings far away.\r\n";
    const std::string first = gmcp(R"(Char.StatusVars {"race":"Troll"})") + PROMPT;
    const std::string ranked = R"("priority":9)";
    Session game;
    std::ignore = game.request("MMapper.Log.SetRule",
                               R"({"requestId":"r","rule":{"text":"A bell rings far away.",)"
                               R"("priority":9,"when":{"race":["troll"]}}})");
    game.enter("Tester");
    game.feed(first + bell);
    QVERIFY(game.has(LOG, ranked));
    game.feed(RENT + MENU);
    game.enter("Other");
    game.clear();
    game.feed(bell);
    QVERIFY2(!game.has(LOG, ranked), "the next character is not of the last one's race");
    game.feed(first + bell);
    QVERIFY2(game.has(LOG, ranked), "the rule itself stays");
    game.lose();
    game.connect();
    game.enter("Other");
    game.clear();
    game.feed(bell);
    QVERIFY2(!game.has(LOG, ranked), "nor does a new connection start with a race");
}

void TestSession::markupTest()
{
    Session link;
    link.enter("Tester");
    link.feed("<room><name>Common Room</name>\r\n<description>A fire burns.\r\nIt is");
    link.feed("<exi");
    link.lose();
    link.connect();
    link.clear();
    link.feed("Welcome back to the land.\r\n");
    QVERIFY2(link.has(OUTPUT, "Welcome back"),
             "a tag cut by a lost link swallows nothing of the next connection");
    QVERIFY2(!link.has(OUTPUT, "It is"), "and half a line is not put before its first");
    link.enter("Tester");
    link.clear();
    link.feed("A bell rings far away.\r\n");
    QVERIFY(link.has(LOG, "A bell rings"));
    QVERIFY(!link.has(LOG, R"("room")"));
}

void TestSession::rentOfferTest()
{
    Session game;
    game.enter("Tester");
    game.feed(gmcp(R"(Room.Chars.Set [{"id":1,"name":"Erienal","type":"npc"}])"));
    game.clear();
    game.feed("<tell>Erienal tells you 'It will cost you 27 copper pennies per day.'</tell>\r\n"
              + RENT + MENU);
    QVERIFY(game.has("MMapper.Inn.Offer", "27 copper"));
}

void TestSession::roomExitsInHiddenReadTest()
{
    Session game;
    game.enter("Tester");
    QVERIFY(!game.request("MMapper.Input.Quiet", R"({"id":"q","text":"score"})").empty());
    game.clear();
    game.feed("Bob leads you north.\r\n"
              "<room><name>Common Room</name>\r\n<description>A fire burns.\r\n</description>"
              "<exits>Exits: north.\r\n</exits></room>"
              + PROMPT);
    const int name = game.find(OUTPUT, "Common Room");
    const int exits = game.find(OUTPUT, "Exits:");
    QVERIFY(name >= 0);
    QVERIFY(exits >= 0);
    QVERIFY2(game.find(OUTPUT, "Bob leads you") < name && name < exits,
             "the exits of a room shown during a hidden read come after its name");
}

void TestSession::colouredTellInQuietTest()
{
    Session game;
    game.enter("Tester");
    game.feed(gmcp(R"(Room.Chars.Set [{"id":5,"name":"ranger","type":"npc"}])"));
    QVERIFY(!game.request("MMapper.Input.Quiet", R"({"id":"q","text":"examine ranger"})").empty());
    game.clear();
    game.feed("The ranger looks tired.\r\n"
              "<tell>\x1b[32mA \x1b[1myoung ranger\x1b[0;32m tells you 'hi'\x1b[0m</tell>\r\n"
              "The ranger is in an excellent condition.\r\n\r\n"
              + PROMPT);
    QVERIFY2(game.has(OUTPUT, "tells you 'hi'"), "a coloured tell inside the answer is shown");
    QVERIFY(!game.has(OUTPUT, "looks tired"));
    QVERIFY(!game.has(OUTPUT, "excellent condition"));
    QVERIFY(game.has("MMapper.Input.Reply", R"("status":"done")"));
    QVERIFY(game.has("MMapper.Input.Reply", "excellent condition"));
    QVERIFY(!game.has("MMapper.Input.Reply", "tells you"));
}

void TestSession::mapperCommandTest()
{
    Session game;
    game.enter("Tester");
    const char prefix = getConfig().parser.prefixChar;
    QVERIFY2(game.input("m", prefix + std::string{"time"}).empty(),
             "MMapper's own command does not go to MUME");
    std::ignore = game.input("l", "look");
    const int dropped = game.find("MMapper.Command.State", R"("reason":"never left")");
    QVERIFY(dropped >= 0);
    QVERIFY(game.find("MMapper.Command.State", R"("state":"sent")") >= 0);
}

void TestSession::retireTest()
{
    const std::string asks = "If you retire now, you will not be able to unretire for 7 days. If "
                             "you really want to retire, please repeat that request.\r\n";
    const std::string retired
        = "Erienal stores your stuff in the safe, and helps you to your retirement home.\r\n";
    const std::string walk = gmcp(R"(Event.Moved {"dir":"north"})")
                             + gmcp(R"(Room.Info {"id":21,"name":"A Gate","desc":"A gate.",)"
                                    R"("environment":"building","exits":{"s":{"id":20}}})")
                             + PROMPT;
    const std::string look = gmcp("Room.Info " + ROOM) + PROMPT;
    const auto secondAfter = [&](const std::string &between, const std::string &answer) {
        Session game;
        game.enter("Tester");
        std::ignore = game.input("a", "rent retire");
        game.feed(asks + PROMPT);
        game.feed(between);
        std::ignore = game.input("b", "rent retire");
        game.clear();
        game.feed(answer);
        return game.last("MMapper.Command.State", R"("id":"b")");
    };
    const auto says = [](const std::string &json, const std::string_view words) {
        return json.find(words) != std::string::npos;
    };

    const std::string stayed = secondAfter(look, retired + MENU);
    QVERIFY2(says(stayed, R"("state":"done")"), "repeated in the same room it is the retirement");

    const std::string again = secondAfter(walk, asks + PROMPT);
    QVERIFY2(says(again, "asks to repeat"), "after a step MUME asks as for a first one");

    const std::string walked = secondAfter(walk, retired + MENU);
    QVERIFY2(says(walked, R"("state":"unclear")"), "after a step it is no repetition");
}

void TestSession::unnamedActionTest()
{
    Session game;
    game.enter("Tester");
    game.clear();
    for (int i = 1; i < OwnCastTracker::UNKNOWN_ACTION_TURNS; ++i) {
        game.feed("/\b");
    }
    QVERIFY2(!game.has(COMBAT), "a short wait is no action");
    game.feed("/\b");
    QVERIFY2(game.has(COMBAT, R"("detail":"busy")"),
             "a long wait without a spell is told as an action nobody named");
    game.clear();
    game.feed(PROMPT);
    QVERIFY2(game.has(COMBAT, R"("phase":"done")"), "and the prompt ends it");
}

int main(int argc, char **argv)
{
    enterSessionTest(argc, argv);
    TestSession test;
    return QTest::qExec(&test, argc, argv);
}
