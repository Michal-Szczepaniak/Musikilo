#ifndef FILEMODELINTERFACE_H
#define FILEMODELINTERFACE_H

#include <QAbstractListModel>

class FileModelInterface : public QAbstractListModel
{
    Q_OBJECT
public:
    enum FilesListRoles {
        Name = Qt::UserRole + 1,
        Path,
        isDir
    };

    FileModelInterface(QObject *parent = nullptr) : QAbstractListModel(parent) {};
    virtual ~FileModelInterface(){};

    virtual void getFilesList(QString path) = 0;
    virtual bool isSearchable() const = 0;
    virtual void search(QString query) = 0;

signals:
    void errorOccured(QString error);
};

#endif // FILEMODELINTERFACE_H
