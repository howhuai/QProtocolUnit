#include "clienttableviewmodel.h"
#include <QTcpSocket>
#include <QDateTime>
ClientTableViewModel::ClientTableViewModel(QObject *parent) : QAbstractTableModel(parent)
{
    m_clientsList.clear();
    header.clear();
    m_ipToRowMap.clear();
    header<<tr("IP地址")<<tr("连接状态")<<tr("实时消息")<<tr("接收时间");
}

ClientTableViewModel::~ClientTableViewModel()
{

}

int ClientTableViewModel::rowCount(const QModelIndex &parent) const
{
    return m_clientsList.count();
}

int ClientTableViewModel::columnCount(const QModelIndex &parent) const
{
    return 4;
}

QVariant ClientTableViewModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if(role ==  Qt::DisplayRole && orientation == Qt::Horizontal)
    {
        return header.at(section);
    }
    return QVariant();
}

QVariant ClientTableViewModel::data(const QModelIndex &index, int role) const
{
    if(!index.isValid())
    {
        return QVariant();
    }
    //QVariant value = Qsqlqu::data(index,role);
    if(role ==  Qt::DisplayRole)
    {
        switch(index.column())
        {
        case 0:
            return m_clientsList.at(index.row()).ip;
            break;
        case 1:
            if(m_clientsList.at(index.row()).state == (int)QTcpSocket::ConnectedState)
            {
                return tr("已连接");
            }
            else if(m_clientsList.at(index.row()).state == (int)QTcpSocket::UnconnectedState)
            {
                return tr("已断开");
            }
            break;
        case 2:
            return m_clientsList.at(index.row()).message;
            break;
        case 3:
            return m_clientsList.at(index.row()).msgtime;
            break;
        default:
            return tr("未知");
        }
    }
    return QVariant();
}

//bool ClientTableViewModel::setData(const QModelIndex &index, const QVariant &value, int role)
//{
//    if(role == Qt::DisplayRole)
//    {
//        emit dataChanged(index,index);
//        return true;
//    }
//    return false;
//}

void ClientTableViewModel::addClient(const st_client& client)
{
    //使用begin和end通知view和委托 界面更改
    beginInsertRows(QModelIndex(),m_clientsList.count(),m_clientsList.count());
    m_clientsList.append(client);
    m_ipToRowMap.insert(client.ip,m_clientsList.count()-1);
    endInsertRows();

}

void ClientTableViewModel::removeClient(QString ip)
{
    if(ip != "")
    {
        if(!m_ipToRowMap.contains(ip)){
            return;
        }
        int row = m_ipToRowMap.value(ip);
        beginRemoveRows(QModelIndex(),row,row);
        m_clientsList.removeAt(row);
        m_ipToRowMap.remove(ip);
        endRemoveRows();
    }
    else
    {
        beginRemoveRows(QModelIndex(),0,m_clientsList.count()-1);
        m_clientsList.clear();
        m_ipToRowMap.clear();
        endRemoveRows();
    }
}

void ClientTableViewModel::setState(const QString &ip, const int &state)
{
    //获取要更改项的index
    if(!m_ipToRowMap.contains(ip))
    {
        return;
    }
    int row = m_ipToRowMap.value(ip);
    st_client c = m_clientsList.at(row);
    c.state = state;
    m_clientsList.replace(row,c);
    QModelIndex index = this->index(row,1);
    emit dataChanged(index,index);
}

void ClientTableViewModel::setMessage(const QString &ip, const QByteArray &msg)
{
    if(!m_ipToRowMap.contains(ip))
    {
        return;
    }
    int row = m_ipToRowMap.value(ip);
    st_client c = m_clientsList.at(row);
    c.message = msg;
    c.msgtime = QDateTime::currentDateTime().toString("hh:mm:ss");
    m_clientsList.replace(row,c);
    QModelIndex msgindex = this->index(row,2);
    QModelIndex timeindex = this->index(row,3);
    emit dataChanged(msgindex,timeindex);
}

