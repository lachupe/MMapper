// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2019 The MMapper Authors

#include "TestProxy.h"

#include "../src/global/TextUtils.h"
#include "../src/proxy/AbstractTelnet.h"
#include "../src/proxy/GmcpUtils.h"
#include "../src/proxy/PromptNewlines.h"
#include "../src/proxy/telnetfilter.h"
#include "mumeproto/GmcpMessage.h"
#include "mumeproto/GmcpModule.h"

#include <QByteArray>
#include <QDebug>
#include <QtTest/QtTest>

#ifndef MMAPPER_NO_ZLIB
#include <zlib.h>
#endif

void TestProxy::escapeTest()
{
    QCOMPARE(GmcpUtils::escapeGmcpStringData(R"(12345)"), QString(R"(12345)"));
    QCOMPARE(GmcpUtils::escapeGmcpStringData(R"(1.0)"), QString(R"(1.0)"));
    QCOMPARE(GmcpUtils::escapeGmcpStringData(R"(true)"), QString(R"(true)"));
    QCOMPARE(GmcpUtils::escapeGmcpStringData(R"("Hello")"), QString(R"(\"Hello\")"));
    QCOMPARE(GmcpUtils::escapeGmcpStringData("\\\n\r\b\f\t"), QString(R"(\\\n\r\b\f\t)"));
}

void TestProxy::gmcpMessageDeserializeTest()
{
    GmcpMessage gmcp1 = GmcpMessage::fromRawBytes(R"(Core.Hello { "Hello": "world" })");
    QCOMPARE(gmcp1.getName().toQByteArray(), QByteArray("Core.Hello"));
    QCOMPARE(gmcp1.getJson()->toQString(), mmqt::toQStringUtf8(R"({ "Hello": "world" })"));

    GmcpMessage gmcp2 = GmcpMessage::fromRawBytes(R"(Core.Goodbye)");
    QCOMPARE(gmcp2.getName().toQByteArray(), QByteArray("Core.Goodbye"));
    QVERIFY(!gmcp2.getJson());

    GmcpMessage gmcp3 = GmcpMessage::fromRawBytes(R"(External.Discord.Hello)");
    QCOMPARE(gmcp3.getName().toQByteArray(), QByteArray("External.Discord.Hello"));
    QVERIFY(!gmcp3.getJson());
}

void TestProxy::gmcpMessageSerializeTest()
{
    GmcpMessage gmcp1(GmcpMessageTypeEnum::CORE_HELLO);
    QCOMPARE(gmcp1.toRawBytes(), QByteArray("Core.Hello"));

    GmcpMessage gmcp2(GmcpMessageTypeEnum::CORE_HELLO, GmcpJson{"{}"});
    QCOMPARE(gmcp2.toRawBytes(), QByteArray("Core.Hello {}"));
}

void TestProxy::gmcpModuleTest()
{
    GmcpModule module1("Char 1");
    QCOMPARE(mmqt::toQByteArrayUtf8(module1.getNormalizedName()), QByteArray("char"));
    QCOMPARE(module1.getVersion().asUint32(), 1u);
    QVERIFY(module1.isSupported());

    GmcpModule module2("Char.Skills 1");
    QCOMPARE(mmqt::toQByteArrayUtf8(module2.getNormalizedName()), QByteArray("char.skills"));
    QCOMPARE(module2.getVersion().asUint32(), 1u);
    QVERIFY(!module2.isSupported());

    GmcpModule module3("Room");
    QCOMPARE(mmqt::toQByteArrayUtf8(module3.getNormalizedName()), QByteArray("room"));
    QCOMPARE(module3.getVersion().asUint32(), 0u);
    QVERIFY(module3.isSupported());
}

