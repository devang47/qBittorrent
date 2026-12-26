/*
 * Bittorrent Client using Qt and libtorrent.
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
#include <QPalette>
#include <QPixmap>
#include <QStyle>

class QFont;
class QIcon;
class QPainter;
class QRect;
class QRectF;

// Shared look of the custom painted widgets (torrent list, sidebar, details pane)
namespace UIStyle
{
    inline constexpr int ROW_RADIUS = 7;

    QColor secondaryText(const QPalette &palette);
    QColor selection(const QPalette &palette);
    QColor hover(const QPalette &palette);
    QColor field(const QPalette &palette); // background of search fields
    QColor track(const QPalette &palette); // unfilled part of progress and pieces bars
    QColor separator(const QPalette &palette);

    // Opaque color between `from` (`ratio` is 0) and `to` (`ratio` is 1)
    QColor blend(const QColor &from, const QColor &to, qreal ratio);

    // Two points smaller than `font` but not smaller than 9 points, for secondary text
    QFont smallFont(const QFont &font);

    // Fills `rect` with a rounded selection/hover background if `state` asks for it.
    // Selected rows keep the regular text color, so don't use `QPalette::HighlightedText` on it.
    void paintRowBackground(QPainter *painter, const QRect &rect, QStyle::State state, const QPalette &palette);

    // Pill shaped bar. `progress` is in range [0, 1]
    void paintProgress(QPainter *painter, const QRectF &rect, qreal progress, const QColor &color, const QPalette &palette);

    // Monochrome version of `icon` in the given color, centered in a square. Results are cached in `QPixmapCache`
    QPixmap tintedIcon(const QIcon &icon, int size, const QColor &color, qreal devicePixelRatio);
}
