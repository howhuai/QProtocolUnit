#include "clientsocket.h"
#include <QThread>
#include <QHostAddress>
#include "logmanager.h"
#include <QTimer>

ClientSocket::ClientSocket(QString host, int port, QObject *parent) : QObject(parent)
{
    qRegisterMetaType<QAbstractSocket::SocketState>("SocketState");
    m_socket = NULL;
    m_hostport = port;
    m_hostip = host;
    LOG_INFO() << tr("client socket create") << this;
}

ClientSocket::~ClientSocket()
{
    LOG_INFO() << tr("client socket release") << this;
}

bool ClientSocket::setSocket(QTcpSocket *socket, int type)
{
    QMutexLocker lock(&m_mutex);
    if(!socket) return false;
    m_type = type;
    do{
        if(socket == m_socket) break;
        //如果之前存在一个不同的socket 则删除掉原来的释放资源
        if(m_socket != NULL && m_socket != socket) delete m_socket;
        m_socket = socket;
        // On Windows Runtime, QAbstractSocket::KeepAliveOption must be set before the socket is connected.
        m_socket->setSocketOption(QTcpSocket::KeepAliveOption,1);
        m_socket->setSocketOption(QTcpSocket::LowDelayOption,1);
        /// 当前对象在interruptthread的run启动的线程中,此线程内没有事件循环
        /// 当信号和槽在同一线程时,默认使用的是直接连接,不需事件循环,因此槽函数所在线程中没有事件循环也可以触发执行
        connect(m_socket,SIGNAL(stateChanged(QAbstractSocket::SocketState)),this,SLOT(slot_socketStateChanged(QAbstractSocket::SocketState)),Qt::UniqueConnection);
        // NOTE 如果主动调用readDataFromSocket则不使用readRead信号触发
        connect(m_socket, SIGNAL(readyRead()), this, SLOT(slot_socketReadyRead()), Qt::UniqueConnection);
        //connect(m_socket, &QTcpSocket::errorOccurred, this, &ClientSocket::slot_socketErrorOccurred);
    }while(0);
    // 操作之前先检查连接状态 作为客户端时 如果连接已断开则重连一次再进行操作
    // 注意 有时网络断开后QTcpSocket 仍会判断为连接状态 程序中还需要添加心跳包机制
    // 注意 如果在发送的时候检查并重连 耗时 单独拿出
    return connectCheck();
}

bool ClientSocket::readDataFromSocket(QByteArray &data, QString &host)
{
    QMutexLocker lock(&m_mutex);
    if(!m_socket) {
        qDebug()<<"socket null";
        return false;
    }
    data.clear();
    if(m_socket->bytesAvailable() <= 0) {
        //TODO 考虑读取不到时不实用wait同步等待(减少线程阻塞 目前不确定是否影响读取)
        if(!m_socket->waitForReadyRead(300)) {
            //qDebug()<<"has no data to read"<<m_hostip<<QThread::currentThread();
            return false;
        }
    }
    data = m_socket->readAll();
    host = m_socket->peerAddress().toString();
    return true;
}

bool ClientSocket::writeDataToSocket(const QByteArray &data)
{
    QMutexLocker lock(&m_mutex);
    if(!m_socket) return false;

    //操作之前先检查连接状态 作为客户端时 如果连接已断开则重连一次再进行操作,暂不需要
    //    if(!connectCheck())
    //    {
    //        return false;
    //    }
    //LOG_INFO()<<"socket write data ++++++++++++++++++++++ "<<data.toHex()<<m_socket->state()<<m_socket->peerAddress().toString();
    if(m_socket->write(data) != data.size()) {
        //qDebug()<<"socket write false";
        return false;
    }
    if(!m_socket->waitForBytesWritten(1000)) {
        qDebug()<<"socket wait false";
        return false;
    }
    return true;
}

void ClientSocket::closeSocket()
{
    QMutexLocker lock(&m_mutex);
    if(!m_socket) return;
    m_socket->close();
    m_socket->abort();
}

QAbstractSocket::SocketState ClientSocket::getSocketState()
{
    QMutexLocker lock(&m_mutex);
    if(!m_socket)
        return QTcpSocket::UnconnectedState;
    return m_socket->state();
}

void ClientSocket::startConnectCheck(int ms)
{
    if(m_type == 1) return; //作为服务端时 不检查
    QTimer* ctimer = new QTimer(this);
    connect(ctimer, &QTimer::timeout, this, [this](){
        connectCheck();
    });
    ctimer->start(ms);    //作为客户端 ms检查一次连接状态
}


void ClientSocket::slot_socketStateChanged(QAbstractSocket::SocketState state)
{
    //qDebug()<<"socket state changed ------------ "<<state;
    if(state == QTcpSocket::ConnectedState || state == QTcpSocket::UnconnectedState){
        //作为客户端 与服务端断开连接
        if(m_type == 0){
            emit sig_stateChanged(m_hostip,(int)state);
        }
        else if(m_type == 1){
            emit sig_stateChanged(m_socket->peerAddress().toString(),(int)state);
        }
    }
}

void ClientSocket::slot_socketErrorOccurred(QAbstractSocket::SocketError error)
{
    LOG_ERROR() << "tcp socket error" << error;
}

void ClientSocket::slot_socketReadyRead()
{
    //QMutexLocker lock(&m_mutex);
    while(m_socket->bytesAvailable() > 0)
    {
        auto data = m_socket->readAll();
        auto host = m_socket->peerAddress().toString();
        //LOG_INFO() << tr("socket read data:") << data << host << m_socket->peerPort();
        emit sig_readyReadData(host, data);
    }
}

bool ClientSocket::connectCheck()
{
    if(!m_socket) return false;
    if(m_socket->state() == QTcpSocket::ConnectedState) return true;
    // 作为客户端检测到断开后
    if(m_type == 0) {
        m_socket->connectToHost(m_hostip, m_hostport);
        if(m_socket->waitForConnected(2000)) {
            LOG_INFO()<<"connect to host success"
                   << m_socket->thread() << m_hostip << m_hostport << m_socket->peerAddress().toString() << m_socket->peerPort() << m_socket->peerName();
            return true;
        }
        //qDebug()<<"******reconnect to host false******"<<m_socket->thread()<<m_hostip<<m_hostport;
    }
    return false;
}