// The newline the proxy inserts after a prompt (Indemma FIX.215): the text that follows a prompt
// starts on a line of its own whether or not MUME sent a newline first, so the client's Line rules,
// which match from a line's start, never see the prompt in front of it.
void TestProxy::promptNewlinesTest()
{
    const auto prompt = QStringLiteral("o HP:Fine Mana:Burst>");
    const auto twiddler = QStringLiteral("|\b");

    {
        // Text after a prompt with no newline in front of it: one is missing.
        PromptNewlines lines;
        lines.sent(false, false, u"You are hungry.\n");
        lines.notePrompt();
        QVERIFY(!lines.isMissingNewline(true, false, prompt));
        lines.sent(true, false, prompt);
        QVERIFY(lines.wasPrompt());
        QVERIFY(lines.isMissingNewline(false, false, u"You flee head over heels.\n"));
        // MUME's own newline, with or without a carriage return: none missing.
        QVERIFY(!lines.isMissingNewline(false, false, u"\nYou flee head over heels.\n"));
        QVERIFY(!lines.isMissingNewline(false, false, u"\r\nYou flee head over heels.\n"));
        // A twiddler after the prompt stays on its line.
        QVERIFY(!lines.isMissingNewline(false, true, twiddler));
    }
    {
        // A command sent after the prompt: the user's own Enter ended the line.
        PromptNewlines lines;
        lines.notePrompt();
        lines.sent(true, false, prompt);
        lines.clearPrompt();
        QVERIFY(!lines.wasPrompt());
        QVERIFY(!lines.isMissingNewline(false, false, u"You flee head over heels.\n"));
    }
    {
        // A prompt after a line left open: it goes on a line of its own.
        PromptNewlines lines;
        lines.sent(false, false, u"Somebody tells you 'hi'");
        lines.notePrompt();
        QVERIFY(lines.isMissingNewline(true, false, prompt));
    }
    {
        // A prompt after a whole line (compact mode) or after a blank line: none missing.
        PromptNewlines compact;
        compact.sent(false, false, u"You are hungry.\n");
        compact.notePrompt();
        QVERIFY(!compact.isMissingNewline(true, false, prompt));
        PromptNewlines spaced;
        spaced.sent(false, false, u"You are hungry.\r\n\r\n");
        spaced.notePrompt();
        QVERIFY(!spaced.isMissingNewline(true, false, prompt));
    }
    QVERIFY(PromptNewlines::startsWithNewline(u"\r\nx"));
    QVERIFY(PromptNewlines::startsWithNewline(u"\nx"));
    QVERIFY(!PromptNewlines::startsWithNewline(u"x\n"));
    QVERIFY(!PromptNewlines::startsWithNewline(u""));
}

void TestProxy::telnetFilterTest()
{
    test::test_telnetfilter();
}

namespace { // anonymous

class NODISCARD RobustTelnet final : public AbstractTelnet
{
public:
    QByteArray sent;
    QByteArray text;

    RobustTelnet()
        : AbstractTelnet(TextCodecStrategyEnum::FORCE_UTF_8, TelnetTermTypeBytes{"unknown"})
    {}

    void feed(const QByteArray &bytes) { onReadInternal(TelnetIacBytes{bytes}); }

private:
    void virt_sendRawData(const TelnetIacBytes &data) final { sent += data.getQByteArray(); }
    void virt_sendToMapper(const RawBytes &data, bool) final { text += data.getQByteArray(); }
};

NODISCARD QByteArray bytesOf(std::initializer_list<unsigned char> list)
{
    QByteArray out;
    for (const unsigned char c : list) {
        out.append(static_cast<char>(c));
    }
    return out;
}

#ifndef MMAPPER_NO_ZLIB
// The start of a zlib stream holding these bytes, flushed so that all of them can be read.
NODISCARD QByteArray deflated(const QByteArray &bytes)
{
    z_stream stream{};
    if (deflateInit(&stream, Z_DEFAULT_COMPRESSION) != Z_OK) {
        return {};
    }
    QByteArray out(static_cast<int>(deflateBound(&stream, static_cast<uLong>(bytes.size()))) + 64,
                   '\0');
    stream.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(bytes.data()));
    stream.avail_in = static_cast<uInt>(bytes.size());
    stream.next_out = reinterpret_cast<Bytef *>(out.data());
    stream.avail_out = static_cast<uInt>(out.size());
    (void) deflate(&stream, Z_SYNC_FLUSH);
    out.resize(static_cast<int>(out.size() - stream.avail_out));
    deflateEnd(&stream);
    return out;
}
#endif

} // namespace

