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

#include <QStyledItemDelegate>

class QAbstractItemView;

// Draws an item of any sidebar filter: icon, name and torrents count at the opposite edge
class FilterItemDelegate final : public QStyledItemDelegate
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(FilterItemDelegate)

public:
    // Horizontal distance from the edges of the sidebar to the selection background and to the content
    inline static constexpr int BACKGROUND_MARGIN = 8;
    inline static constexpr int CONTENT_MARGIN = 16;

    // `isMain`: selected "All" item is highlighted like any other one. The other filters use a quiet background
    // for it, so that accent color marks only the filters that really hide something.
    explicit FilterItemDelegate(QAbstractItemView *view, bool isMain = false);

    static void paintExpandArrow(QPainter *painter, const QRect &rect, const QStyleOption &option, bool isExpanded);
    static void paintFocusRing(QPainter *painter, const QRect &rect, const QPalette &palette);

private:
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    bool helpEvent(QHelpEvent *event, QAbstractItemView *view, const QStyleOptionViewItem &option, const QModelIndex &index) override;

    bool m_isMain = false;
};
