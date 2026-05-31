#include "udpsocket.h"
#include <QMutexLocker>
#include <QDebug>
#include "logmanager.h"
UDPSocket::UDPSocket(QString host, int port, int localport, int broad, QNetworkInterface net, QString bindhost, QObject *parent) : QObject(parent)
{
    m_udpsocket = NULL;
    m_host = host;
    m_port = port;
    m_localport = localport;
    m_broad = (UdpBroadType)broad;
    m_netInterface = net;
    m_bindhost = bindhost;
    if(m_host.isEmpty())
        m_host = "255.255.255.255";
    LOG_INFO() << tr("udpsocket create") << m_host << m_port << m_localport << m_broad << m_bindhost;
}

UDPSocket::~UDPSocket()
{

}

bool UDPSocket::setSocket(QUdpSocket *m_udp)
{
    QMutexLocker lock(&m_mutex);
    if(m_udp == NULL) {
        return false;
    }
    if(m_udpsocket != NULL && m_udpsocket != m_udp) {
        qDebug()<<"delete udpsocket";
        m_udpsocket->close();
        m_udpsocket->disconnect();
        delete m_udpsocket;
        m_udpsocket = NULL;
    }

    m_udpsocket = m_udp;
    m_udpsocket->setSocketOption(QAbstractSocket::LowDelayOption, 1);

    connect(m_udpsocket, &QUdpSocket::stateChanged, this, &UDPSocket::slot_udpSocketStateChanged, Qt::UniqueConnection);
    //connect(m_udpsocket, &QUdpSocket::errorOccurred, this, &UDPSocket::slot_udpSocketErrorOccurred, Qt::UniqueConnection);
    // NOTE 如果主动调用readDataFromSocket则不使用readRead信号触发
    connect(m_udpsocket, &QUdpSocket::readyRead, this, &UDPSocket::slot_udpSocketReadyRead, Qt::UniqueConnection);

    return connectCheck();
}

bool UDPSocket::readDataFromSocket(QByteArray &data, QString &host)
{
    QMutexLocker lock(&m_mutex);
    if(!m_udpsocket){
        qDebug()<<"read udp socket null";
        return false;
    }

    data.clear();
    if(!m_udpsocket->hasPendingDatagrams()) {
        //读取不到时 不使用waitFor同步等待(减少线程阻塞 目前不确定是否影响读取)
        //if(!m_udpsocket->waitForReadyRead(500))
        {
            return false;
        }
    }
    data.resize(m_udpsocket->pendingDatagramSize());
    QHostAddress address;
    m_udpsocket->readDatagram(data.data(),data.size(),&address);
    host = QHostAddress(address.toIPv4Address()).toString();

    //LOG_INFO()<< "接收到udp组播发送的消息：" << data.toHex() << data;
    return true;
}

bool UDPSocket::writeDataToSocket(const QByteArray &data)
{
    QMutexLocker lock(&m_mutex);
    if(!m_udpsocket) {
        qDebug()<<"write udp socket null";
        return false;
    }
    qDebug()<< "udp state wirte" << m_udpsocket->state() << m_udpsocket << data.size();

    /// 注意udp是无连接的 因此在绑定断开后 writeDatagram依然会成功 它只保证数据发送出去
    quint64 size = 0;
    switch(m_broad){
    // 单播/组播时 向指定的ip/port发送数据
    case broad_single:
    case broad_group:
        size = m_udpsocket->writeDatagram(data.data(),data.size(),QHostAddress(m_host),m_port);
        break;
    case broad_multi:
        //size = m_udpsocket->writeDatagram(data.data(),data.size(),QHostAddress::Broadcast,m_port);
    {
        // 多网卡时 向所有网卡都广播一次消息
        QList<QNetworkInterface> networkinterfaces = QNetworkInterface::allInterfaces();
        foreach (QNetworkInterface interfaces, networkinterfaces) {
            foreach (QNetworkAddressEntry entry, interfaces.addressEntries()) {
                QHostAddress broadcastAddress = entry.broadcast();
                if (broadcastAddress != QHostAddress::Null
                        && entry.ip() != QHostAddress::LocalHost
                        && entry.ip().protocol() == QAbstractSocket::IPv4Protocol
                        )
                {
                    size = m_udpsocket->writeDatagram(data.data(), data.size(), broadcastAddress, m_port);
                }
            }
        }
    }

        break;
    default:
        break;
    }
    if(size != data.size()) { return false;}
    //LOG_INFO() << "write udp data" << data.toHex() << size << m_host << m_port;
    return true;
}

