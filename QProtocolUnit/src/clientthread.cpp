#include "clientthread.h"
#include <QDebug>
#include <QApplication>
#include "clientsocket.h"
#include "logmanager.h"

ClientThread::ClientThread(SocketType type, QString connName, QVariantHash property, int recon, bool reconFailStop, QObject *parent)
    : InterruptThread(parent)
{
    this->setObjectName(connName);
    m_socket = NULL;
    m_client = NULL;
    m_waitReply = false;
    m_waitClose = false;
    m_waitReconnect = false;
    m_ReadQue.clear();
    m_WriteQue.clear();
    m_socketType = type;
    m_reconCount = recon;
    m_reconFailStop = reconFailStop;
    m_host = "";
    m_port = 0;
    m_connName = connName;
    m_propertyMap = property;
}

ClientThread::~ClientThread()
{
    delete m_socket;
    delete m_client;
    // 考虑调用deleteLater();
    qDebug() << "tcp client thread release "<< this;
}

void ClientThread::appendDataToClient(const QByteArray &data, bool wait)
{
#ifdef USELOOP
    emit sig_sendDataToClient(data);
#else
    QMutexLocker lock(&m_clientMutex);
    //队列长度超过1000时不允许再添加
    if(m_WriteQue.size() > 1000)
    {
        m_WriteQue.clear();
    }
    m_WriteQue.append(data);
#endif
}

void ClientThread::getDataFromClient(QByteArray &data)
{
    QMutexLocker lock(&m_clientMutex);
    data.clear();
    if(!m_ReadQue.isEmpty())
    {
        data = m_ReadQue.dequeue();
    }
}

void ClientThread::clearData()
{
    QMutexLocker lock(&m_clientMutex);
    m_WriteQue.clear();
}

bool ClientThread::setClient(QTcpSocket *socket, QString host, int port)
{
    /// 作为客户端会走到该分支 客户端可使用已有的socket 自动创建socket
    if(!socket){
        m_socket = new QTcpSocket;
        /// 此处虽然执行了m_socket->moveToThread(this) 但是由于此时还未执行clientThread的run方法(createThread执行时才会start并进入到run)
        /// 所以m_socket还不属于在子线程中 只有在run启动后m_socket才被移动到子线程中
        /// ** 使用时的调用顺序为 setClient,createThread,startThread **,
        /// 如果是createThread,setClient,startThread顺序则m_socket在move后会立即被移动到子线程中
        /// 两种方式都不影响m_socket最终被移动到子线程中 只是时机不同
        m_socket->moveToThread(this);
        //        connect(m_socket, &QTcpSocket::destroyed, [&]{
        //            qDebug() << "old auto create socket destory "<< m_socket;
        //        });
    } else {
        /// 作为服务端会走到该分支 服务端接收到连接时已存在一个连接的socket 将该socket设置给m_socket
        m_socket = socket;
        m_state = m_socket->state();
        emit sig_stateChanged(m_socket->peerAddress().toString(),m_state);
        emit sig_stateChanged(m_socket->peerAddress().toString(), m_socket->peerPort(), m_state);
        connect(m_socket, &QTcpSocket::destroyed, [&]{
            //qDebug() << "old socket destory " << m_socket << this;
        });
    }
    m_socket->setSocketOption(QTcpSocket::KeepAliveOption, 1);

    /// 作为客户端 保存服务端ip port 重连时使用
    if(m_socketType == socket_client){
        m_host = host;
        m_port = port;
    }
    /// 作为服务端 有客户端接入时 保存客户端ip与接入的port
    else if(m_socketType == socket_server && m_socket){
        m_host = m_socket->peerAddress().toString();
        m_port = m_socket->peerPort();
    }
    if(m_connName.isEmpty()){
        m_connName = tr("clientThread_%1_%2").arg(m_host).arg(m_port);
        this->setObjectName(m_connName);
    }else{
        m_connName = tr("tcpThread_%1_%2_%3").arg(m_connName).arg(m_host).arg(m_port);
        this->setObjectName(m_connName);
    }
    return true;
}

bool ClientThread::openClient()
{
    QMutexLocker lock(&m_clientMutex);
    if(!m_client) return false;
    m_waitClose  = false;
    startThread();
    return true;
}

bool ClientThread::closeClient()
{
    QMutexLocker lock(&m_clientMutex);
    if(!m_client) return false;
    qDebug()<<"close client "<<m_socket->thread()<<m_client->thread() << this;
    //注意 不能直接调用该方法 如果在主线程中调用 会出问题 **Cannot send events to objects owned by a different thread**
    // *m_client->closeSocket();* 错误用法 和跨线程有关
    m_waitClose = true;
    return true;
}

