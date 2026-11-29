#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2019 The MMapper Authors
// Author: Ulf Hermann <ulfonk_mennhar@gmx.de> (Alve)
// Author: Marek Krejza <krejza@gmail.com> (Caligor)
// Author: Nils Schimmelmann <nschimme@gmail.com> (Jahara)

#include "../configuration/configuration.h"
#include "../global/AnsiOstream.h"
#include "../global/StringView.h"
#include "../global/TextUtils.h"
#include "../map/CommandId.h"
#include "../map/PromptFlags.h"
#include "../map/mmapper2room.h"
#include "../proxy/ProxyParserApi.h"
#include "../proxy/telnetfilter.h"
#include "AbstractParser-Utils.h"
#include "Action.h"
#include "CommandQueue.h"
#include "DoorAction.h"
#include "RoomPosition.h"
#include "SendToUserSourceEnum.h"

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

#include <QObject>
#include <QString>

class GameObserver;
class MumeClock;

struct NODISCARD AbstractParserOutputs
{
public:
    virtual ~AbstractParserOutputs();

public:
    // sent to MudTelnet
    void onSendToMud(const QString &msg) { virt_onSendToMud(msg); }
    // sent to UserTelnet
    void onSendToUser(const SendToUserSourceEnum source, const QString &msg, const bool goAhead)
    {
        virt_onSendToUser(source, msg, goAhead);
    }
    // sent to the log
    void onLog(const QString &mod, const QString &msg) { virt_onLog(mod, msg); }

private:
    virtual void virt_onSendToMud(const QString &) = 0;
    virtual void virt_onSendToUser(SendToUserSourceEnum source, const QString &, bool goAhead) = 0;
    virtual void virt_onLog(const QString &mod, const QString &msg) = 0;
};

struct NODISCARD ParserCommonData final
{
public:
    QString exits; // nullString
    /// The exits of the last Room.Info.
    RoomInfoExits roomExits{};
    PromptFlagsType promptFlags;
    RoomTerrainEnum terrain = RoomTerrainEnum::UNDEFINED;

    // REVISIT: Is there any point to having a distinction between null and empty?
    std::optional<RoomArea> roomArea;
    std::optional<RoomName> roomName;
    std::optional<RoomDesc> roomDesc;
    std::optional<RoomContents> roomContents;

public:
    QString lastPrompt;
    /// The movement commands sent that MUME has not answered yet.
    CommandQueue queue;
    bool overrideSendPrompt = false;
};

class NODISCARD_QOBJECT ParserCommon : public QObject
{
    Q_OBJECT

protected:
    MumeClock &m_mumeClock;
    AbstractParserOutputs &m_outputs;
    ParserCommonData &m_commonData;

protected:
    explicit ParserCommon(QObject *const parent,
                          MumeClock &mumeClock,
                          AbstractParserOutputs &outputs,
                          ParserCommonData &commonData)
        : QObject{parent}
        , m_mumeClock{mumeClock}
        , m_outputs{outputs}
        , m_commonData{commonData}
    {}

protected:
    NODISCARD CommandQueue &getQueue() { return m_commonData.queue; }

protected:
    void log(const QString &a, const QString &b) { m_outputs.onLog(a, b); }

public:
    void sendToUser(const SendToUserSourceEnum source, const QString &s, const bool goAhead)
    {
        m_outputs.onSendToUser(source, s, goAhead);
    }

    void sendToUser(const SendToUserSourceEnum source, const QByteArray &arr)
    {
        sendToUser(source, QString::fromUtf8(arr), false);
    }
    void sendToUser(const SendToUserSourceEnum source, const std::string_view s)
    {
        sendToUser(source, mmqt::toQStringUtf8(s));
    }
    void sendToUser(SendToUserSourceEnum source, std::nullptr_t) = delete;
    void sendToUser(const SendToUserSourceEnum source, const char *const s)
    {
        if (s == nullptr) {
            throw std::invalid_argument("s");
        }
        sendToUser(source, std::string_view{s});
    }
    void sendToUser(const SendToUserSourceEnum source, const QString &s)
    {
        sendToUser(source, s, false);
    }

public:
    /// MUME's last prompt again, or "?>" before MUME has sent one.
    void sendPromptToUser();
};

