#ifndef CLIENTTABLEVIEWMODEL_H
#define CLIENTTABLEVIEWMODEL_H

#include <QObject>
#include <QAbstractTableModel>
#include <QList>
struct st_client
{
    QString ip;
    int state;
    QByteArray message;
    QString msgtime;
    void init()
    {
        ip = "";
        state = 0;
        message = "";
        msgtime = "";
    }
};
class ClientTableViewModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    explicit ClientTableViewModel(QObject *parent = 0);
    ~ClientTableViewModel();
    // 重写方法
    int rowCount(const QModelIndex &parent) const;
    int columnCount(const QModelIndex &parent) const;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const;
    QVariant data(const QModelIndex &index, int role) const;
    //bool setData(const QModelIndex &index, const QVariant &value, int role);
    // 外部接口
    void addClient(const st_client& client);
    void removeClient(QString ip = "");
    void setState(const QString& ip,const int& state);
    void setMessage(const QString& ip,const QByteArray& msg);
signals:

public slots:
private:
    QStringList header;
    QList<st_client> m_clientsList;
    QMap<QString,int> m_ipToRowMap;
};

#endif // CLIENTTABLEVIEWMODEL_H
