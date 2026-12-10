#include "passwordcipher.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMessageAuthenticationCode>
#include <QSaveFile>
#include <QStandardPaths>

static const int keySize = 32;
static const int nonceSize = 16;
static const int macSize = 32;

QString PasswordCipher::encrypt(const QString &password)
{
    if (!loadKey() && !createKey()) return QString();

    const QByteArray nonce = randomBytes(nonceSize);
    if (nonce.isEmpty()) return QString();

    const QByteArray data = nonce + applyKeystream(password.toUtf8(), nonce);

    return QString::fromLatin1((authenticationCode(data) + data).toBase64());
}

QString PasswordCipher::decrypt(const QString &encrypted, bool *ok)
{
    *ok = false;

    const QByteArray raw = QByteArray::fromBase64(encrypted.toLatin1());
    if (raw.size() < macSize + nonceSize || !loadKey()) return QString();

    const QByteArray data = raw.mid(macSize);
    if (authenticationCode(data) != raw.left(macSize)) return QString();

    *ok = true;

    return QString::fromUtf8(applyKeystream(data.mid(nonceSize), data.left(nonceSize)));
}

bool PasswordCipher::loadKey()
{
    if (!_key.isEmpty()) return true;

    QFile file(keyPath());
    if (!file.open(QIODevice::ReadOnly)) return false;

    const QByteArray key = file.readAll();
    if (key.size() != keySize) {
        qWarning() << "Invalid password key:" << file.fileName();
        return false;
    }

    _key = key;

    return true;
}

bool PasswordCipher::createKey()
{
    if (QFile::exists(keyPath())) return false;

    const QByteArray key = randomBytes(keySize);
    if (key.isEmpty() || !QDir().mkpath(QFileInfo(keyPath()).path())) return false;

    QSaveFile file(keyPath());
    if (!file.open(QIODevice::WriteOnly)
            || !file.setPermissions(QFile::ReadOwner | QFile::WriteOwner)
            || file.write(key) != key.size()
            || !file.commit()) {
        qWarning() << "Couldn't save password key:" << file.errorString();
        return false;
    }

    _key = key;

    return true;
}

// HMAC-SHA256 in counter mode, as Qt has no cipher of its own
QByteArray PasswordCipher::applyKeystream(const QByteArray &data, const QByteArray &nonce) const
{
    const QByteArray key = hmac("encryption", _key);
    QByteArray result = data;
    QByteArray block;

    for (int i = 0; i < result.size(); i++) {
        const int offset = i % keySize;
        if (offset == 0) block = hmac(nonce + QByteArray::number(i / keySize), key);

        result[i] = char(result.at(i) ^ block.at(offset));
    }

    return result;
}

QByteArray PasswordCipher::authenticationCode(const QByteArray &data) const
{
    return hmac(data, hmac("authentication", _key));
}

QString PasswordCipher::keyPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/password.key";
}

QByteArray PasswordCipher::randomBytes(int count)
{
    QFile file("/dev/urandom");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Unbuffered)) return QByteArray();

    const QByteArray bytes = file.read(count);

    return bytes.size() == count ? bytes : QByteArray();
}

QByteArray PasswordCipher::hmac(const QByteArray &data, const QByteArray &key)
{
    return QMessageAuthenticationCode::hash(data, key, QCryptographicHash::Sha256);
}
