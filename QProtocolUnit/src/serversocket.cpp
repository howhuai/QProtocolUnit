#include "serversocket.h"
#include <QDebug>
#include <QTimer>
#include "clientthread.h"
ServerSocket::ServerSocket(ConnectFilter conFilter, QObject *parent) : QTcpServer(parent)
{
    m_clientMap.clear();
    m_clientPairMap.clear();
    m_blackList.clear();
    m_conFilter = conFilter;
    /// 是否对同一客户端ip过滤
    m_filterSameIp = false;
}

ServerSocket::~ServerSocket()
{

}

bool ServerSocket::startServer(int port, QString ip)
{
    if(this->isListening())
        return true;
    if(ip != ""){
        QHostAddress host(ip);
        if(this->listen(host, port))
            return true;
    }
    // 默认只监听IPv4 可根据需求扩展到IPv6
    if(this->listen(QHostAddress::AnyIPv4, port))
        return true;
    return false;
}

void ServerSocket::closeServer()
{
    this->close();
}

bool ServerSocket::stopClient(QString ip)
{
    if(ip == ""){
        QMap<QString,ClientThread*>::iterator it = m_clientMap.begin();
        for(;it != m_clientMap.end();it++)
        {
            it.value()->closeClient();
        }
    } else {
        if(!m_clientMap.contains(ip)){
            return false;
        }
        ClientThread* ct = m_clientMap.value(ip);
        ct->closeClient();
    }
    return true;
}

bool ServerSocket::stopClient(const QString &ip, const int &port)
{
    QPair<QString,int> tmpPair(ip, port);
    if(ip == "") {
        QMap<QPair<QString,int>,ClientThread*>::iterator it = m_clientPairMap.begin();
        for(;it != m_clientPairMap.end();it++){
            it.value()->closeClient();
        }
    } else {
        if(!m_clientPairMap.contains(tmpPair)){
            return false;
        }
        ClientThread* ct = m_clientPairMap.value(tmpPair);
        ct->closeClient();
    }
    return true;
}

bool ServerSocket::openClient(QString ip)
{
    if(ip == "") {
        QMap<QString,ClientThread*>::iterator it = m_clientMap.begin();
        for(;it != m_clientMap.end();it++)  {
            it.value()->openClient();
        }
    } else {
        if(!m_clientMap.contains(ip)) {
            return false;
        }
        ClientThread* ct = m_clientMap.value(ip);
        ct->openClient();
    }
    return true;
}

bool ServerSocket::openClient(const QString &ip, const int &port)
{
    QPair<QString,int> tmpPair(ip, port);
    if(ip == ""){
        QMap<QPair<QString,int>,ClientThread*>::iterator it = m_clientPairMap.begin();
        for(;it != m_clientPairMap.end();it++){
            it.value()->openClient();
        }
    } else {
        if(!m_clientPairMap.contains(tmpPair))
        {
            return false;
        }
        ClientThread* ct = m_clientPairMap.value(tmpPair);
        ct->openClient();
    }
    return true;
}

bool ServerSocket::delClient(QString ip)
{
    if(ip == "")
    {
        QMap<QString,ClientThread*>::iterator it = m_clientMap.begin();
        for(;it != m_clientMap.end();it++)
        {
            it.value()->deleteClient();
            it.value()->deleteLater();
            m_clientMap.remove(it.key());
        }
    }
    else
    {
        if(!m_clientMap.contains(ip))
        {
            return false;
        }
        ClientThread* ct = m_clientMap.value(ip);
        ct->deleteClient();
        ct->deleteLater();
        m_clientMap.remove(ip);
    }
    return true;
}

bool ServerSocket::delClient(const QString &ip, const int &port)
{
    QPair<QString,int> tmpPair(ip, port);
    if(ip == "")
    {
        QMap<QPair<QString,int>,ClientThread*>::iterator it = m_clientPairMap.begin();
        for(;it != m_clientPairMap.end();it++)
        {
            it.value()->deleteClient();
            it.value()->deleteLater();
            m_clientPairMap.remove(tmpPair);
        }
    }
    else
    {
        if(!m_clientPairMap.contains(tmpPair))
        {
            return false;
        }
        //qDebug() << "delete client "<< ip << port;
        ClientThread* ct = m_clientPairMap.value(tmpPair);
        ct->deleteClient();
        ct->deleteLater();
        m_clientPairMap.remove(tmpPair);
    }
    return true;
}

void ServerSocket::writeToClient(const QByteArray &data, QString ip)
{
    if(ip == "")
    {
        QMap<QString,ClientThread*>::iterator it = m_clientMap.begin();
        for(;it != m_clientMap.end();it++)
        {
            it.value()->appendDataToClient(data);
        }
    }
    else
    {
        if(!m_clientMap.contains(ip))
        {
            return;
        }
        ClientThread* ct = m_clientMap.value(ip);
        ct->appendDataToClient(data);
    }
}
void ServerSocket::writeToClient(const QByteArray &data, const QString &ip, const int &port)
{
    QPair<QString,int> tmpPair(ip, port);
    if(ip == "")
    {
        QMap<QPair<QString,int>,ClientThread*>::iterator it = m_clientPairMap.begin();
        for(;it != m_clientPairMap.end();it++)
        {
            it.value()->appendDataToClient(data);
        }
    }
    else
    {
        if(!m_clientPairMap.contains(tmpPair))
        {
            return;
        }
        ClientThread* ct = m_clientPairMap.value(tmpPair);
        ct->appendDataToClient(data);
    }
}

