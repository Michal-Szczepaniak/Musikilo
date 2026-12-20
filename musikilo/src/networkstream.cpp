#include "networkstream.h"

#include <QDebug>
#include <QNetworkAccessManager>
#include <QNetworkReply>

static constexpr qint64 MaxAhead = 16 * 1024 * 1024;
static constexpr qint64 KeepBehind = 1024 * 1024;
static constexpr qint64 MaxGap = 256 * 1024;
static constexpr qint64 ReadBufferSize = 1024 * 1024;

NetworkStream::NetworkStream(const QNetworkRequest &request, QObject *parent) : QIODevice(parent), _request(request)
{
    open(QIODevice::ReadOnly | QIODevice::Unbuffered);

    _worker.moveToThread(&_thread);
    _thread.start();

    QMetaObject::invokeMethod(&_worker, [this] {
        QMutexLocker locker(&_mutex);
        _manager = new QNetworkAccessManager(&_worker);
        startRequest(0);
    });
}

NetworkStream::~NetworkStream()
{
    abort();

    QMetaObject::invokeMethod(&_worker, [this] {
        QMutexLocker locker(&_mutex);
        dropReply();
        delete _manager;
        _manager = nullptr;
    }, Qt::BlockingQueuedConnection);

    _thread.quit();
    _thread.wait();
}

void NetworkStream::abort()
{
    QMutexLocker locker(&_mutex);
    _aborted = true;
    _changed.wakeAll();
}

bool NetworkStream::isSequential() const
{
    return false;
}

qint64 NetworkStream::size() const
{
    QMutexLocker locker(&_mutex);
    while (_size < 0 && !_failed && !_aborted) {
        _changed.wait(&_mutex);
    }

    return qMax<qint64>(_size, 0);
}

bool NetworkStream::seek(qint64 position)
{
    if (!QIODevice::seek(position)) return false;

    QMutexLocker locker(&_mutex);
    _readPosition = position;
    return true;
}

qint64 NetworkStream::readData(char *data, qint64 maxSize)
{
    QMutexLocker locker(&_mutex);
    const qint64 position = pos();
    _readPosition = position;

    while (!_failed && !_aborted) {
        if (_size >= 0 && position >= _size) return 0;

        if (position < _offset || position > end() + MaxGap) {
            _data.clear();
            _offset = position;
            _restart = true;
        }

        if (position < end()) {
            const qint64 count = qMin(maxSize, end() - position);
            memcpy(data, _data.constData() + (position - _offset), count);
            _readPosition = position + count;
            trim();
            queueFill();
            return count;
        }

        queueFill();
        _changed.wait(&_mutex);
    }

    return -1;
}

qint64 NetworkStream::writeData(const char *, qint64)
{
    return -1;
}

void NetworkStream::fill()
{
    QMutexLocker locker(&_mutex);
    _fillQueued = false;

    if (_restart) {
        _restart = false;
        dropReply();
    }

    if (_reply) {
        readReply();
    } else {
        requestMore();
    }
}

void NetworkStream::onFinished()
{
    QMutexLocker locker(&_mutex);

    if (_replyPosition != end()) {
        dropReply();
        return;
    }

    if (!readHeaders()) {
        if (!_failed) fail(_reply->errorString());
        return;
    }

    const QByteArray rest = _reply->readAll();
    _data += rest;
    _replyPosition += rest.size();
    _replyReceived = _replyReceived || !rest.isEmpty();

    const bool received = _replyReceived;
    const QString error = _reply->errorString();
    dropReply();
    _changed.wakeAll();

    if (end() >= _size) return;

    if (!received) {
        fail(error);
        return;
    }

    qWarning() << "Network stream interrupted at" << end() << "of" << _size << ":" << error;
    requestMore();
}

void NetworkStream::requestMore()
{
    if (_reply || _failed || _aborted || end() >= _size || end() - _readPosition >= MaxAhead) return;

    startRequest(end());
}

void NetworkStream::startRequest(qint64 position)
{
    QNetworkRequest request(_request);
    request.setRawHeader("Range", "bytes=" + QByteArray::number(position) + "-");
    request.setTransferTimeout(QNetworkRequest::DefaultTransferTimeoutConstant);

    _reply = _manager->get(request);
    _reply->setReadBufferSize(ReadBufferSize);
    _replyPosition = position;
    _replyReceived = false;
    _headersRead = false;

    connect(_reply, &QNetworkReply::readyRead, &_worker, [this] {
        QMutexLocker locker(&_mutex);
        readReply();
    });
    connect(_reply, &QNetworkReply::finished, &_worker, [this] { onFinished(); });
}

void NetworkStream::dropReply()
{
    if (!_reply) return;

    disconnect(_reply, nullptr, &_worker, nullptr);
    _reply->abort();
    _reply->deleteLater();
    _reply = nullptr;
}

bool NetworkStream::readHeaders()
{
    if (_headersRead) return true;

    const int status = _reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status == 0) return false;

    qint64 size = 0;
    if (status == 206) {
        size = _reply->rawHeader("Content-Range").split('/').value(1).toLongLong();
    } else if (status == 200 && _replyPosition == 0) {
        size = _reply->header(QNetworkRequest::ContentLengthHeader).toLongLong();
    }

    if (size <= 0) {
        fail(QString("HTTP status %1 without a usable length").arg(status));
        return false;
    }

    _size = size;
    _headersRead = true;
    _changed.wakeAll();
    return true;
}

void NetworkStream::readReply()
{
    if (!readHeaders() || _replyPosition != end()) return;

    const qint64 room = MaxAhead - (end() - _readPosition);
    if (room <= 0) return;

    const QByteArray chunk = _reply->read(qMin(room, _reply->bytesAvailable()));
    if (chunk.isEmpty()) return;

    _data += chunk;
    _replyPosition += chunk.size();
    _replyReceived = true;
    _changed.wakeAll();
}

void NetworkStream::fail(const QString &reason)
{
    qWarning() << "Network stream failed:" << _request.url() << reason;
    _failed = true;
    dropReply();
    _changed.wakeAll();
}

void NetworkStream::queueFill()
{
    if (_fillQueued) return;

    _fillQueued = true;
    QMetaObject::invokeMethod(&_worker, [this] { fill(); }, Qt::QueuedConnection);
}

void NetworkStream::trim()
{
    const qint64 behind = _readPosition - _offset;
    if (behind <= 2 * KeepBehind) return;

    const qint64 count = behind - KeepBehind;
    _data.remove(0, count);
    _offset += count;
}

qint64 NetworkStream::end() const
{
    return _offset + _data.size();
}
