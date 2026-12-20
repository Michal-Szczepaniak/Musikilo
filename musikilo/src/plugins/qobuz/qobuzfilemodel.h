#ifndef QOBUZFILEMODEL_H
#define QOBUZFILEMODEL_H

#include "qobuzmanager.h"

#include <QObject>

#include <src/filemodelinterface.h>

class QobuzFileModel : public FileModelInterface
{
    Q_OBJECT
public:
    explicit QobuzFileModel(QobuzManager *manager, QObject *parent = nullptr);

    int rowCount(const QModelIndex & parent = QModelIndex()) const;

    QVariant data(const QModelIndex & index, int role = Qt::DisplayRole) const;

    void getFilesList(QString path);
    bool isSearchable() const { return true; };
    void search(QString query);

protected:
    QHash<int, QByteArray> roleNames() const;

public slots:
    void onGotFileList(QVector<QobuzManager::File> files);

private:
    QobuzManager *_manager;
    QVector<QobuzManager::File> _entries;
};

#endif // QOBUZFILEMODEL_H