bool ClientThread::deleteClient()
{
    /// qmutex lock 使用注意
    /// Calling this function multiple times on the same mutex from the same thread is allowed if this mutex is a recursive mutex. If this mutex is a non-recursive mutex, this function will dead-lock when the mutex is locked recursively

    QMutexLocker lock(&m_clientMutex);
    if(!m_client) return false;
    m_waitClose = false;
    startThread();
    killThread();
    return true;
}

bool ClientThread::reconnectClient()
{
    QMutexLocker lock(&m_clientMutex);
    if(!m_client) return false;
    m_waitReconnect = true;
    return true;
}

QAbstractSocket::SocketState ClientThread::getClientState()
{
    QMutexLocker lock(&m_clientMutex);
    return m_state;
}

QString ClientThread::clientName()
{
    QMutexLocker lock(&m_clientMutex);
    return m_connName;
}

QVariantHash ClientThread::clientProperty()
{
    QMutexLocker lock(&m_clientMutex);
    return m_propertyMap;
}

void ClientThread::do_once()
{
    QMutexLocker lock(&m_clientMutex);
    if(!m_socket) return;
    if(m_client){
        delete m_client;
        m_client = NULL;
    }
    //ip和端口放到clientsocket中 如果是客户端模式 则线程运行过程中会
    //检测连接状态 非连接状态则会执行连接操作
    m_client = new ClientSocket(m_host, m_port);
    connect(m_client, SIGNAL(sig_stateChanged(QString,int)), this, SLOT(slot_stateChanged(QString,int)));
    connect(m_client, SIGNAL(sig_readyReadData(QString,QByteArray)), this, SLOT(slot_readyReadData(QString,QByteArray)));
    connect(this, &ClientThread::sig_sendDataToClient, m_client, [this](QByteArray data){
        QMutexLocker lock(&m_clientMutex);
        m_client->writeDataToSocket(data);
    });
#ifdef USELOOP
    m_client->startConnectCheck();
#endif
}

void ClientThread::do_something()
{
    {
        QMutexLocker lock(&m_clientMutex);
        if(!m_socket || !m_client) return;
    }

    QMutexLocker lock(&m_clientMutex);
    static int errCnt = 0;
    bool setret = m_client->setSocket(m_socket, m_socketType);
    // 有重连尝试
    if(m_reconCount > 0) {
        if(!setret){
            errCnt ++;
            if(errCnt >= m_reconCount){
                errCnt = 0;
                // 重连失败后停止线程
                if(m_reconFailStop){
                    stopThread();
                    qDebug() << "thread auto stop after reconnect fail ";
                }
                emit sig_connetTimeOut();
            }
        } else errCnt = 0;
    }

    // 如果需要等待回应 则不发送数据 只读取数据
    if(!m_waitReply) {
        if(!m_WriteQue.isEmpty()) {
            //qDebug()<<"writeque size *****************************"<<m_WriteQue.count();
            QByteArray sdata = m_WriteQue.first();
            if(m_client->writeDataToSocket(sdata)){
                //qDebug()<<"socket write sdata "<<sdata.toHex();
                m_WriteQue.pop_front();
            } else {
                //qDebug()<<"socket write sdata false"<<m_socket->thread()<<m_client->thread()<<sdata.toHex();
            }
        }
    }

    // 当数据发送频率很高时(比如1ms 1条) 主动读取再发送的效率低
    // 使用readyRead信号触发读取
    //QByteArray rdata;
    //QString host;
    // if(m_client->readDataFromSocket(rdata,host))
    // {
    //     //收到数据发出去 由数据处理线程模块接收解析
    //     emit sig_receiveData(host, rdata);
    //     emit sig_receiveData(host, m_port, rdata);
    //     //注意 此处也可向m_ReadQue队列中添加 但是一定要对去读取 防止一直添加不读取
    //     //*m_ReadQue.append(rdata)*;
    //     m_waitReply = false;
    //     //qDebug()<<"client thread read data "<<m_socket<<currentThread()<<rdata.toHex()<<m_socket->peerAddress().toString() << m_socket->peerPort();
    // }

    // 断开 暂停线程(不允许重连)
    // 如果要关闭连接 关闭连接 暂停线程 要放在最后执行
    // 因为调用client的read和write方法时还会执行重连
    if(m_waitClose) {
        qDebug()<<"------------------------------------------- close socket"<<m_host;
        m_client->closeSocket();
        stopThread();
    }
    // 断开允许重连
    if(m_waitReconnect) {
        qDebug()<<"------------------------------------------- reconnect socket"<<m_host;
        m_client->closeSocket();
        m_waitReconnect = false;
    }
    //qDebug()<<"----"<<m_socket<<currentThread()<<m_socket->peerAddress().toString()<<this<<m_socket->socketDescriptor()<<m_socket->state() << __LINE__;
}

