// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2019 The MMapper Authors
// Author: Ulf Hermann <ulfonk_mennhar@gmx.de> (Alve)
// Author: Marek Krejza <krejza@gmail.com> (Caligor)
// Author: Nils Schimmelmann <nschimme@gmail.com> (Jahara)

#include "abstractparser.h"

#include "../clock/mumeclock.h"
#include "../global/Consts.h"
#include "../global/LineUtils.h"
#include "../global/StringView.h"
#include "../global/TextUtils.h"
#include "../global/logging.h"
#include "../global/parserutils.h"
#include "../map/CommandId.h"
#include "../map/ExitDirection.h"
#include "../proxy/proxy.h"
#include "Abbrev.h"
#include "AbstractParser-Commands.h"
#include "AbstractParser-Utils.h"
#include "CommandQueue.h"
#include "DoorAction.h"

#include <algorithm>
#include <cassert>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <QObject>
#include <QStringList>

using namespace char_consts;

AbstractParserOutputs::~AbstractParserOutputs() = default;

AbstractParser::AbstractParser(MumeClock &mc,
                               ProxyMudConnectionApi &proxyMudConnection,
                               QObject *const parent,
                               AbstractParserOutputs &outputs,
                               ParserCommonData &commonData)
    : ParserCommon{parent, mc, outputs, commonData}
    , m_proxyMudConnection{proxyMudConnection}
{
    initSpecialCommandMap();
}

MumeXmlParserBase::~MumeXmlParserBase() = default;
AbstractParser::~AbstractParser() = default;

void MumeXmlParserBase::onReset()
{
    m_commonData.promptFlags.reset();
    m_commonData.lastPrompt = "";
    getQueue().clear();
}

void MumeXmlParserBase::parseExits(std::ostream &os)
{
    os << mmqt::toStdStringUtf8(m_commonData.exits);
}

// NOTE: This is now fully redundant, since room sanitizer::sanitizeXXX()
// handles whitespace, removes ansi codes, and converts from Utf8 to ASCII.
//
QString normalizeStringCopy(QString string)
{
    // Remove ANSI first, since we don't want Utf8
    // transliterations to accidentally count as ANSI.
    ParserUtils::removeAnsiMarksInPlace(string);
    mmqt::toAsciiInPlace(string);
    string.remove(char_consts::C_CARRIAGE_RETURN);
    return string;
}

void AbstractParser::slot_parseNewUserInput(const TelnetData &data)
{
    const auto &line = data.line.getQByteArray();
    auto parse_and_send = [this, &line]() {
        sendToUser(SendToUserSourceEnum::NoLongerPrompted, "", true);

        auto parse = [this, &line]() -> bool {
            const QString input = mmqt::getCommand(line);

            try {
                return parseUserCommands(input);
            } catch (const std::exception &ex) {
                qWarning() << "Exception: " << ex.what();
                sendToUser(SendToUserSourceEnum::FromMMapper,
                           QString::asprintf("An exception occurred: %s\n", ex.what()));
                sendPromptToUser();
                return false;
            }
        };

        if (parse()) {
            sendToMud(QString::fromUtf8(line));
        }
    };

    switch (data.type) {
    case TelnetDataEnum::Backspace:
    case TelnetDataEnum::Empty:
        qWarning() << "unexpected Backspace or Empty command";
        sendToMud(QString::fromUtf8(line));
        break;
    case TelnetDataEnum::Prompt:
        qWarning() << "prompt sent from user to mud";
        sendToMud(QString::fromUtf8(line));
        break;
    case TelnetDataEnum::CRLF:
    case TelnetDataEnum::LF:
        parse_and_send();
        break;
    }
}

ExitDirEnum AbstractParser::tryGetDir(StringView &view)
{
    if (view.isEmpty()) {
        return ExitDirEnum::UNKNOWN;
    }

    auto word = view.takeFirstWord();
    for (const ExitDirEnum dir : ALL_EXITS_NESWUD) {
        if (const char *const lower = lowercaseDirection(dir);
            lower != nullptr && Abbrev{lower, 1}.matches(word)) {
            return dir;
        }
    }

    sendToUser(SendToUserSourceEnum::FromMMapper,
               QString("Unexpected direction: \"%1\"\n").arg(word.toQString()));
    throw std::runtime_error("bad direction");
}

