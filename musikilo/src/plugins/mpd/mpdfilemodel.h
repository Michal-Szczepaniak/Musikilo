#ifndef MPDFILEMODEL_H
#define MPDFILEMODEL_H

#include <QObject>

#include <src/filemodelinterface.h>

#include <mpd/networkaccess.h>

class MPDFileModel : public FileModelInterface
{
    Q_OBJECT
public:
    explicit MPDFileModel(NetworkAccess *mpd, QObject *parent = nullptr);

    int rowCount(const QModelIndex & parent = QModelIndex()) const;

    QVariant data(const QModelIndex & index, int role = Qt::DisplayRole) const;

    void getFilesList(QString path);
    bool isSearchable() const { return true; };
    void search(QString query);

protected:
    QHash<int, QByteArray> roleNames() const;

signals:
    void getMPDFilesList(QString path);
    void searchMPDTracks(QVariant request);

public slots:
    void onFilesReady(QList<QObject*> *filesList);
    void onSearchReady(QList<MpdTrack*> *tracks);

private:
    NetworkAccess *_mpd;
    QList<MpdFileEntry*> _filesList;
    QString _searchQuery;

    QString getPreviousPath(MpdFileEntry *file);
};

#endif // MPDFILEMODEL_H
