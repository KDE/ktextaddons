/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "genericnetworkreplytest.h"
#include "genericnetworkreply.h"
#include <QNetworkReply>
#include <QSignalSpy>
#include <QTest>
QTEST_GUILESS_MAIN(GenericNetworkReplyTest)

using namespace Qt::Literals::StringLiterals;

namespace
{
class FakeNetworkReply : public QNetworkReply
{
public:
    FakeNetworkReply()
    {
        open(QIODevice::ReadOnly);
    }

    void abort() override
    {
    }

    [[nodiscard]] qint64 bytesAvailable() const override
    {
        return mData.size() + QNetworkReply::bytesAvailable();
    }

    void receive(int status, const QByteArray &data)
    {
        setAttribute(QNetworkRequest::HttpStatusCodeAttribute, status);
        mData += data;
        mReceived += data.size();
        Q_EMIT downloadProgress(mReceived, -1);
    }

    void finish(NetworkError e = NoError)
    {
        if (e != NoError) {
            setError(e, u"Bad Request"_s);
            Q_EMIT errorOccurred(e);
        }
        setFinished(true);
        Q_EMIT finished();
    }

protected:
    qint64 readData(char *data, qint64 maxSize) override
    {
        const qint64 size = qMin<qint64>(maxSize, mData.size());
        std::copy_n(mData.cbegin(), size, data);
        mData.remove(0, size);
        return size;
    }

private:
    QByteArray mData;
    qint64 mReceived = 0;
};
}

GenericNetworkReplyTest::GenericNetworkReplyTest(QObject *parent)
    : QObject{parent}
{
}

void GenericNetworkReplyTest::shouldReportServerError_data()
{
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<QString>("message");

    QTest::newRow("mistral") << R"({"object":"error","message":"Invalid value","code":"3051"})"_ba << u"Invalid value (Bad Request)"_s;
    QTest::newRow("mistral-detail") << R"({"detail":[{"msg":"Extra inputs"}]})"_ba << uR"({"detail":[{"msg":"Extra inputs"}]} (Bad Request))"_s;
    QTest::newRow("openai") << R"({"error":{"message":"Unknown model"}})"_ba << u"Unknown model (Bad Request)"_s;
    QTest::newRow("gemini-multiline") << "[{\n\"error\": {\n\"message\": \"Bad key\"\n}\n}\n]\n"_ba << u"Bad key (Bad Request)"_s;
    QTest::newRow("empty") << QByteArray() << u"Bad Request"_s;
    QTest::newRow("html") << "<html></html>"_ba << u"Bad Request"_s;
}

void GenericNetworkReplyTest::shouldReportServerError()
{
    // GIVEN
    QFETCH(QByteArray, body);
    QFETCH(QString, message);
    auto netReply = new FakeNetworkReply;
    GenericNetworkReply reply(netReply, GenericNetworkReply::RequestTypes::StreamingChat);
    QSignalSpy errorSpy(&reply, &GenericNetworkReply::errorOccurred);
    QSignalSpy finishedSpy(&reply, &GenericNetworkReply::finished);

    // WHEN
    netReply->receive(400, body);
    netReply->finish(QNetworkReply::ProtocolInvalidOperationError);

    // THEN
    QCOMPARE(errorSpy.count(), 1);
    QCOMPARE(errorSpy.at(0).at(1).toString(), message);
    QCOMPARE(finishedSpy.count(), 1);
    QVERIFY(reply.readResponse().response.isEmpty());
}

void GenericNetworkReplyTest::shouldNotReportCanceledRequest()
{
    // GIVEN
    auto netReply = new FakeNetworkReply;
    GenericNetworkReply reply(netReply, GenericNetworkReply::RequestTypes::StreamingChat);
    QSignalSpy errorSpy(&reply, &GenericNetworkReply::errorOccurred);
    QSignalSpy finishedSpy(&reply, &GenericNetworkReply::finished);

    // WHEN
    netReply->finish(QNetworkReply::OperationCanceledError);

    // THEN
    QCOMPARE(errorSpy.count(), 0);
    QCOMPARE(finishedSpy.count(), 1);
}

void GenericNetworkReplyTest::shouldReadStreamedContent()
{
    // GIVEN
    auto netReply = new FakeNetworkReply;
    GenericNetworkReply reply(netReply, GenericNetworkReply::RequestTypes::StreamingChat);

    // WHEN the content is a list of chunks, then a string
    netReply->receive(200, R"(data: {"choices":[{"delta":{"content":[{"type":"thinking","thinking":[{"type":"text","text":"Hmm"}]}]}}]})"_ba + "\n\n");
    netReply->receive(200, R"(data: {"choices":[{"delta":{"content":[{"type":"thinking","thinking":[]},{"type":"text","text":"Hello"}]}}]})"_ba + "\n\n");
    netReply->receive(200, R"(data: {"choices":[{"delta":{"content":" world"}}]})"_ba + "\n\ndata: [DONE]\n\n");
    netReply->finish();

    // THEN
    QCOMPARE(reply.readResponse().thinking, u"Hmm"_s);
    QCOMPARE(reply.readResponse().response, u"Hello world"_s);
}

#include "moc_genericnetworkreplytest.cpp"
