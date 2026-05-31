#ifndef UDPTHREAD_H
#define UDPTHREAD_H

#include <QObject>
#include "interruptthread.h"
#include <QQueue>
#include <QMutex>
#include <QMutexLocker>
#include <QUdpSocket>
#include <QNetworkInterface>
#include <QSharedPointer>
#include <QJsonObject>
#include "qprotocolunit_global.h"
class UDPSocket;
class QPROTOCOLUNIT_EXPORT UDPThread : public InterruptThread
{
    Q_OBJECT
public:
    explicit UDPThread(QString connName = "", QVariantHash property = QVariantHash(), QObject *parent = 0);
    ~UDPThread();
    /**
     * @brief setClient
     * @param udp
     * @param host
     * @param port
     * @param localport
     * @param broad upd方式 单播-0/多播-1/组播-2
     * @param net 网卡
     * @param bindhost 绑定地址
     * @return
     */
    bool setClient(QUdpSocket* udp = NULL,QString host = "",int port = 0,int localport = 0, int broad = 0,
                   QNetworkInterface net = QNetworkInterface(), QString bindhost = "");
    void appendDataToClient(const QByteArray& data);
    bool deleteClient();
    QString clientName();
    QVariantHash clientProperty();
protected:
    void do_something();
    void do_once();
    void setSleep();
    void do_end();
signals:
    void sig_receiveData(QString host, QByteArray data);
    // 发送数据给client 内部用
    void sig_sendDataToClient(QByteArray data);
public slots:
    void slot_sendData(QByteArray data);
    void slot_sendSharedPointer(QSharedPointer<QByteArray> data);
private:
    UDPSocket* m_client;
    QUdpSocket* m_socket;
    QMutex m_clientMutex;
    QQueue<QByteArray> m_writeQue;
    QString m_host;
    int m_port;
    int m_localPort;
    int m_broad;
    QNetworkInterface m_net;
    QString m_bindhost;
    bool m_waitClose = false;
    QString m_connName;
    QVariantHash m_propertyMap;
};

#endif // UDPTHREAD_H
