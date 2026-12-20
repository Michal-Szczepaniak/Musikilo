#ifndef NETWORKSTREAM_H
#define NETWORKSTREAM_H

#include <QIODevice>
#include <QMutex>
#include <QNetworkRequest>
#include <QThread>
#include <QWaitCondition>

class QNetworkAccessManager;
class QNetworkReply;

class NetworkStream : public QIODevice
{
    Q_OBJECT
public:
    explicit NetworkStream(const QNetworkRequest &request, QObject *parent = nullptr);
    ~NetworkStream();

    void abort();

    bool isSequential() const override;
    qint64 size() const override;
    bool seek(qint64 position) override;

protected:
    qint64 readData(char *data, qint64 maxSize) override;
    qint64 writeData(const char *data, qint64 maxSize) override;

private:
    void fill();
    void onFinished();
    void requestMore();
    void startRequest(qint64 position);
    void dropReply();
    bool readHeaders();
    void readReply();
    void fail(const QString &reason);
    void queueFill();
    void trim();
    qint64 end() const;

    QNetworkRequest _request;
    QThread _thread;
    QObject _worker;
    QNetworkAccessManager *_manager = nullptr;
    QNetworkReply *_reply = nullptr;
    qint64 _replyPosition = 0;
    bool _replyReceived = false;
    bool _headersRead = false;

    mutable QMutex _mutex;
    mutable QWaitCondition _changed;
    QByteArray _data;
    qint64 _offset = 0;
    qint64 _readPosition = 0;
    qint64 _size = -1;
    bool _restart = false;
    bool _fillQueued = false;
    bool _failed = false;
    bool _aborted = false;
};

#endif // NETWORKSTREAM_H
