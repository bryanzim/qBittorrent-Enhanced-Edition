/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2015  Vladimir Golovnev <glassez@yandex.ru>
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

#include "base/pathfwd.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDateTime>
#include <QHash>
#include <QVariant>
#include <QtTypes>

class QHostAddress;
class QString;

struct DataFieldDescriptor;

class GeoIPDatabase
{
    Q_DISABLE_COPY_MOVE(GeoIPDatabase)
    Q_DECLARE_TR_FUNCTIONS(GeoIPDatabase)

public:
    [[nodiscard]] static GeoIPDatabase* load(const Path& filename, QString& error);
    [[nodiscard]] static GeoIPDatabase* load(const QByteArray& data, QString& error);

    [[nodiscard]] QString type() const;
    [[nodiscard]] quint16 ipVersion() const;
    [[nodiscard]] QDateTime buildEpoch() const;
    [[nodiscard]] QString lookup(const QHostAddress& hostAddr) const;

private:
    explicit GeoIPDatabase(const QByteArray& data);

    [[nodiscard]] bool parseMetadata(const QVariantHash& metadata, QString& error);
    [[nodiscard]] bool loadDB(QString& error) const;
    [[nodiscard]] QVariantHash readMetadata() const;

    [[nodiscard]] QVariant readDataField(quint32& offset) const;
    [[nodiscard]] bool readDataFieldDescriptor(quint32& offset, DataFieldDescriptor& out) const;
    void fromBigEndian(uchar* const buf, const quint32 len) const;
    [[nodiscard]] QVariant readMapValue(quint32& offset, const quint32 count) const;
    [[nodiscard]] QVariant readArrayValue(quint32& offset, const quint32 count) const;

    template <typename T>
    [[nodiscard]] QVariant readPlainValue(quint32& offset, const quint8 len) const;

    // Metadata
    quint16 m_ipVersion = 0U;
    quint16 m_recordSize = 0U;
    quint32 m_nodeCount = 0U;
    int m_nodeSize = 0;
    int m_indexSize = 0;
    int m_recordBytes = 0;
    QDateTime m_buildEpoch;
    QString m_dbType;
    // Search data
    mutable QHash<quint32, QString> m_countries;
    const QByteArray m_data;
};
