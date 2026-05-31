#ifndef CLIENTSOCKET_H
#define CLIENTSOCKET_H

#include <QObject>
#include <QTcpSocket>
#include <QMutex>
#include <QMutexLocker>
#include "qprotocolunit_global.h"
/**
 * @brief The ClientSocket class socket连接
 * 负责socket连接的数据的读写 以及作为客户端时发起向服务端的连接
 * ** 该类对象只在ClientThread线程中存在,在主线程访问该对象及其中方法时都会提示有线程错误 **
 */
class QPROTOCOLUNIT_EXPORT ClientSocket : public QObject
{
    Q_OBJECT
public:
    explicit ClientSocket(QString host = "",int port = 0,QObject *parent = 0);
    ~ClientSocket();

    /**
     * @brief setSocket 设置当前客户端的连接socket
     * 调用该对象的其他方法之前必须先调用该方法
     * @param socket
     * @param type 0-作为客户端 1-作为服务端
     * @return
     */
    bool setSocket(QTcpSocket* socket,int type = 1);
    /**
     * @brief readClientData 从客户端读取数据
     * @param data
     * @param host
     * @return
     */
    bool readDataFromSocket(QByteArray& data,QString& host);
    /**
     * @brief writeClientData 向客户端发送数据
     * @param data
     * @return
     */
    bool writeDataToSocket(const QByteArray& data);
    /**
     * @brief closeSocket 断开连接 不再进行数据读写
     * @return
     */
    void closeSocket();
    QTcpSocket::SocketState getSocketState();
    /**
     * @brief startConnectCheck
     * 检查连接状态 执行重连操作 单位毫秒
     */
    void startConnectCheck(int ms=5000);

private slots:
    /**
     * @brief slot_socketStateChanged 当前socket连接状态改变时出发此槽函数
     * 状态发生改变时 展示新的状态 有需要的可以连接
     */
    void slot_socketStateChanged(QAbstractSocket::SocketState state);
    void slot_socketErrorOccurred(QAbstractSocket::SocketError error);
    /**
     * @brief slot_socketReadyRead 有数据待读时会触发此函数-被动等待数据方式
     *
     */
    void slot_socketReadyRead();
private:
    /**
     * @brief connectCheck 检查连接状态
     * 每次读写操作前 使用该方法 该方法检查连接状态,并且在客户端连接模式下
     * 如果连接断开则执行一次重连操作;
     * 注意 有时网络断开后QTcpSocket 仍未判断为连接状态
     * 程序中最好再添加心跳包机制检测网络状态
     * @return
     */
    bool connectCheck();
signals:
    void sig_stateChanged(QString host,int state);
    void sig_readyReadData(QString host, QByteArray data);
private:

    QMutex m_mutex;
    /**
     * @brief m_socket
     * 注意 该socket指针 由主线程中指针传递给ClientThread,再有ClientThread指针传递过来
     * 所以有三处的三个socket指针指向这一个socket 要保证delte时只有一处
     */
    QTcpSocket* m_socket;
    /**
     * @brief m_type 当前socket类型 同ClientThread中socketType枚举
     * 1 作为服务端
     * 0 作为客户端
     */
    int m_type;
    /**
     * @brief m_hostip 服务器ip
     * 作为客户端连接时使用
     */
    QString m_hostip;
    /**
     * @brief m_hostport 服务器端口
     * 作为客户端连接时使用
     */
    int m_hostport;
};

#endif // CLIENTSOCKET_H