class MumeXmlParserBase : public ParserCommon
{
private:
    ActionRecordMap m_actionMap;

protected:
    explicit MumeXmlParserBase(QObject *const parent,
                               MumeClock &mumeClock,
                               AbstractParserOutputs &outputs,
                               ParserCommonData &parserCommonData)
        : ParserCommon{parent, mumeClock, outputs, parserCommonData}
    {
        initActionMap();
    }
    ~MumeXmlParserBase() override;

private:
    void initActionMap();

protected:
    void parseExits(std::ostream &);
    NODISCARD bool evalActionMap(StringView line);

public:
    // accesses m_lastPrompt and m_queue,
    // but it's also only called from the proxy.
    void onReset();
};

/// The player's input on its way to MUME: MMapper's own commands (the command prefix, "_" by
/// default) are answered here, and the movement commands are counted for the parser.
// TODO: rename this to UserInputParser
class NODISCARD_QOBJECT AbstractParser final : public ParserCommon
{
    Q_OBJECT

private:
    ProxyMudConnectionApi &m_proxyMudConnection;

public:
    using HelpCallback = std::function<void(const std::string &name)>;
    using ParserCallback
        = std::function<bool(const std::vector<StringView> &matched, StringView args)>;
    struct NODISCARD ParserRecord final
    {
        std::string fullCommand;
        ParserCallback callback;
        HelpCallback help;
    };
    using ParserRecordMap = std::map<std::string, ParserRecord>;

private:
    ParserRecordMap m_specialCommandMap;
    NODISCARD static char getPrefixChar()
    {
        static const char &g_prefixChar = getConfig().parser.prefixChar;
        return g_prefixChar;
    }

public:
    explicit AbstractParser(MumeClock &,
                            ProxyMudConnectionApi &,
                            QObject *parent,
                            AbstractParserOutputs &outputs,
                            ParserCommonData &commonData);
    ~AbstractParser() override;

    void doMove(CommandEnum cmd);

protected:
    // command handling
    void performDoorCommand(ExitDirEnum direction, DoorActionEnum action);

public:
    NODISCARD bool parseUserCommands(const QString &command);

private:
    void parseSpecialCommand(StringView);
    NODISCARD bool parseSimpleCommand(const QString &str);

    void showDoorCommandHelp();
    void showMumeTime();
    /// `_lookexits`: one `look <side>` for each exit of MUME's last Room.Info, hidden ones left
    /// out; sent at once, on the player's command only. See ExitLookTracker.
    void doLookExits();
    void showHelp();
    void showCommandPrefix();
    void showHelpCommands(bool showAbbreviations);

    void showHeader(const QString &s);

    NODISCARD ExitDirEnum tryGetDir(StringView &words);

    void parseSetCommand(StringView view);

    NODISCARD bool setCommandPrefix(char prefix);

    void doConnectToHost();
    void doDisconnectFromHost();

    void initSpecialCommandMap();
    void addSpecialCommand(const char *s,
                           int minLen,
                           const ParserCallback &callback,
                           const HelpCallback &help);
    NODISCARD bool evalSpecialCommandMap(StringView args);

    void parseHelp(StringView words);

    NODISCARD bool parseDoorAction(DoorActionEnum dat, StringView words);

public:
    friend AbstractParser &operator<<(AbstractParser &self, const std::string_view s)
    {
        self.sendToUser(SendToUserSourceEnum::FromMMapper, s);
        return self;
    }
    inline void sendOkToUser() { send_ok(*this); }

private:
    void sendToMud(const QByteArray &msg) = delete;
    void sendToMud(const QString &msg) { m_outputs.onSendToMud(msg); }

private:
    void executeMudCommand(const QString &command);

public slots:
    void slot_parseNewUserInput(const TelnetData &);
};

NODISCARD extern QString normalizeStringCopy(QString str);
