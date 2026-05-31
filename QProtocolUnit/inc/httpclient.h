#ifndef HTTPCLIENT_H
#define HTTPCLIENT_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QMutex>
#include <QMutexLocker>
#include <QHttpMultiPart>
#include <QtNetwork/QNetworkCookie>
#include <QtNetwork/QNetworkCookieJar>
#include "qprotocolunit_global.h"

/**
 * @brief The HttpCookies class
 * 获取cookie接口
 */
class QPROTOCOLUNIT_EXPORT HttpCookies : public QNetworkCookieJar
{
    Q_OBJECT
public:
    explicit HttpCookies(QObject* parent = 0);
    QList<QNetworkCookie> getCookies();
    void setCookies(const QList<QNetworkCookie>& cookieList);
private:
};
/**
 * @brief The HttpClient class
 * http 客户端请求接口类
 */
class QPROTOCOLUNIT_EXPORT HttpClient : public QObject
{
    Q_OBJECT
public:
    explicit HttpClient(QObject *parent = 0);
    ~HttpClient();
    /**
     * @brief httpClientGetData 通过链接下载数据
     * @param url
     */
    bool httpClientGetData(QString url);
    /**
     * @brief httpClientPostData post数据
     * @param url
     * @param data
     * @return
     */
    bool httpClientPostData(QString url,QByteArray data = QByteArray());
    bool httpClientPostMultiData();
    QByteArray httpClientPost(QString url, QByteArray data = QByteArray());
    QByteArray post(QString url, QMap<QString, QString> headers, QByteArray data = QByteArray());
    QByteArray get(QString url, QMap<QString, QString> headers);
    /**
     * @brief readDataFromHttp 主动读取http数据
     * @param data
     */
    bool readDataFromHttp(QByteArray &data);
signals:
    void sig_reply(QByteArray data);
public slots:
    void slot_Request(QString url);
    void slot_Request(QString url,QByteArray data);
    void slot_del();
private slots:
    void slot_readReply();
    void slot_readFinish();
private:
    QNetworkAccessManager* m_httpMagr;
    QNetworkReply* m_httpReply;
    QNetworkRequest* m_httpRequest;
    QMutex m_mutex;
    QByteArray m_buffer;
    HttpCookies m_cookies;
    QSharedPointer<QNetworkAccessManager> m_magrp;
};
QPROTOCOLUNIT_EXPORT HttpClient* getHttpClient();
class QPROTOCOLUNIT_EXPORT HttpClientHandler : public QObject
{
    Q_OBJECT
public:
    explicit HttpClientHandler();
    ~HttpClientHandler();
    void getData(QString url);
    QByteArray postData(QString url,QByteArray data = QByteArray());
    QByteArray post(QString url, QMap<QString, QString> headers);
    QByteArray get(QString url, QMap<QString, QString> headers);
    void release();
signals:
    void sig_clientRequest(QString url);
    void sig_clientRequest(QString url,QByteArray data);
    void sig_release();
private slots:
    void slot_clientReply(QByteArray data);
private:
    HttpClient* m_client;
};
QPROTOCOLUNIT_EXPORT HttpClientHandler* getClientHandler();
QPROTOCOLUNIT_EXPORT HttpClientHandler* getClientHandler_tow();

#endif // HTTPCLIENT_H
