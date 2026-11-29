// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2019 The MMapper Authors
// Author: Nils Schimmelmann <nschimme@gmail.com> (Jahara)

#include "AbstractParser-Commands.h"

#include "../global/CaseUtils.h"
#include "../global/Consts.h"
#include "../global/LineUtils.h"
#include "../global/StringView.h"
#include "../global/TextUtils.h"
#include "../global/View.h"
#include "../map/CommandId.h"
#include "Abbrev.h"
#include "AbstractParser-Utils.h"
#include "DoorAction.h"
#include "abstractparser.h"

#include <algorithm>
#include <functional>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

const Abbrev cmdConnect{"connect", 4};
const Abbrev cmdDisconnect{"disconnect", 4};
const Abbrev cmdHelp{"help", 2};
// One `look <side>` for each exit MUME listed (MMapper.Room.Look).
const Abbrev cmdLookExits{"lookexits", 5};
const Abbrev cmdSet{"set", 2};
const Abbrev cmdTime{"time", 2};

QByteArray getCommandName(const DoorActionEnum action)
{
#define CASE2(UPPER, s) \
    do { \
    case DoorActionEnum::UPPER: \
        return s; \
    } while (false)
    switch (action) {
        CASE2(OPEN, "open");
        CASE2(CLOSE, "close");
        CASE2(LOCK, "lock");
        CASE2(UNLOCK, "unlock");
        CASE2(PICK, "pick");
        CASE2(ROCK, "throw rock");
        CASE2(BASH, "bash");
        CASE2(BREAK, "cast 'break door'");
        CASE2(BLOCK, "cast 'block door'");
        CASE2(KNOCK, "knock");

    case DoorActionEnum::NONE:
        break;
    }

    // REVISIT: use "look" ?
    return "";
#undef CASE2
}

Abbrev getParserCommandName(const DoorActionEnum action)
{
#define CASE3(UPPER, s, n) \
    do { \
    case DoorActionEnum::UPPER: \
        return Abbrev{s, n}; \
    } while (false)
    switch (action) {
        CASE3(OPEN, "open", 2);
        CASE3(CLOSE, "close", 3);
        CASE3(LOCK, "lock", 3);
        CASE3(UNLOCK, "unlock", 3);
        CASE3(PICK, "pick", -1);
        CASE3(ROCK, "rock", -1);
        CASE3(BASH, "bash", -1);
        CASE3(BREAK, "break", -1);
        CASE3(BLOCK, "block", -1);
        CASE3(KNOCK, "knock", -1);
    case DoorActionEnum::NONE:
        break;
    }

    return Abbrev{};
#undef CASE3
}

NODISCARD static bool isCommand(const std::string &str, Abbrev abbrev)
{
    if (!abbrev) {
        return false;
    }

    auto view = StringView{str}.trim();
    if (view.isEmpty()) {
        return false;
    }

    const auto word = view.takeFirstWord();
    return abbrev.matches(word);
}

NODISCARD static bool isCommand(const std::string &str, const CommandEnum cmd)
{
    switch (cmd) {
    case CommandEnum::NORTH:
    case CommandEnum::SOUTH:
    case CommandEnum::EAST:
    case CommandEnum::WEST:
    case CommandEnum::UP:
    case CommandEnum::DOWN:
    case CommandEnum::FLEE:
        // REVISIT: Add support for 'charge' and 'escape' commands
        return isCommand(str, Abbrev{getLowercase(cmd), 1});

    case CommandEnum::SCOUT:
        return isCommand(str, Abbrev{getLowercase(cmd), 2});

    case CommandEnum::LOOK:
        return isCommand(str, Abbrev{getLowercase(cmd), 1}) || isCommand(str, Abbrev{"examine", 3});

    case CommandEnum::UNKNOWN:
    case CommandEnum::NONE:
        return false;
    }

    return false;
}

bool AbstractParser::parseUserCommands(const QString &input)
{
    if (input.startsWith(getPrefixChar())) {
        std::string s = mmqt::toStdStringUtf8(input);
        auto view = StringView{s}.trim();
        if (view.isEmpty() || view.takeFirstLetter() != getPrefixChar()) {
            sendToUser(SendToUserSourceEnum::FromMMapper, "Internal error. Sorry.\n");
        } else {
            parseSpecialCommand(view);
        }
        sendPromptToUser();
        return false;
    }

    return parseSimpleCommand(input);
}

