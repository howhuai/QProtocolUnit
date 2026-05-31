#ifndef UDPSOCKET_H
#define UDPSOCKET_H

#include <QObject>
#include <QUdpSocket>
#include <QMutex>
#include <QNetworkInterface>

#include "qprotocolunit_global.h"

/// udp方式 单播/多播/组播
enum UdpBroadType
{
    broad_single,
    broad_multi,
    broad_group
};
class QPROTOCOLUNIT_EXPORT UDPSocket : public QObject
{
    Q_OBJECT
public:
    /**
     * @brief UDPSocket
     * @param host 数接接收端ip 组播模式时填写组播ip
     * @param port 数据接收端port 组播模式时填写组播port
     * @param localport 数据发送端发送的端口 组播模式时填写组播port
     * @param broad
     * @param parent
     */
    explicit UDPSocket(QString host,int port,int localport,int broad = 0, QNetworkInterface net = QNetworkInterface(),
                       QString bindhost = "", QObject *parent = 0);
    ~UDPSocket();
    bool setSocket(QUdpSocket* m_udp = NULL);
    bool readDataFromSocket(QByteArray& data,QString& host);
    bool writeDataToSocket(const QByteArray& data);
    void closeSocket();
    /**
     * @brief startConnectCheck
     * 检查连接状态 执行重连操作 单位毫秒
     */
    void startConnectCheck(int ms=5000);
private:
    bool connectCheck();
private slots:
    void slot_udpSocketStateChanged(QAbstractSocket::SocketState state);
    void slot_udpSocketErrorOccurred(QAbstractSocket::SocketError error);
    void slot_udpSocketReadyRead();
signals:
    void sig_udpSocketReadData(QString host, QByteArray data);
private:
    QUdpSocket* m_udpsocket;
    QString m_host;     // 远程主机
    int m_port;         // 远程端口
    int m_localport;    // 本地端口 本地接收数据使用的端口
    QMutex m_mutex;
    UdpBroadType m_broad;
    QNetworkInterface m_netInterface; // 网卡
    QString m_bindhost;
signals:

public slots:
};

#endif // UDPSOCKET_H
