#ifndef SERVERSOCKET_H
#define SERVERSOCKET_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QMap>
#include "qprotocolunit_global.h"

// 前置声明
class ClientThread;
/**
 * @brief The ConnectFilter enum
 * 客户端连接过滤模式
 * 无过滤 任何ip均可与服务端建立连接
 * 黑名单模式 除了黑名单中ip均可与服务端建立连接
 * 白名单模式 只有白名单中的ip才可与服务端建立连接
 */
enum ConnectFilter{
    // 没有任何过滤
    filter_nolist,
    // 黑名单模式
    filter_blacklist,
    // 白名单模式
    filter_whitelist
};
/**
 * @brief The ClientParam struct
 * 接入的客户端的接入信息
 * ip客户端地址 port客户端端口
 * (同一客户端ip可能会使用不同端口与服务端建立连接)
 * 只有ip和port 考虑用QPair/std::tuple/std::pair代替
 */
struct ClientParam
{
    QString client_ip;
    int client_port;
    ClientParam() {
        client_ip = "";
        client_port = 0;
    }
};
/**
 * @brief The ServerSocket class 服务端
 * 继承自QTcpServer 重写incomingConnection方法,实现每个客户端连接有自己单独的连接线程ClientThread
 * 只负责客户端的连接管理 不负责处理客户端业务
 * 提供的接口及方法为非线程安全(加锁可以实现)
 * 建议只在主线程中进行接口调用
 */
class QPROTOCOLUNIT_EXPORT ServerSocket : public QTcpServer
{
    Q_OBJECT
public:
    explicit ServerSocket(ConnectFilter conFilter = filter_blacklist, QObject *parent = 0);
    ~ServerSocket();
    /**
     * @brief startServer 启动服务端 开始监听
     * @param port  启动端口
     * @param ip    监听ip 为空则监听所有ip
     */
    bool startServer(int port,QString ip = "");
    /**
     * @brief stopServer 停止服务端监听
     * 注意 对已建立的连接没有影响
     */
    void closeServer();
    /**
     * @brief stopClient 关闭客户端连接
     * 但是连接线程保留 不再接收客户端消息
     * 前提是startServer后该连接已存在
     * @param ip
     * @return
     */
    bool stopClient(QString ip = "");
    /**
     * @brief stopClient 关闭客户端连接
     * 保留连接线程
     * 当使用ip+port作为key维护连接线程时 不建议保留连接线程
     * 因为下次连接的port的大概率会改变 线程复用概率很小
     * 建议ip+port时 只进行删除客户端操作
     * @param ip
     * @param port
     * @return
     */
    bool stopClient(const QString& ip, const int& port);
    /**
     * @brief openClient 打开客户端连接
     * 打开后继续与指定ip地址通信
     * 前提是startServer后该连接已存在
     * @param ip
     * @return
     */
    bool openClient(QString ip = "");
    bool openClient(const QString& ip, const int& port);
    /**
     * @brief delClient 删除客户端连接
     * 连接删除 线程也会删除 客户队列中也会删除对应的资源
     * 所以 会出现删除后 立即又添加上的情况
     * 因为客户端会一直有连接请求
     * @param ip
     * @return
     */
    bool delClient(QString ip = "");
    bool delClient(const QString& ip, const int& port);
    /**
     * @brief writeToClient 向客户端发送数据
     * @param ip
     * @param data
     */
    void writeToClient(const QByteArray& data,QString ip = "");
    void writeToClient(const QByteArray& data,const QString& ip, const int& port);

    /**
     * @brief addClientToBlackList
     * 将ip添加到连接黑名单中
     * @param ip
     */
    void addClientToBlackList(const QString& ip);
    /**
     * @brief removeClientFromBlackList
     * 将ip地址从连接黑名单中移除
     * @param ip
     * ip地址为空 则直接清空黑名单列表
     */
    void removeClientFromBlackList(const QString& ip);
    /**
     * @brief addClientToWhiteList
     * @param ip
     */
    void addClientToWhiteList(const QString& ip);
    /**
     * @brief removeClientFromWhiteList
     * @param ip
     */
    void removeClientFromWhiteList(const QString& ip);
protected:
    /**
     * @brief incomingConnection 重写基类方法
     * @param handle
     */
    void incomingConnection(qintptr handle);
signals:
    /**
     * @brief sig_newClient
     * 新的客户端连接信号
     * @param host
     */
    void sig_newClient(QString host);
    void sig_newClient(QString host,  ClientThread* clientThread);
    void sig_newClient(QString host, int port);
    void sig_newClient(QString host, int port, ClientThread* clientThread);
    /**
     * @brief sig_stateChanged
     * 客户端连接状态发生变化
     * @param host 客户端ip
     * @param state 新的状态
     */
    void sig_stateChanged(QString host,int state);
    void sig_stateChanged(QString host, int ip, int state);
    /**
     * @brief sig_newMsg
     * 客户端发送新数据
     * @param host 客户端ip
     * @param data 客户端数据
     */
    void sig_newMsg(QString host, QByteArray data);
    void sig_newMsg(QString host, int port, QByteArray data);
private:
    /**
     * @brief pairHasIp
     * m_clientPairMap中是否包含ip
     * @param ip
     * @return
     */
    bool pairHasIp(const QString& ip);
public slots:
    void slot_getClientData(QString host, QByteArray data);
    void slot_getClientData(QString host, int port, QByteArray data);

    void slot_stateChanged(QString host, int state);
    void slot_stateChanged(QString host, int port, int state);

private:
    /**
     * @brief m_clientMap 保存客户端ip及其对应的线程
     * 保证每个ip只有一个对应的连接线程
     */
    QMap<QString,ClientThread*> m_clientMap;
    /**
     * @brief m_clientPairMap 保存客户端(ip,port)及其对应的线程
     * 保证每个ip+port只有一个对应的连接线程
     */
    QMap<QPair<QString, int>, ClientThread*> m_clientPairMap;
    /**
     * @brief m_blackList 连接黑名单
     * 拒绝与黑名单中的ip地址建立连接
     * 已建立的连接在ip被加入到黑名单后会断开
     */
    QList<QString> m_blackList;
    /**
     * @brief m_whiteList 连接白名单
     * 可以增加控制流程 只有白名单中的ip地址允许连接服务
     */
    QList<QString> m_whiteList;
    /**
     * @brief m_conFilter
     * 当前客户端接入控制模式
     * 白名单/黑名单
     */
    ConnectFilter m_conFilter;
    /**
     * @brief m_filterSameIp
     * 是否对同一ip地址进行过滤
     * true 表示同一ip只允许建立一个连接(重复建立只会保留一个clientThread)
     * false 表示同意ip允许建立多个连接
     */
    bool m_filterSameIp = true;
};

#endif // SERVERSOCKET_H