bool AbstractParser::parseSimpleCommand(const QString &qstr)
{
    // Every line goes to MUME; the movement commands and a bare look are also counted, so
    // that the parser can tell which move a refusal or a room display answers.
    const std::string str = mmqt::toStdStringUtf8(qstr);
    for (const CommandEnum cmd : ALL_COMMANDS) {
        if (cmd == CommandEnum::NONE || cmd == CommandEnum::UNKNOWN || !isCommand(str, cmd)) {
            continue;
        }

        switch (cmd) {
        case CommandEnum::NORTH:
        case CommandEnum::SOUTH:
        case CommandEnum::EAST:
        case CommandEnum::WEST:
        case CommandEnum::UP:
        case CommandEnum::DOWN:
            doMove(cmd);
            break;

        case CommandEnum::LOOK:
            // if 'look' has arguments then it isn't valid for prespam
            if (StringView{str}.trim().countWords() == 1) {
                doMove(cmd);
            }
            break;

        case CommandEnum::FLEE:
        case CommandEnum::SCOUT:
        case CommandEnum::UNKNOWN:
        case CommandEnum::NONE:
            break;
        }
        break;
    }
    return true;
}

bool AbstractParser::parseDoorAction(const DoorActionEnum dat, StringView words)
{
    const auto dir = tryGetDir(words);
    if (!words.isEmpty()) {
        return false;
    }
    performDoorCommand(dir, dat);
    return true;
}

void AbstractParser::parseSetCommand(StringView view)
{
    const auto showSyntax = [this]() {
        sendToUser(SendToUserSourceEnum::FromMMapper,
                   QString("Syntax:\n  %1set prefix [punct-char]\n").arg(getPrefixChar()));
    };

    if (view.isEmpty()) {
        showSyntax();
        return;
    }

    auto first = view.takeFirstWord();
    if (!Abbrev{"prefix", 3}.matches(first)) {
        sendToUser(SendToUserSourceEnum::FromMMapper,
                   QString("Error: \"%1\" is not a valid variable name.\n").arg(first.toQString()));
        showSyntax();
        return;
    }

    if (view.isEmpty()) {
        showCommandPrefix();
        return;
    }

    auto next = view.takeFirstWord();
    if (next.length() == 3) {
        auto quote = next.takeFirstLetter();
        const bool validQuote = quote == char_consts::C_SQUOTE || quote == char_consts::C_DQUOTE;
        const auto prefix = next.takeFirstLetter();

        if (validQuote && isValidPrefix(prefix) && quote == next.takeFirstLetter()
            && quote != prefix && setCommandPrefix(prefix)) {
            return;
        }
    } else if (next.length() == 1) {
        const auto prefix = next.takeFirstLetter();
        if (setCommandPrefix(prefix)) {
            return;
        }
    }

    sendToUser(SendToUserSourceEnum::FromMMapper, "Invalid prefix.\n");
}

void AbstractParser::parseSpecialCommand(StringView wholeCommand)
{
    if (wholeCommand.isEmpty()) {
        sendToUser(SendToUserSourceEnum::FromMMapper, "Error: special command input is empty.\n");
        return;
    }

    if (evalSpecialCommandMap(wholeCommand)) {
        return;
    }

    const auto word = wholeCommand.takeFirstWord();
    sendToUser(SendToUserSourceEnum::FromMMapper,
               QString("Unrecognized command: %1\n").arg(word.toQString()));
}

void AbstractParser::parseHelp(StringView words)
{
    if (words.isEmpty()) {
        showHelp();
        return;
    }

    const auto topic = words.takeFirstWord();
    if (Abbrev{"abbreviations", 2}.matches(topic)) {
        showHelpCommands(true);
    } else if (Abbrev{"commands", 1}.matches(topic)) {
        showHelpCommands(false);
    } else if (Abbrev{"doors", 2}.matches(topic)) {
        showDoorCommandHelp();
    } else if (const auto it = m_specialCommandMap.find(toLowerUtf8(topic.getStdStringView()));
               it != m_specialCommandMap.end()) {
        it->second.help(it->second.fullCommand);
    } else {
        showHelp();
    }
}

