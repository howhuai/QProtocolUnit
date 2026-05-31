#ifndef PROTOCOLFORM_H
#define PROTOCOLFORM_H

#include <QWidget>
#include "serversocket.h"
#include <QTimer>
#include "clienttableviewmodel.h"
namespace Ui {
class ProtocolForm;
}

class ProtocolForm : public QWidget
{
    Q_OBJECT

public:
    explicit ProtocolForm(QWidget *parent = 0);
    ~ProtocolForm();

private slots:

    //作为客户端 连接服务端
    void on_pb_conServer_clicked();
    //作为客户端 暂停连接
    void on_pb_client_stopcon_clicked();
    //作为客户端 删除连接
    void on_pb_client_delcon_clicked();
    //作为客户端 打开连接
    void on_pb_client_opencon_clicked();

    //作为服务端或者客户端 收到新的消息
    void slot_newMsg(QString host, int port, QByteArray data);
    //作为服务端或者客户端 收到新的连接状态改变
    void slot_newState(QString host, int port, int state);

    //作为服务端 启动服务端
    void on_pb_startServer_clicked();
    //作为服务端 建立了新的连接
    void slot_newClient(QString ip, int port);

    //作为服务端 选中客户端列表中某个连接
    void on_tv_server_client_clicked(const QModelIndex &index);
    //作为服务端 暂停某个客户端连接
    void on_pb_server_stopcon_clicked();
    //作为服务端 启动某个客户端连接
    void on_pb_server_opencon_clicked();
    //作为服务端 删除某个客户端连接
    void on_pb_server_delcon_clicked();
    //作为服务端 向客户端发送数据
    void on_pb_server_write_clicked();
    //作为服务端 清空发送区域
    void on_pb_server_write_clear_clicked();
    //作为服务端 关闭服务端
    void on_pb_server_close_clicked();
    //作为服务端 暂停所有客户端连接
    void on_pb_server_stopallclient_clicked();
    //作为服务端 打开所有客户端连接
    void on_pb_server_openallclient_clicked();
    //作为服务端  删除所有客户端连接
    void on_pb_server_delallclient_clicked();

    void on_pb_client_read_clear_clicked();

    void on_pb_client_write_clicked();

    void on_pb_client_write_clear_clicked();

    void on_pb_addToBlackList_clicked();

    void on_pb_removeFromBlackList_clicked();

    void on_pb_clearServerRead_clicked();

private:
    Ui::ProtocolForm *ui;
    //作为服务端时 服务端实例
    ServerSocket m_server;
    QTcpSocket* m_socket;
    //作为客户端时 客户端实例
    ClientThread* m_client;
    ClientTableViewModel* m_model;
    QTimer* m_timer;
};

#endif // PROTOCOLFORM_H
