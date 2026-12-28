/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2024  Jonathan Ketchker
 * Copyright (C) 2015-2024  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2006  Christophe Dumez <chris@qbittorrent.org>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If you
 * modify file(s), you may extend this exception to your version of the file(s),
 * but you are not obligated to do so. If you do not wish to do so, delete this
 * exception statement from your version.
 */

#pragma once

#include "base/path.h"

#include <QHash>
#include <QNetworkProxy>
#include <QObject>
#include <QQueue>
#include <QSet>
#include <QtTypes>

#include <chrono>

class QNetworkAccessManager;
class QNetworkCookie;
class QNetworkReply;
class QSslError;
class QStringView;
class QUrl;

namespace Net
{
    struct ServiceID
    {
        QString hostName;
        int port;

        [[nodiscard]] static ServiceID fromURL(const QUrl& url);
    };

    [[nodiscard]] std::size_t qHash(const ServiceID& serviceID, const std::size_t seed = 0U);
    [[nodiscard]] bool operator==(const ServiceID& lhs, const ServiceID& rhs);

    enum class DownloadStatus
    {
        Success,
        RedirectedToMagnet,
        Failed
    };

    class DownloadRequest
    {
    public:
        explicit DownloadRequest(const QString& url);
        DownloadRequest(const DownloadRequest& other) = default;

        [[nodiscard]] QString url() const;
        [[nodiscard]] DownloadRequest& url(const QString& value);

        [[nodiscard]] QString userAgent() const;
        [[nodiscard]] DownloadRequest& userAgent(const QString& value);

        [[nodiscard]] qint64 limit() const;
        [[nodiscard]] DownloadRequest& limit(const qint64 value);

        [[nodiscard]] bool saveToFile() const;
        [[nodiscard]] DownloadRequest& saveToFile(const bool value);

        // if saveToFile is set, the file is saved in destFileName
        // (deprecated) if destFileName is not provided, the file will be saved
        // in a temporary file, the name of file is set in DownloadResult::filePath
        [[nodiscard]] Path destFileName() const;
        [[nodiscard]] DownloadRequest& destFileName(const Path& value);

        // when disabled, a redirection that downgrades HTTPS to a non-HTTPS scheme
        // makes the request fail instead of being followed, matching the policy
        // Qt applies by default (QNetworkRequest::NoLessSafeRedirectPolicy) but
        // that we opt out of by handling redirections manually
        [[nodiscard]] bool allowInsecureRedirect() const;
        [[nodiscard]] DownloadRequest& allowInsecureRedirect(const bool value);

    private:
        QString m_url;
        QString m_userAgent;
        qint64 m_limit = 0;
        bool m_saveToFile = false;
        Path m_destFileName;
        bool m_allowInsecureRedirect = false;
    };

    struct DownloadResult
    {
        QString url;
        DownloadStatus status = DownloadStatus::Failed;
        QString errorString;
        QByteArray data;
        Path filePath{};
        QString magnetURI;
    };

    class DownloadHandler : public QObject
    {
        Q_OBJECT
        Q_DISABLE_COPY_MOVE(DownloadHandler)

    public:
        using QObject::QObject;

        virtual void cancel() = 0;

    signals:
        void finished(const DownloadResult& result);
    };

    class DownloadHandlerImpl;

    class DownloadManager final : public QObject
    {
        Q_OBJECT
        Q_DISABLE_COPY_MOVE(DownloadManager)

    public:
        static void initInstance();
        static void freeInstance();
        [[nodiscard]] static DownloadManager* instance();

        [[nodiscard]] DownloadHandler* download(const DownloadRequest& downloadRequest, const bool useProxy);

        template <typename Context, typename Func>
        void download(const DownloadRequest& downloadRequest, const bool useProxy, const Context context, Func&& slot);

        void registerSequentialService(const ServiceID& serviceID, const std::chrono::seconds delay = std::chrono::seconds(0));

        [[nodiscard]] QList<QNetworkCookie> cookiesForUrl(const QUrl& url) const;
        [[nodiscard]] bool setCookiesFromUrl(const QList<QNetworkCookie>& cookieList, const QUrl& url);
        [[nodiscard]] QList<QNetworkCookie> allCookies() const;
        void setAllCookies(const QList<QNetworkCookie>& cookieList);
        [[nodiscard]] bool deleteCookie(const QNetworkCookie& cookie);

        [[nodiscard]] static bool hasSupportedScheme(const QStringView url);

    private:
        class NetworkCookieJar;

        explicit DownloadManager(QObject* const parent = nullptr);

        void applyProxySettings();
        void processWaitingJobs(const ServiceID& serviceID);
        void processRequest(DownloadHandlerImpl* const downloadHandler);

        static DownloadManager* m_instance;
        NetworkCookieJar* m_networkCookieJar = nullptr;
        QNetworkAccessManager* m_networkManager = nullptr;
        QNetworkProxy m_proxy;

        // m_sequentialServices value is delay for same host requests
        QHash<ServiceID, std::chrono::seconds> m_sequentialServices;
        QSet<ServiceID> m_busyServices;
        QHash<ServiceID, QQueue<DownloadHandlerImpl*>> m_waitingJobs;
    };

    template <typename Context, typename Func>
    void DownloadManager::download(const DownloadRequest& downloadRequest, const bool useProxy, const Context context, Func&& slot)
    {
        const DownloadHandler* const handler = download(downloadRequest, useProxy);
        connect(handler, &DownloadHandler::finished, context, slot);
    }
}
