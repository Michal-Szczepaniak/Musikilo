#ifndef PASSWORDCIPHER_H
#define PASSWORDCIPHER_H

#include <QByteArray>
#include <QString>

class PasswordCipher
{
public:
    QString encrypt(const QString &password);
    QString decrypt(const QString &encrypted, bool *ok);

private:
    bool loadKey();
    bool createKey();
    QByteArray applyKeystream(const QByteArray &data, const QByteArray &nonce) const;
    QByteArray authenticationCode(const QByteArray &data) const;

    static QString keyPath();
    static QByteArray randomBytes(int count);
    static QByteArray hmac(const QByteArray &data, const QByteArray &key);

private:
    QByteArray _key;
};

#endif // PASSWORDCIPHER_H
