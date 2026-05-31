#include "protocolform.h"
#include <QApplication>
#include "udpform.h"
#include <QDebug>
#include <QThread>
#include "httpclient.h"
#include "logmanager.h"
#include <QString>
#include <QPair>
#include <QObject>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    LogManager log;
    log.InitLog("./log","QProtocol",true);
    qDebug()<<"+++++++++++++++++ application start ++++++++++++++++ "<<QThread::currentThread() << QThread::currentThreadId();

    ProtocolForm w;
    w.show();



    /// 验证pair相等判断
    //    {
    //        QPair<QString, int> pair1("data", 1);
    //        QPair<QString, int> pair2("data", 1);
    //        QPair<QString, int> pair3("data", 3);

    //        if(pair1 == pair2){
    //            qDebug() << "pair equal ++ ";
    //        }
    //        QMap<QPair<QString, int>, QString> tmap;
    //        tmap.insert(pair1, "data");
    //        if(tmap.contains(pair2)){
    //            qDebug() << "contains pair ++ 2";
    //        }
    //        if(tmap.contains(pair1)){
    //            qDebug() << "contains pair ++ 1";
    //        }
    //        if(tmap.contains(pair3)){
    //            qDebug() << "contains pair ++ 3";
    //        }
    //    }

    /// pgsql
    {
        //        QSqlDatabase db = QSqlDatabase::addDatabase("QPSQL");
        //        db.setHostName("127.0.0.1");
        //        db.setPort(5432);
        //        db.setDatabaseName("integratedata");
        //        // 需要改成自己的用户名和密码
        //        db.setUserName("root");
        //        db.setPassword("sunshine");
        //        if (db.open()) {
        //            LOG_INFO() << "pgsql open success";
        //        } else {
        //            LOG_ERROR() << "pgsql open fail" << db.lastError().text();
        //        }
        //        QSqlQuery query(db);
        //        QString isql = QObject::tr("insert into wrf_wrf (id_d, time, post, csgkid, devid, isupload) values ('%1', '%2', %3, '%4', '%5', '%6')")
        //                .arg("f43tdsa6644ffa8974321hfn").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")).arg(43.2)
        //                .arg("d3423432").arg("5r56t6e3").arg('0');
        //        if(query.exec(isql)){
        //            LOG_INFO() << QObject::tr("数据插入成功");
        //        }else{
        //            LOG_ERROR() << QObject::tr("数据插入失败") << isql << query.lastError().text();
        //        }
    }

    UDPForm u;
    u.show();
    //QString url = QString("https://search.jd.com/Search?keyword=帽子").append("&enc=utf-8&qrst=1&rt=1&stop=1&vt=2&wq=帽子").append("&psort=0");

    //QByteArray rep =  getClientHandler()->postData("https://search.jd.com/Search?keyword=头盔&enc=utf-8&wq=头盔&pvid=b834b5ed76ff4f6b949ecdec5a48254a");
    //QMap<QString, QString> headers;
    //QByteArray rrep = getClientHandler()->post(url,headers);

    //LOG_INFO()<<"+++++++++++++++++++ get rep +++++++++++++++++++++" <<rrep.data();
    //getClientHandler()->release();
    //QByteArray rrep = getClientHandler()->post("https://search.jd.com/Search?keyword=头盔&enc=utf-8&wq=头盔",headers);
    //getClientHandler()->release();
    qDebug()<<"main run start";
    return a.exec();
}
