#ifndef CLIENTTHREAD_H
#define CLIENTTHREAD_H

#include <QObject>
#include <QTcpSocket>
#include <QTcpServer>
#include <QQueue>
#include <QSharedPointer>
#include <QJsonObject>
#include "interruptthread.h"
#include "qprotocolunit_global.h"

class ClientSocket;
/**
 * @brief The SocketType enum 连接类型
 *  socket_client 作为客户端建立的连接 - 这种连接 检测到连接断开后要执行重连操作
 *  socket_server 作为服务端建立的连接   这种连接 检测到连接断开后不需要主动发起重连
 */
enum SocketType
{
    socket_client,
    socket_server
};
/**
 * @brief The ClientThread class 客户端连接线程
 * 每一个ip,都会有一个唯一的ClientThread连接线程 作为一个连接单元;
 * 该单元线程内有唯一的连接socket,唯一的数据处理线程
 * 只负责该连接内的收发数据的管理(存于队列中)
 * 注意：ClientThread对象是在创建它的线程中
 * ClientThread的do_once(),doSomething(),do_end()是执行在ClientThread所创建的子线程中
 * 并不是ClientThread所在的线程
 */
class QPROTOCOLUNIT_EXPORT ClientThread : public InterruptThread
{
    Q_OBJECT
public:
    /**
     * @brief ClientThread 构造
     * @param type
     * @param recon 0: 不执行重连操作 >0 执行重连尝试次数
     * @param reconFailStop: 执行重连失败后 是否主动停止线程
     * @param parent
     */
    explicit ClientThread(SocketType type = socket_server,QString connName = "",  QVariantHash property = QVariantHash(), int recon = 0, bool reconFailStop = false, QObject *parent = 0);
    ~ClientThread();
    /**
     * @brief appendDataToClient 向发送队列中添加数据(使用了信号槽,未调用该方法)
     * 功能和槽函数slot_sendData一样
     * 注意 发送队列的维护要有成对的 添加和删除操作 要防止数据一直添加不删除
     * @param data 要发送的数据
     * @param wait 数据是否需要同步响应
     */
    void appendDataToClient(const QByteArray& data,bool wait = false);
    /**
     * @brief getDataFromClient 从读取队列中取出首位数据(使用了信号槽,未调用该方法)
     * 功能和sig_receiveData一样
     * 注意 接收队列中的维护要有成对的 添加和删除操作 要防止数据一致添加不删除
     * @param data
     */
    void getDataFromClient(QByteArray& data);
    /**
     * @brief clearData 清空发送队列中的数据
     */
    void clearData();
    /**
     * @brief setSocket 设置该线程客户端的连接socket
     * 当作为客户端要连接服务端时 填写服务器的host和port
     * socket 可以在函数中自己创建 这样保证接口外少作操作
     * 当作为服务端时 要填写socket ,此socket为客户端请求服务端建立的连
     * @param socket socket指针
     * @param host  服务器地址
     * @param port  服务器端口
     * @return
     */
    bool setClient(QTcpSocket* socket = NULL,QString host = "",int port = 0);
    /**
     * @brief openClient 打开连接 默认是打开状态
     * 调用closeClient后需要再次打开时可调用此方法
     * @return
     */
    bool openClient();
    /**
     * @brief closeClient 关闭当前连接
     * 关闭当前的socket连接 不再进行数据读写
     * 但是仍保留该连接的线程 线程处于暂停状态
     * 当线程启动 被关闭的socket再次发起连接时仍可使用
     * @return
     */
    bool closeClient();
    /**
     * @brief deleteClient 删除当前连接
     * 同时该线程也发送finish信号 线程一并删除
     * socket如果再次请求连接 会建立新的线程与连接
     * @return
     */
    bool deleteClient();
    /**
     * @brief reconnectClient 执行一次断开重连
     * 主要在用于如果没有心跳时 检测到断开后 执行一次socket的断开
     * (因为有时断开后socket状态仍检测为connected 所以调用该方法 手动将socket状态置为unconnected)
     * @return
     */
    bool reconnectClient();
    /**
     * @brief getClientState 获取连接当前的连接状态
     * @return
     */
    QTcpSocket::SocketState getClientState();
    /**
     * @brief clientName 返回连接名称
     * @return
     */
    QString clientName();
    /**
     * @brief clientProperty
     * 返回连接属性
     * @return
     */
    QVariantHash clientProperty();
protected:
    void do_once();
    void do_something();
    void do_end();
    void setSleep();
public slots:
    /**
     * @brief slot_sendData 发送数据的槽函数 跨线程时可使用
     * 数据由数据处理线程打包完成后,发送信号触发此函数,将数据保存在该对象的发送队列中依次发送
     * 或者其他要发送数据的模块 与该槽函数建立连接
     * @param data
     */
    void slot_sendData(QByteArray data);
    /**
     * @brief slot_sendSharedPointer 发送数据槽函数 跨线程时可使用
     * @param data 使用智能指针创建的数据
     */
    void slot_sendSharedPointer(QSharedPointer<QByteArray> data);
    /**
     * @brief slot_stateChangedByUser 由外部触发判断的状态改变(例如心跳)
     * @param state
     */
    void slot_stateChangedByUser(int state);
private slots:
    /**
     * @brief slot_stateChanged m_client对象的连接状态改变时
     * 触发该槽函数保存新的连接状态
     * 并且发送连接状态更改信号 通知
     * @param host
     * @param state
     */
    void slot_stateChanged(const QString& host,const int& state);
    void slot_readyReadData(QString host, QByteArray data);
signals:
    /**
     * @brief sig_receiveData 连接线程收到数据信号
     * 连接收到客户端发送数据后,发送此信号,数据处理线程收到后存储到其对象的解析队列中依次解析
     * 或者其他要接受数据的模块 与该信号建立连接
     * @param host
     * @param data
     */
    void sig_receiveData(QString host,QByteArray data);

