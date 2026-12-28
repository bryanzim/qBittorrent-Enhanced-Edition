/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2024  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2016  Eugene Shalygin
 * Copyright (C) 2006  Christophe Dumez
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

#include <QColor>
#include <QImage>
#include <QWidget>

class QHelpEvent;

namespace BitTorrent
{
    class Torrent;
}

class PiecesBar : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(PiecesBar)

    using base = QWidget;

public:
    explicit PiecesBar(QWidget* const parent = nullptr);

    void setTorrent(const BitTorrent::Torrent* const torrent);

    virtual void clear();

protected:
    [[nodiscard]] bool event(QEvent* const e) override;
    void enterEvent(QEnterEvent* const e) override;
    void leaveEvent(QEvent* const e) override;
    void mouseMoveEvent(QMouseEvent* const e) override;
    void paintEvent(QPaintEvent* const e) override;

    virtual void updateColors();
    void redraw();

    [[nodiscard]] QColor backgroundColor() const;
    [[nodiscard]] QColor borderColor() const;
    [[nodiscard]] QColor pieceColor() const;
    [[nodiscard]] QColor highlightedPieceColor() const;
    [[nodiscard]] QColor colorBoxBorderColor() const;

    [[nodiscard]] const QList<QRgb>& pieceColors() const;

    // mix two colors by light model, ratio <0, 1>
    [[nodiscard]] static QRgb mixTwoColors(const QRgb rgb1, const QRgb rgb2, const float ratio);

    static constexpr int borderWidth = 1;

private:
    void showToolTip([[maybe_unused]] const QHelpEvent* const event);
    void highlightFile(const int imagePos);

    [[nodiscard]] virtual QString simpleToolTipText() const = 0;
    [[nodiscard]] virtual QImage renderImage() = 0;

    void updateColorsImpl();

    const BitTorrent::Torrent* m_torrent = nullptr;
    QImage m_image;
    // buffered 256 levels gradient from bg_color to piece_color
    QList<QRgb> m_pieceColors;
    bool m_hovered = false;
    QRect m_highlightedRegion; // part of the bar can be highlighted; this rectangle is in the same frame as m_image
};
