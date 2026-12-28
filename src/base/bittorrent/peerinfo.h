/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2015-2023  Vladimir Golovnev <glassez@yandex.ru>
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

#include <QCoreApplication>
#include <libtorrent/peer_info.hpp>

class QBitArray;

namespace BitTorrent
{
    struct PeerAddress;

    class PeerInfo
    {
        Q_DECLARE_TR_FUNCTIONS(PeerInfo)

    public:
        explicit PeerInfo() = default;
        PeerInfo(const lt::peer_info& nativeInfo, const QBitArray& allPieces);

        [[nodiscard]] bool fromDHT() const;
        [[nodiscard]] bool fromPeX() const;
        [[nodiscard]] bool fromLSD() const;

        [[nodiscard]] bool isInteresting() const;
        [[nodiscard]] bool isChocked() const;
        [[nodiscard]] bool isRemoteInterested() const;
        [[nodiscard]] bool isRemoteChocked() const;
        [[nodiscard]] bool isSupportsExtensions() const;
        [[nodiscard]] bool isLocalConnection() const;

        [[nodiscard]] bool isHandshake() const;
        [[nodiscard]] bool isConnecting() const;
        [[nodiscard]] bool isOnParole() const;
        [[nodiscard]] bool isSeed() const;

        [[nodiscard]] bool isShadowBanned() const;

        [[nodiscard]] bool optimisticUnchoke() const;
        [[nodiscard]] bool isSnubbed() const;
        [[nodiscard]] bool isUploadOnly() const;
        [[nodiscard]] bool isEndgameMode() const;
        [[nodiscard]] bool isHolepunched() const;

        [[nodiscard]] bool useI2PSocket() const;
        [[nodiscard]] bool useUTPSocket() const;
        [[nodiscard]] bool useSSLSocket() const;

        [[nodiscard]] bool isRC4Encrypted() const;
        [[nodiscard]] bool isPlaintextEncrypted() const;

        [[nodiscard]] PeerAddress address() const;
        [[nodiscard]] QString I2PAddress() const;
        [[nodiscard]] QString client() const;
        [[nodiscard]] QString peerIdClient() const;
        [[nodiscard]] qreal progress() const;
        [[nodiscard]] int payloadUpSpeed() const;
        [[nodiscard]] int payloadDownSpeed() const;
        [[nodiscard]] qlonglong totalUpload() const;
        [[nodiscard]] qlonglong totalDownload() const;
        [[nodiscard]] QBitArray pieces() const;
        [[nodiscard]] QString connectionType() const;
        [[nodiscard]] qreal relevance() const;
        [[nodiscard]] QString flags() const;
        [[nodiscard]] QString flagsDescription() const;
        [[nodiscard]] QString country() const;
        [[nodiscard]] int downloadingPieceIndex() const;

    private:
        [[nodiscard]] qreal calcRelevance(const QBitArray& allPieces) const;
        void determineFlags();

        lt::peer_info m_nativeInfo = {};
        qreal m_relevance = 0;
        QString m_flags;
        QString m_flagsDescription;

        mutable QString m_country;
        mutable QString m_I2PAddress;
    };
}