    /// 接收到数据信号 带有socket port参数
    void sig_receiveData(QString host, int port, QByteArray data);
    /**
     * @brief sig_stateChanged 当前连接的连接状态发生改变时
     * @param state
     * @param host
     */
    void sig_stateChanged(QString host,int state);
    /// 连接状态发生变化 带有socket port参数
    void sig_stateChanged(QString host, int port, int state);
    /**
     * @brief sig_stateChangedByUser 用户层触发的连接状态变化(比如心跳超时)
     * @param host
     * @param state
     */
    void sig_stateChangedByUser(QString host, int state);
    void sig_stateChangedByUser(QString host, int port, int state);
    /**
     * @brief sig_connetTimeOut
     * 超过一定次数次连接超时
     */
    void sig_connetTimeOut();
    // 发送数据给client 内部用
    void sig_sendDataToClient(QByteArray data);
private:
    /**
     * @brief m_socketType 当前的连接类型
     */
    SocketType m_socketType;
    /**
     * @brief m_host 当前连接地址
     * 作为客户端时 为要连接的服务端的ip
     * 作为服务端时 为与服务端连接的客户端的ip
     */
    QString m_host;
    /**
     * @brief m_port 当前连接端口
     * 作为客户端时 服务端port
     * 作为服务端时 客户端方的port
     */
    int m_port;
    /**
     * @brief m_socket 当前使用的socket
     * 因为当前的客户端可能会更换socket 所以单独作为一个变量保存
     * 对当前socke的操作都在ClientSocket中进行 保证独立性模块性
     */
    QTcpSocket* m_socket;
    /**
     * @brief m_client 当前客户端
     * 注意 只能在线程中访问该对象及其内部数据 (跨线程问题)
     */
    ClientSocket* m_client;
    /**
     * @brief m_state 当前连接的连接状态
     */
    QTcpSocket::SocketState m_state;
    QMutex m_clientMutex;
    /**
     * @brief m_isWaitReply 是否需要等待回应 同步操作时置为true 等待回应
     */
    bool m_waitReply;
    /**
     * @brief m_waitClose 是否关闭当前连接
     */
    bool m_waitClose;
    /**
     * @brief m_waitReconnect 是否执行一次断开
     */
    bool m_waitReconnect;
    /**
     * @brief m_reconCount
     * 与服务端连接失败后 执行重连尝试的次数
     */
    int m_reconCount = 0;
    /**
     * @brief m_reconFailStop
     * 尝试m_reconCount次重连失败后 是否停止线程
     */
    bool m_reconFailStop = false;
    /**
     * @brief m_WriteQue 发送队列
     * 经过数据协议层处理线程处理完,可以发送的数据
     */
    QQueue<QByteArray> m_WriteQue;
    /**
     * @brief m_ReadQue 接收队列
     * 未用
     */
    QQueue<QByteArray> m_ReadQue;
    /**
     * @brief m_connName 连接名称
     */
    QString m_connName;

    /**
     * @brief m_propertyMap
     * 属性
     * 可自定义设置比如来源、名称等
     * 使用variantMap方便扩展
     */
    QVariantHash m_propertyMap;

};
#endif // CLIENTTHREAD_H