void AbstractParser::initSpecialCommandMap()
{
    auto &map = m_specialCommandMap;
    map.clear();

    auto add = [this](Abbrev abb, const ParserCallback &callback, const HelpCallback &help) {
        addSpecialCommand(abb.getCommand(), abb.getMinAbbrev(), callback, help);
    };

    const auto makeSimpleHelp = [this](const std::string &help) {
        return [this, help](const std::string &name) {
            sendToUser(SendToUserSourceEnum::FromMMapper,
                       QString("Help for %1%2:\n"
                               "  %3\n"
                               "\n")
                           .arg(getPrefixChar())
                           .arg(mmqt::toQStringUtf8(name))
                           .arg(mmqt::toQStringUtf8(help)));
        };
    };

    qInfo() << "Adding special commands to the map...";

    // help is important, so it comes first

    add(
        cmdHelp,
        [this](const View<StringView> /*s*/, StringView rest) {
            this->parseHelp(rest);
            return true;
        },
        // TODO: create a parse tree, and show all of the help topics.
        makeSimpleHelp("Provides help."));

    // door actions
    for (const DoorActionEnum x : ALL_DOOR_ACTION_TYPES) {
        if (auto cmd = getParserCommandName(x)) {
            add(
                cmd,
                [this, x](const View<StringView> /*s*/, StringView rest) {
                    return parseDoorAction(x, rest);
                },
                makeSimpleHelp("Sets door action: " + std::string{cmd.getCommand()}));
        }
    }

    // misc commands
    add(
        cmdConnect,
        [this](const View<StringView> /*s*/, StringView /*rest*/) {
            this->doConnectToHost();
            return true;
        },
        makeSimpleHelp("Connect to the MUD."));
    add(
        cmdDisconnect,
        [this](const View<StringView> /*s*/, StringView /*rest*/) {
            this->doDisconnectFromHost();
            return true;
        },
        makeSimpleHelp("Disconnect from the MUD."));
    add(
        cmdSet,
        [this](const View<StringView> /*s*/, StringView rest) {
            this->parseSetCommand(rest);
            return true;
        },
        makeSimpleHelp("Displays or changes the command prefix: set prefix [punct-char]."));
    add(
        cmdTime,
        [this](const View<StringView> /*s*/, StringView rest) {
            if (!rest.isEmpty()) {
                return false;
            }
            this->showMumeTime();
            return true;
        },
        makeSimpleHelp("Displays the current MUME time."));
    add(
        cmdLookExits,
        [this](const View<StringView> /*s*/, StringView rest) {
            if (!rest.isEmpty()) {
                return false;
            }
            this->doLookExits();
            return true;
        },
        makeSimpleHelp("Sends `look <side>` once for each exit MUME listed in this room's "
                       "Room.Info, now, as an alias would; a hidden exit is left out. The "
                       "answers go to frontends as MMapper.Room.Look."));

    qInfo() << "Total commands + abbreviations: " << map.size();
}

void AbstractParser::addSpecialCommand(const char *const s,
                                       const int minLen,
                                       const ParserCallback &callback,
                                       const HelpCallback &help)
{
    const auto abb = Abbrev{s, minLen};
    if (!abb) {
        throw std::invalid_argument("s");
    }

    const auto len = abb.getLength();
    const auto min = std::max(1, abb.getMinAbbrev());
    const std::string fullName = abb.getCommand();
    std::string key = fullName;
    auto &map = m_specialCommandMap;
    for (int i = len; i >= min; --i) {
        assert(i >= 0);
        key.resize(static_cast<unsigned int>(i));
        auto it = map.find(key);
        if (it == map.end()) {
            map.emplace(key, ParserRecord{fullName, callback, help});
        } else {
            qWarning() << ("unable to add " + mmqt::toQStringUtf8(key) + " for " + abb.describe());
        }
    }
}

bool AbstractParser::evalSpecialCommandMap(StringView args)
{
    if (args.empty()) {
        return false;
    }

    auto first = args.takeFirstWord();
    auto &map = m_specialCommandMap;

    const std::string key = toLowerUtf8(first.getStdStringView());
    auto it = map.find(key);
    if (it == map.end()) {
        return false;
    }

    // REVISIT: add # of calls to the record?
    ParserRecord &rec = it->second;
    const auto &s = rec.fullCommand;
    const auto matched = std::vector<StringView>{StringView{s}};
    return rec.callback(matched, args);
}