void AbstractParser::showCommandPrefix()
{
    using namespace char_consts;
    const auto prefixChar = getPrefixChar();
    const auto quote = static_cast<char>((prefixChar == C_SQUOTE) ? C_DQUOTE : C_SQUOTE);
    sendToUser(SendToUserSourceEnum::FromMMapper,
               QString("The current command prefix is: %1%2%1 (e.g. %2help)\n")
                   .arg(quote)
                   .arg(prefixChar));
}

bool AbstractParser::setCommandPrefix(const char prefix)
{
    if (!isValidPrefix(prefix)) {
        return false;
    }
    setConfig().parser.prefixChar = prefix;
    getConfig().write();
    showCommandPrefix();
    return true;
}

void AbstractParser::doConnectToHost()
{
    m_proxyMudConnection.connectToMud();
}

void AbstractParser::doDisconnectFromHost()
{
    m_proxyMudConnection.disconnectFromMud();
}

void AbstractParser::showHelpCommands(const bool showAbbreviations)
{
    auto &map = this->m_specialCommandMap;

    struct NODISCARD record final
    {
        std::string from;
        std::string to;
    };

    std::vector<record> records;
    for (const auto &kv : map) {
        const auto &from = kv.first;
        const auto &to = kv.second.fullCommand;
        if (from.empty() || to.empty()) {
            throw std::runtime_error("internal havoc");
        }

        if (showAbbreviations || from == to) {
            records.emplace_back(record{from, to});
        }
    }

    if (records.empty()) {
        return;
    }

    std::sort(std::begin(records), std::end(records), [](const record &a, const record &b) {
        return a.from < b.from;
    });

    const auto prefixChar = getPrefixChar();
    char currentLetter = records[0].from[0];
    for (const auto &rec : records) {
        const auto thisLetter = rec.from[0];
        if (thisLetter != currentLetter) {
            currentLetter = thisLetter;
            sendToUser(SendToUserSourceEnum::FromMMapper, "\n");
        }

        if (rec.from == rec.to) {
            sendToUser(SendToUserSourceEnum::FromMMapper,
                       QString::asprintf("  %c%s\n", prefixChar, rec.from.c_str()));
        } else {
            sendToUser(SendToUserSourceEnum::FromMMapper,
                       QString::asprintf("  %c%-20s -> %c%s\n",
                                         prefixChar,
                                         rec.from.c_str(),
                                         prefixChar,
                                         rec.to.c_str()));
        }
    }
}

void AbstractParser::showHeader(const QString &s)
{
    // TODO: concatenate this another way
    QString result;
    result += "\n";
    result += s;
    result += "\n";
    result += QString(s.size(), C_MINUS_SIGN);
    result += "\n";
    sendToUser(SendToUserSourceEnum::FromMMapper, result);
}

void AbstractParser::showMumeTime()
{
    MumeClock &clock = m_mumeClock;
    const MumeMoment moment = clock.getMumeMoment();
    auto data = clock.toMumeTime(moment) + "\n";
    const MumeClockPrecisionEnum precision = clock.getPrecision();
    if (precision > MumeClockPrecisionEnum::DAY) {
        const MumeTimeEnum time = moment.toTimeOfDay();
        data += "It is currently ";
        if (time == MumeTimeEnum::DAWN) {
            data += "\033[31mdawn\033[0m";
        } else if (time == MumeTimeEnum::DUSK) {
            data += "\033[34mdusk\033[0m and will be night";
        } else if (time == MumeTimeEnum::NIGHT) {
            data += "\033[34mnight\033[0m";
        } else {
            data += "\033[33mday\033[0m";
        }
        data += " for " + clock.toCountdown(moment) + " more ticks.\n";

        // Moon data
        data += moment.toMumeMoonTime() + "\n";
        if (precision == MumeClockPrecisionEnum::MINUTE) {
            data += "The moon ";
            if (moment.moonPhase() == MumeMoonPhaseEnum::NEW_MOON) {
                data += "will change phases in";
            } else if (moment.isMoonBelowHorizon()) {
                data += "will rise in";
            } else {
                data += "will set in";
            }
            data += " " + moment.toMoonVisibilityCountDown() + " more ticks.\n";
        }
    }
    sendToUser(SendToUserSourceEnum::FromMMapper, data);
}