void UDPSocket::closeSocket()
{
    QMutexLocker lock(&m_mutex);
    if(!m_udpsocket) { return;}
    m_udpsocket->close();
    m_udpsocket->abort();
}

void UDPSocket::startConnectCheck(int ms)
{
    LOG_INFO() << tr("start check") << this->thread()->currentThreadId();
    QTimer* ctimer = new QTimer(this);
    connect(ctimer, &QTimer::timeout, this, [this](){
        connectCheck();
    });
    ctimer->start(ms);    //作为客户端 ms检查一次连接状态
}

bool UDPSocket::connectCheck()
{
    //LOG_INFO() << tr("udp connectCheck") << m_host << m_port << m_localport << m_udpsocket;
    if(!m_udpsocket) return false;
    if(m_udpsocket->state() == QUdpSocket::BoundState || m_udpsocket->state() == QUdpSocket::ConnectedState)
        return true;
    // 组播设置
    if(m_broad == broad_group){
        m_udpsocket->setSocketOption(QAbstractSocket::MulticastTtlOption, 1);
    }

    if(m_port != 0) {
        QHostAddress addr = m_bindhost.isEmpty()? QHostAddress::AnyIPv4 : QHostAddress(m_bindhost);
        if(m_udpsocket->bind(addr, m_localport, QUdpSocket::ReuseAddressHint | QUdpSocket::ShareAddress)){
            // 组播设置
            if(m_broad == broad_group){
                if(m_netInterface.humanReadableName().isEmpty())
                    return m_udpsocket->joinMulticastGroup(QHostAddress(m_host));
                else{
                    LOG_INFO() << "udp 组播,使用网卡 " << m_netInterface.humanReadableName();
                    return m_udpsocket->joinMulticastGroup(QHostAddress(m_host), m_netInterface);
                }
            }
            LOG_INFO() << "udp bind success" << addr.toString() << m_localport << m_port << m_broad;
            return true;
        }
        LOG_ERROR() << "udp bind fail" << addr.toString() <<  m_localport << m_port << m_broad;
        return false;
    }
    LOG_INFO() << "udp setsocket error";
    return false;
}

void UDPSocket::slot_udpSocketStateChanged(QAbstractSocket::SocketState state)
{
    /// UDP本身不维护连接状态，因此 QUdpSocket 也不会主动检测远端是否在线或离线。
    /// UDP 的 state() 方法实际上只会在绑定 (bind) 时设置为 BoundState，在关闭 (close) 时设置为 UnconnectedState，其他状态不受网络状态影响
    /// 只有在执行 writeDatagram 发送数据时，QUdpSocket 才会触发状态的更新，因为这时才会尝试向目标地址发送数据
    //qDebug() << tr("udp state changed ++++++++++") << state;
}

void UDPSocket::slot_udpSocketErrorOccurred(QAbstractSocket::SocketError error)
{
    LOG_ERROR() << "udp socket error" << error;
}

void UDPSocket::slot_udpSocketReadyRead()
{
    // QMutexLocker lock(&m_mutex);

    while (m_udpsocket->hasPendingDatagrams()) {
        QByteArray data;
        data.resize(m_udpsocket->pendingDatagramSize());
        QHostAddress address;
        quint16 port;
        m_udpsocket->readDatagram(data.data(),data.size(),&address,&port);
        auto host = QHostAddress(address.toIPv4Address()).toString();
        //LOG_INFO() << tr("udp接收到数据") << data << host << port << this;
        emit sig_udpSocketReadData(host, data);
    }
}