void ServerSocket::addClientToBlackList(const QString &ip)
{
    // 添加到黑名单中
    if(ip.isEmpty() || m_blackList.contains(ip)){
        return;
    }
    m_blackList.append(ip);

    // 如果当前已存在连接 则停止(或者删除)
    stopClient(ip);
    //delClient(ip);
    qDebug() << "add ip to blacklist "<< ip;
}

void ServerSocket::removeClientFromBlackList(const QString &ip)
{
    // 从黑名单中移除
    if(ip.isEmpty()){
        m_blackList.clear();
    }
    else if(m_blackList.contains(ip)){
        m_blackList.removeAll(ip);
    }
    qDebug() << "remove ip from blacklist "<< ip;
}

void ServerSocket::addClientToWhiteList(const QString &ip)
{
    if(ip.isEmpty() || m_whiteList.contains(ip)){
        return;
    }
    m_whiteList.append(ip);
}

void ServerSocket::removeClientFromWhiteList(const QString &ip)
{
    if(ip.isEmpty()){
        m_whiteList.clear();
        // 已存在的连接 停止或者删除
        stopClient();
    }
    else if(m_blackList.contains(ip)){
        m_blackList.removeAll(ip);
        stopClient(ip);
    }
}


void ServerSocket::incomingConnection(qintptr handle)
{
    // 以ip地址进行客户端的区分
    /// 分两种模式 允许同一ip的多个连接、同一ip只能有一个连接
    /**
       兼容同一ip的多个tcp连接 这种情况下就需要以ip+port区分客户端连接线程 客户端连接断开后即退出线程并释放资源
       客户端的状态信号、接收数据信号 增加一个port端口
       服务端增加判断是否对同一ip进行过滤(过滤则服务端发出的信号port=0 不过滤则发送实际连接的port 其他操作接口也需要增加port参数)
    **/
    QTcpSocket* tmpSocket = new QTcpSocket;
    tmpSocket->setSocketDescriptor(handle);
    ClientThread* ct = NULL;
    QString&& tmpIp = tmpSocket->peerAddress().toString();
    int&& tmpPort = tmpSocket->peerPort();
    qDebug()<<"server incomingconnection "<<handle << tmpIp << tmpPort;
    QPair<QString, int> tmpPair(tmpIp, tmpPort);

    /// 校验是否为黑/白名单中的ip
    /// 黑名单模式 黑名单中的ip不允许接入
    /// 白名单模式 只有白名单中的ip允许接入
    switch (m_conFilter) {
    case filter_blacklist:
        if(m_blackList.contains(tmpIp)){
            qDebug() << tr("黑名单ip正在进行连接, 已被拒绝[%1]").arg(tmpIp);
            tmpSocket->close();
            delete tmpSocket;
            return;
        }
        break;
    case filter_whitelist:
        if(!m_whiteList.contains(tmpIp)){
            qDebug() << tr("非白名单ip正在进行连接, 已被拒绝[%1]").arg(tmpIp);
            tmpSocket->close();
            delete tmpSocket;
            return;
        }
        break;
    case filter_nolist:
        break;
    default:
        break;
    }

    /// 不过滤相同ip 使用ip+port 维护连接
    /// 同一ip允许多个连接
    if(!m_filterSameIp)
    {
        if(m_clientPairMap.contains(tmpPair))
        {
            ct = m_clientPairMap.value(tmpPair);
            //已有的ip连接 判断该ip连接是不是已置为暂停状态
            bool ret = false;
            ct->isThreadStop(ret);
            if(!ret)
            {
                //非暂停状态 更新为新连接 可能客户端断开重连
                ct->setClient(tmpSocket);
                tmpSocket->moveToThread(ct);
                ct->startThread();
                m_clientPairMap.insert(tmpPair,ct);
            }
            else
            {
                //如果是暂停状态 不处理
                tmpSocket->close();
                qDebug() << "socket has been stoped "<< tmpPair;
            }
        }
        else
        {
            //注意先后顺序
            /// ClientThread 在此模块中new实例 其释放也设计在此模块中(delClient方法中执行delete)
            /// ct在delete时 其他使用ct的模块 接收其destroy信号 根据此信号确定ct已经完成释放
            ct = new ClientThread;
            //server添加客户端 视图中接收到数据会来查询客户端
            m_clientPairMap.insert(tmpPair,ct);
            //通知视图 视图会向model中添加数据
            emit sig_newClient(tmpIp);
            emit sig_newClient(tmpIp, ct);
            emit sig_newClient(tmpIp, tmpPort);
            emit sig_newClient(tmpIp, tmpPort, ct);
            // 建立clientthread的信号连接
            // 重载+lambda的用法
            /// 注意ct是指针 不要以引用的方式捕获指针[this,ct]或者[=]都可以 如果[&]会导致在执行ct->deleteLater()时崩溃
            /// 因为ct按引用捕获 超出作用域后ct生命周期结束(不代表ct指向的资源生命周期结束)
            connect(ct,QOverload<QString,int,int>::of(&ClientThread::sig_stateChanged), [=](QString ip, int port, int state){
                if(state == (int)QTcpSocket::UnconnectedState){
                    /// 同一ip允许多个连接时 连接断开时 直接释放线程及资源(重连时会使用新的port), 区别同一ip不允许多个连接的情况
                    delClient(ip, port);
                }
                slot_stateChanged(ip, port, state);
            });
            connect(ct,QOverload<QString,int,int>::of(&ClientThread::sig_stateChangedByUser), [=](QString ip, int port, int state){
                if(state == (int)QTcpSocket::UnconnectedState){
                    //qDebug() << "socket disconnect" <<ip << port;
                    // 同一ip允许多个连接时 用户层触发连接断开(心跳超时) 直接释放线程及资源(重连时会使用新的port)
                    delClient(ip, port);
                }
                slot_stateChanged(ip, port, state);
            });

            connect(ct,SIGNAL(sig_receiveData(QString,int,QByteArray)),this,SLOT(slot_getClientData(QString,int,QByteArray)));
            //再设置socket
            ct->setClient(tmpSocket);
            tmpSocket->moveToThread(ct);
            ct->createThread();
            ct->startThread();
            qDebug()<<"客户端建立连接"<<tmpIp << tmpPort << ct << tmpSocket << tmpSocket->state();
        }
    }
    else
    {
        /// 同一ip只允许一个连接
        // 为每个ip连接创建一个线程 重复ip连接 只使用唯一线程 (TODO 扩展允许同一ip的多个连接)
        if(m_clientMap.contains(tmpIp))
        {
            ct = m_clientMap.value(tmpIp);
            //已有的ip连接 判断该ip连接是不是已置为暂停状态
            bool ret = false;
            ct->isThreadStop(ret);
            if(!ret)
            {
                //非暂停状态 更新为新连接 可能客户端断开重连
                ct->setClient(tmpSocket);
                tmpSocket->moveToThread(ct);
                ct->startThread();
                m_clientMap.insert(tmpIp,ct);
            }
            else
            {
                //如果是暂停状态 不处理
                tmpSocket->close();
                qDebug() << "socket has been stoped "<< tmpIp;
            }
        }
        else
        {
            /// 同一ip不允许多个连接时 连接断开时 不直接释放线程及资源(有可能会重连 复用原来的ct), 区别同一ip允许多个连接的情况(重连时会使用新的port)
            //注意先后顺序
            /// ClientThread 在此模块中new实例 其释放也设计在此模块中(delClient方法中执行delete)
            /// ct在delete时 其他使用ct的模块 接收其destroy信号 根据此信号确定ct已经完成释放
            ct = new ClientThread;
            //server添加客户端 视图中接收到数据会来查询客户端
            m_clientMap.insert(tmpIp,ct);
            //通知视图 视图会向model中添加数据
            emit sig_newClient(tmpIp);
            emit sig_newClient(tmpIp, 0);
            emit sig_newClient(tmpIp, ct);
            emit sig_newClient(tmpIp, 0, ct);
            //建立clientthread的信号连接
            connect(ct,SIGNAL(sig_stateChanged(QString,int)),this,SLOT(slot_stateChanged(QString,int)));
            connect(ct,SIGNAL(sig_stateChangedByUser(QString,int)),this,SLOT(slot_stateChanged(QString,int)));
            connect(ct,SIGNAL(sig_receiveData(QString,QByteArray)),this,SLOT(slot_getClientData(QString,QByteArray)));
            //再设置socket
            ct->setClient(tmpSocket);
            tmpSocket->moveToThread(ct);
            ct->createThread();
            ct->startThread();
            qDebug()<<"客户端建立连接"<<tmpIp << tmpPort << ct << tmpSocket << tmpSocket->state();
        }
    }
    connect(ct,SIGNAL(finished()),ct,SLOT(deleteLater()));
}

bool ServerSocket::pairHasIp(const QString &ip)
{
    for(auto& p : m_clientPairMap.keys()){
        if(p.first == ip){
            return true;
        }
    }
    return false;
}

void ServerSocket::slot_getClientData(QString host, QByteArray data)
{
    //ClientThread* client = qobject_cast<ClientThread*>(sender());
    //qDebug()<<"server get client data "<<client->getClientState();
    //m_clientMap.key(client)
    emit sig_newMsg(host, 0, data);
}

void ServerSocket::slot_getClientData(QString host, int port, QByteArray data)
{
    emit sig_newMsg(host, port, data);
}

void ServerSocket::slot_stateChanged(QString host, int state)
{
    qDebug()<<"server get client satate"<<state;
    //ClientThread* client = qobject_cast<ClientThread*>(sender());
    emit sig_stateChanged(host, 0, state);
}

void ServerSocket::slot_stateChanged(QString host, int port, int state)
{
    emit sig_stateChanged(host, port, state);
    // 直接删除该连接线程
}