void AbstractParser::doLookExits()
{
    // The exits MUME itself listed for this room, never the map's: a hidden exit the player has
    // not found must not be named or looked along by MMapper (RoomDoors.h, HIDDEN DOORS), and one
    // MUME flags hidden is left for the player to look at by hand.
    QStringList sides;
    for (const ExitDirEnum dir : ALL_EXITS_NESWUD) {
        const RoomInfoExit &exit = m_commonData.roomExits[dir];
        if (!exit.exists || exit.hidden) {
            continue;
        }
        sides.append(QString::fromLatin1(lowercaseDirection(dir)));
    }
    if (sides.isEmpty()) {
        sendToUser(SendToUserSourceEnum::FromMMapper,
                   QString("MUME has listed no exits for this room yet.\n"));
        return;
    }
    for (const QString &side : sides) {
        sendToMud(QString("look %1\n").arg(side));
    }
    sendToUser(SendToUserSourceEnum::FromMMapper,
               QString("Looking %1.\n").arg(sides.join(QStringLiteral(", "))));
}

void AbstractParser::showDoorCommandHelp()
{
    showHeader("MMapper door help");

    showHeader("Door commands");
    for (const DoorActionEnum dat : ALL_DOOR_ACTION_TYPES) {
        const int cmdWidth = 6;
        sendToUser(SendToUserSourceEnum::FromMMapper,
                   QString("  %1%2 [dir] - executes \"%3 ... [dir]\"\n")
                       .arg(getPrefixChar())
                       .arg(getParserCommandName(dat).describe(), -cmdWidth)
                       .arg(QString{getCommandName(dat)}));
    }
}

void AbstractParser::showHelp()
{
    auto s = QString(
        "\n"
        "MMapper help:\n"
        "-------------\n"
        "\n"
        "Help commands:\n"
        "  %1help           - this help text\n"
        "  %1help commands  - the commands, %1help abbreviations with their short forms\n"
        "  %1help doors     - the door commands\n"
        "  %1help <command> - help for one command\n"
        "\n"
        "Other commands:\n"
        "  %1lookexits                 - look along each exit MUME listed\n"
        "  %1set [prefix [punct-char]] - change command prefix\n"
        "  %1time                      - display current MUME time\n"
        "  %1connect                   - connect to the MUD\n"
        "  %1disconnect                - disconnect from the MUD\n");

    sendToUser(SendToUserSourceEnum::FromMMapper, s.arg(getPrefixChar()));
}

void AbstractParser::doMove(const CommandEnum cmd)
{
    // REVISIT: should "look" commands be queued?
    assert(isDirectionNESWUD(cmd) || cmd == CommandEnum::LOOK);
    getQueue().enqueue(cmd);
}

void ParserCommon::sendPromptToUser()
{
    auto &overrideSendPrompt = m_commonData.overrideSendPrompt;
    if (overrideSendPrompt) {
        overrideSendPrompt = false;
        return;
    }

    auto &lastPrompt = m_commonData.lastPrompt;
    if (!lastPrompt.isEmpty()) {
        // REVISIT: Technically this is from MUME, but it's being duplicated here.
        sendToUser(SendToUserSourceEnum::DuplicatePrompt, lastPrompt, true);
        return;
    }

    sendToUser(SendToUserSourceEnum::SimulatedPrompt, QStringLiteral("?>"), true);
}

void AbstractParser::executeMudCommand(const QString &command)
{
    sendToUser(SendToUserSourceEnum::FromMMapper, "[" + command + "]\n");
    sendToMud(command + "\n");
    m_commonData.overrideSendPrompt = true;
}

// TODO: remove conversions to Qt types in this function
void AbstractParser::performDoorCommand(const ExitDirEnum direction, const DoorActionEnum action)
{
    QString command = getCommandName(action) + " exit";
    if (isNESWUD(direction)) {
        command += " ";
        command += QChar::fromLatin1(lowercaseDirection(direction)[0]);
    }
    executeMudCommand(command);
}