void ClientThread::do_end()
{
    stopThread();
    qDebug()<<tr("tcp 连接释放 %1:%2").arg(m_host).arg(m_port);

    if(m_client) {
        m_client->closeSocket();
        delete m_client;
        m_client = NULL;
    }
    if(m_socket) {
        delete m_socket;
        m_socket = NULL;
    }
}

void ClientThread::setSleep()
{
    /// sleep1.使用sleep 会挂起整个线程 阻塞线程的事件循环
    //msleep(10);
    //使用QWaitCondition等待
    /// sleep2.使用QWaitCondition,线程等待 不会挂起并阻塞
    QMutexLocker lock(&m_mutex);
    std::chrono::microseconds ms(10);
    //m_waitTimer.setRemainingTime(ms, Qt::PreciseTimer);
    m_waitTimer.setRemainingTime(10, Qt::PreciseTimer);
    m_waitCondition.wait(&m_mutex, m_waitTimer);
}

void ClientThread::slot_sendData(QByteArray data)
{
#ifdef USELOOP
    emit sig_sendDataToClient(data);
#else
    //接收数据处理线程发送来的待发送数据 存储到发送队列
    QMutexLocker lock(&m_clientMutex);
    if(m_WriteQue.size() > 1000){
        m_WriteQue.clear();
    }
    m_WriteQue.append(data);
#endif
}

void ClientThread::slot_sendSharedPointer(QSharedPointer<QByteArray> data)
{
    QMutexLocker lock(&m_clientMutex);
    if(m_WriteQue.size() > 1000)
    {
        m_WriteQue.clear();
    }
    m_WriteQue.append(*(data.data()));
}

void ClientThread::slot_stateChangedByUser(int state)
{
    // 只有状态发生变化时才会更新
    bool send = false;
    do{
        // 控制锁的范围 在触发信号时无锁(信号有可能同对象捕获使用)
        QMutexLocker lock(&m_clientMutex);
        if(m_state != (QTcpSocket::SocketState)state){
            m_state = (QTcpSocket::SocketState)state;
            send = true;
            //qDebug()<<"client state changed"<<m_state << m_port;
            LOG_INFO() << tr("tcp连接状态变化") << m_host << m_port << m_state << m_socketType << currentThreadId();
        }
    }while(0);
    if(send){
        emit sig_stateChangedByUser(m_host, (int)state);
        emit sig_stateChangedByUser(m_host, m_port, (int)state);
        LOG_INFO() << tr("发送tcp连接状态变化") << m_host << m_port << state << m_socketType << currentThreadId();
    }
    // QMutexLocker lock(&m_clientMutex);

    // if(m_state != (QTcpSocket::SocketState)state){
    //     m_state = (QTcpSocket::SocketState)state;
    //     emit sig_stateChangedByUser(m_host, (int)m_state);
    //     emit sig_stateChangedByUser(m_host, m_port, (int)m_state);
    //     //qDebug()<<"client state changed"<<m_state << m_port;
    //     LOG_INFO() << tr("由用户层触发的tcp连接状态变化") << m_host << m_port << m_state << m_socketType;
    // }
}

void ClientThread::slot_stateChanged(const QString &host, const int &state)
{
    // 只有状态发生变化时才会更新
    bool send = false;
    do{
        // 控制锁的范围 在触发信号时无锁(信号有可能同对象捕获使用)
        QMutexLocker lock(&m_clientMutex);
        if(m_state != (QTcpSocket::SocketState)state){
            m_state = (QTcpSocket::SocketState)state;
            send = true;
            //qDebug()<<"client state changed"<<m_state << m_port;
            LOG_INFO() << tr("tcp连接状态变化") << m_host << m_port << m_state << m_socketType << currentThreadId();
        }
    }while(0);
    if(send){
        emit sig_stateChanged(host, (int)state);
        emit sig_stateChanged(m_host, m_port, (int)state);
        LOG_INFO() << tr("发送tcp连接状态变化") << m_host << m_port << state << m_socketType << currentThreadId();
    }

    // if(m_state != (QTcpSocket::SocketState)state){
    //     m_state = (QTcpSocket::SocketState)state;
    //     emit sig_stateChanged(host, (int)m_state);
    //     emit sig_stateChanged(m_host, m_port, (int)m_state);
    //     //qDebug()<<"client state changed"<<m_state << m_port;
    //     LOG_INFO() << tr("tcp连接状态变化") << m_host << m_port << m_state << m_socketType << currentThreadId();
    // }
}

void ClientThread::slot_readyReadData(QString host, QByteArray data)
{
    QMutexLocker lock(&m_clientMutex);
    //收到数据发出去 由数据处理线程模块接收解析
    emit sig_receiveData(host, data);
    emit sig_receiveData(host, m_port, data);
    //注意 此处也可向m_ReadQue队列中添加 但是一定要对去读取 防止一直添加不读取
    //*m_ReadQue.append(data)*;
    m_waitReply = false;
}
