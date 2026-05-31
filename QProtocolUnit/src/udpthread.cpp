#include "udpthread.h"
#include "udpsocket.h"
#include "logmanager.h"

using namespace std::chrono_literals;
UDPThread::UDPThread(QString connName, QVariantHash property, QObject *parent) : InterruptThread(parent)
{
    m_client = NULL;
    m_socket = NULL;
    m_writeQue.clear();
    m_waitClose = false;
    m_connName = connName;
    m_propertyMap = property;
    this->setObjectName(m_connName);
}

UDPThread::~UDPThread()
{
    qDebug() << "udp client thread release "<< this;
}

bool UDPThread::setClient(QUdpSocket *udp, QString host, int port, int localport, int broad, QNetworkInterface net, QString bindhost)
{
    if(udp == NULL) m_socket = new QUdpSocket;
    else m_socket = udp;
    m_host = host;
    m_port = port;
    m_localPort = localport;
    m_broad = broad;
    m_net = net;
    m_bindhost = bindhost;
    m_socket->moveToThread(this);

    if(m_connName.isEmpty()){
        m_connName = tr("udpThread_%1_%2").arg(m_host).arg(m_port);
        this->setObjectName(m_connName);
    }else{
        m_connName = tr("udpThread_%1_%2_%3").arg(m_connName).arg(m_host).arg(m_port);
        this->setObjectName(m_connName);
    }
    return true;
}

void UDPThread::appendDataToClient(const QByteArray &data)
{
#ifdef USELOOP
    emit sig_sendDataToClient(data);
#else
    QMutexLocker lock(&m_clientMutex);
    m_writeQue.append(data);
#endif
}

bool UDPThread::deleteClient()
{
    QMutexLocker lock(&m_clientMutex);
    if(!m_client){ return false;}
    m_waitClose = false;

    startThread();
    killThread();
    return true;
}

QString UDPThread::clientName()
{
    QMutexLocker lock(&m_clientMutex);
    return m_connName;
}

QVariantHash UDPThread::clientProperty()
{
    QMutexLocker lock(&m_clientMutex);
    return m_propertyMap;
}

void UDPThread::do_something()
{
    QMutexLocker lock(&m_clientMutex);
    if(!m_client) { return; }
    //udp setsocket 只在setclient中调用一次
    //m_client->setSocket(m_socket);
    if(!m_writeQue.isEmpty()) {
        QByteArray wdata = m_writeQue.first();
        if(m_client->writeDataToSocket(wdata)) {
            m_writeQue.removeFirst();
        }
    }

    //static quint64 cnt = 0;
    // 当数据发送频率很高时(比如1ms 1条) 主动读取再发送的效率低
    // ①使用readyRead信号触发读取,持续读取
    //QByteArray rdata;
    //QString host;
    // if(m_client->readDataFromSocket(rdata,host))
    // {
    //     //LOG_INFO()<< "接收到udp组播发送的消息：" << rdata.toHex() << rdata << ++cnt;
    //     emit sig_receiveData(host,rdata);
    // }
    if(m_waitClose) {
        qDebug()<<"------------------------------------------- close socket"<<m_host;
        m_client->closeSocket();
        stopThread();
    }
}

void UDPThread::do_once()
{
    LOG_INFO() << "upd thread do_once" << m_socket;
    if(!m_socket) return;
    if(m_client) {
        delete m_client;
        m_client = NULL;
    }
    m_client = new UDPSocket(m_host,m_port,m_localPort, m_broad, m_net, m_bindhost);
    if(!m_client->setSocket(m_socket)) return;

    // 数据接收信号
    connect(m_client, &UDPSocket::sig_udpSocketReadData, this, &UDPThread::sig_receiveData);
    connect(this, &UDPThread::sig_sendDataToClient, m_client, [this](QByteArray data){
        QMutexLocker lock(&m_clientMutex);
        m_client->writeDataToSocket(data);
    });
#ifdef USELOOP
    LOG_INFO() << tr("upd thread run once") << m_client->thread() << m_socket->thread();
    m_client->startConnectCheck();
#endif
}

void UDPThread::setSleep()
{
    //msleep(5000);
    QMutexLocker lock(&m_mutex);
    std::chrono::microseconds ms(10);
    //m_waitTimer.setRemainingTime(ms, Qt::PreciseTimer);
    m_waitTimer.setRemainingTime(10, Qt::PreciseTimer);
    m_waitCondition.wait(&m_mutex, m_waitTimer);
}

void UDPThread::do_end()
{
    stopThread();
    //qDebug()<<tr("tcp 连接释放 %1").arg(m_socket->peerAddress().toString());
    qDebug()<<tr("udp 连接释放 %1:%2").arg(m_host).arg(m_port);

    if(m_client){
        m_client->closeSocket();
        delete m_client;
        m_client = NULL;
    }
    if(m_socket) {
        delete m_socket;
        m_socket = NULL;
    }
}

void UDPThread::slot_sendData(QByteArray data)
{
#ifdef USELOOP
    emit sig_sendDataToClient(data);
#else
    QMutexLocker lock(&m_clientMutex);
    m_writeQue.append(data);
#endif
}

void UDPThread::slot_sendSharedPointer(QSharedPointer<QByteArray> data)
{
    QMutexLocker lock(&m_clientMutex);
    m_writeQue.append(*(data.data()));
}