void TestProxy::telnetRobustTest()
{
    // Nothing the server sends may abort or throw out of the telnet reader.
    constexpr unsigned char IAC = 255, WILL = 251, DO = 253, DONT = 254, SB = 250, SE = 240;
    constexpr unsigned char CHARSET = 42, COMPRESS2 = 86, STATUS = 5, TTABLE_IS = 4;
    constexpr unsigned char IS = 0, SEND = 1;

    {
        // An unrequested CHARSET TTABLE-IS used to abort().
        RobustTelnet telnet;
        telnet.feed(bytesOf({IAC, WILL, CHARSET}));
        telnet.feed(bytesOf({IAC, SB, CHARSET, TTABLE_IS, 1, ';'}) + "UTF-8;8;1;"
                    + bytesOf({IAC, SE}) + "still here\r\n");
        QVERIFY(telnet.text.contains("still here"));
    }
#ifndef MMAPPER_NO_ZLIB
    {
        // A corrupt MCCP2 stream used to throw (or assert): compression is turned off instead.
        RobustTelnet telnet;
        telnet.feed(bytesOf({IAC, WILL, COMPRESS2}));
        telnet.sent.clear();
        telnet.feed(bytesOf({IAC, SB, COMPRESS2, IAC, SE}) + QByteArray(64, '\x7f'));
        QVERIFY(telnet.sent.contains(bytesOf({IAC, DONT, COMPRESS2})));
        telnet.feed("plain text\r\n");
        QVERIFY(telnet.text.contains("plain text"));

        // ... and is not accepted again on this connection.
        telnet.sent.clear();
        telnet.feed(bytesOf({IAC, WILL, COMPRESS2}));
        QVERIFY(!telnet.sent.contains(bytesOf({IAC, DO, COMPRESS2})));
    }
    {
        // A stream that breaks in the middle of a telnet sequence: the plain text after it
        // is read as text, not as the rest of that sequence.
        RobustTelnet telnet;
        telnet.feed(bytesOf({IAC, WILL, COMPRESS2}));
        telnet.feed(bytesOf({IAC, SB, COMPRESS2, IAC, SE})
                    + deflated(bytesOf({IAC, SB, STATUS, SEND})));
        telnet.feed(QByteArray(64, '\x7f'));
        telnet.feed("plain text\r\n");
        QVERIFY(telnet.text.contains("plain text"));
    }
#endif
    {
        // An empty subnegotiation (IAC SB IAC SE) read payload[0] of nothing.
        RobustTelnet telnet;
        telnet.feed(bytesOf({IAC, SB, IAC, SE}) + "after\r\n");
        QVERIFY(telnet.text.contains("after"));
    }
    {
        // A one-byte STATUS subnegotiation read payload[1] of nothing.
        RobustTelnet telnet;
        telnet.feed(bytesOf({IAC, WILL, STATUS}));
        telnet.feed(bytesOf({IAC, SB, STATUS, IAC, SE}) + "after\r\n");
        QVERIFY(telnet.text.contains("after"));
    }
    // STATUS SEND is answered with IAC SB STATUS IS ... in any state, so whether a
    // subnegotiation was processed shows in what was sent.
    const QByteArray statusSend = bytesOf({IAC, SB, STATUS, SEND, IAC, SE});
    const QByteArray statusIs = bytesOf({IAC, SB, STATUS, IS});
    const qsizetype overCap = 5 * 1024 * 1024;
    {
        // A subnegotiation over the size cap is dropped whole (had it been buffered whole,
        // the STATUS SEND would be answered); the text and subnegotiation after it are read.
        RobustTelnet telnet;
        telnet.feed(bytesOf({IAC, SB, STATUS, SEND}) + QByteArray(overCap, 'x') + bytesOf({IAC, SE})
                    + "after\r\n");
        QVERIFY(telnet.text.contains("after"));
        QVERIFY(!telnet.sent.contains(statusIs));
        telnet.feed(statusSend);
        QVERIFY(telnet.sent.contains(statusIs));
    }
    {
        // Escaped IACs (IAC IAC) count against the cap as well.
        RobustTelnet telnet;
        QByteArray escaped;
        escaped.fill(static_cast<char>(IAC), 2 * overCap);
        telnet.feed(bytesOf({IAC, SB, STATUS, SEND}) + escaped + bytesOf({IAC, SE}) + "after\r\n");
        QVERIFY(telnet.text.contains("after"));
        QVERIFY(!telnet.sent.contains(statusIs));
        telnet.feed(statusSend);
        QVERIFY(telnet.sent.contains(statusIs));
    }
    {
        // An oversized subnegotiation cut short by a nested IAC SB does not cost the next one.
        RobustTelnet telnet;
        telnet.feed(bytesOf({IAC, SB, STATUS, SEND}) + QByteArray(overCap, 'x') + bytesOf({IAC, SB})
                    + "after\r\n");
        QVERIFY(telnet.text.contains("after"));
        telnet.feed(statusSend);
        QVERIFY(telnet.sent.contains(statusIs));
    }
}

QTEST_MAIN(TestProxy)
