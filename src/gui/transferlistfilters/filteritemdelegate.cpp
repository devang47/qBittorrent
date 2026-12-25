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

#include "filteritemdelegate.h"

#include <algorithm>

#include <QAbstractItemView>
#include <QApplication>
#include <QHelpEvent>
#include <QIcon>
#include <QPainter>
#include <QRegularExpression>
#include <QTextDocument>
#include <QToolTip>

#include "base/global.h"
#include "gui/uistyle.h"

namespace
{
    const int ICON_SIZE = 15;
    const int ROW_HEIGHT = 27;
    const int SPACING = 8;

    struct ItemLayout
    {
        QString name;
        QString count;
        QFont countFont;
        QRect backgroundRect;
        QRect iconRect;
        QRect nameRect;
        QRect countRect;
    };

    ItemLayout layoutItem(const QStyleOptionViewItem &option, const QModelIndex &index)
    {
        ItemLayout layout;

        // Item text always ends with the torrents count, e.g. "Name (2) (15)" is 15 torrents in "Name (2)".
        // Some translations use full width parentheses.
        static const QRegularExpression countRegex {uR"(^(.+?)\s*[(（](\d+)[)）]$)"_s, QRegularExpression::DotMatchesEverythingOption};
        const QString text = index.data().toString();
        const QRegularExpressionMatch match = countRegex.match(text);
        layout.name = match.hasMatch() ? match.captured(1) : text;
        layout.count = match.captured(2);
        layout.countFont = UIStyle::smallFont(option.font);

        // Geometry is calculated for the left-to-right layout and mirrored afterwards.
        // The item rect starts after the indentation, but the background covers the entire row.
        const QRect row {0, option.rect.y(), static_cast<const QAbstractItemView *>(option.widget)->viewport()->width(), option.rect.height()};
        const int indentation = (option.direction == Qt::RightToLeft) ? (row.right() - option.rect.right()) : option.rect.left();
        const int countWidth = QFontMetrics(layout.countFont).horizontalAdvance(layout.count);

        const QRect content = row.adjusted(std::max(indentation, FilterItemDelegate::CONTENT_MARGIN), 0, -FilterItemDelegate::CONTENT_MARGIN, 0);
        const QRect iconRect {content.left(), (content.top() + ((content.height() - ICON_SIZE) / 2)), ICON_SIZE, ICON_SIZE};
        const QRect countRect {(content.right() + 1 - countWidth), content.top(), countWidth, content.height()};
        const QRect nameRect = content.adjusted((ICON_SIZE + SPACING), 0, -(countWidth + SPACING), 0);

        layout.backgroundRect = row.adjusted(FilterItemDelegate::BACKGROUND_MARGIN, 0, -FilterItemDelegate::BACKGROUND_MARGIN, -1);
        layout.iconRect = QStyle::visualRect(option.direction, row, iconRect);
        layout.nameRect = QStyle::visualRect(option.direction, row, nameRect);
        layout.countRect = QStyle::visualRect(option.direction, row, countRect);
        return layout;
    }
}

FilterItemDelegate::FilterItemDelegate(QAbstractItemView *view, const bool isMain)
    : QStyledItemDelegate(view)
    , m_isMain {isMain}
{
    // Not every style enables it
    view->viewport()->setAttribute(Qt::WA_Hover);

    // Qt uses different default fonts for lists and trees
    view->setFont(QApplication::font());

    // Tree views fill the indentation area of the selected row by themselves
    QPalette palette;
    palette.setColor(QPalette::Highlight, Qt::transparent);
    view->setPalette(palette);
}

void FilterItemDelegate::paintExpandArrow(QPainter *painter, const QRect &rect, const QStyleOption &option, const bool isExpanded)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen({UIStyle::secondaryText(option.palette), 1.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin});
    painter->translate(QRectF(rect).center());
    if (isExpanded)
        painter->rotate(90);
    else if (option.direction == Qt::RightToLeft)
        painter->rotate(180);
    painter->drawPolyline(QPolygonF({{-1.5, -3}, {1.5, 0}, {-1.5, 3}}));
    painter->restore();
}

void FilterItemDelegate::paintFocusRing(QPainter *painter, const QRect &rect, const QPalette &palette)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen({palette.color(QPalette::Active, QPalette::Accent), 2});
    painter->setBrush(Qt::NoBrush);
    painter->drawRoundedRect(rect.adjusted(1, 1, -1, -1), (UIStyle::ROW_RADIUS - 1), (UIStyle::ROW_RADIUS - 1));
    painter->restore();
}

void FilterItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const ItemLayout layout = layoutItem(option, index);
    const bool isSelected = option.state.testFlag(QStyle::State_Selected);
    const bool isAllItem = (index.row() == 0) && !index.parent().isValid();
    const bool isAccented = isSelected && (m_isMain || !isAllItem);
    const QColor textColor = option.palette.color(QPalette::Active, QPalette::Text);
    const QColor secondaryColor = UIStyle::secondaryText(option.palette);
    // Shift accent color towards the text color to keep icons legible on the selection background
    const QColor accentColor = UIStyle::blend(option.palette.color(QPalette::Active, QPalette::Accent), textColor, 0.3);

    QStyle::State backgroundState = option.state;
    if (isSelected && !isAccented)
        backgroundState = QStyle::State_MouseOver;
    UIStyle::paintRowBackground(painter, layout.backgroundRect, backgroundState, option.palette);

    painter->save();

    if (option.state.testFlags(QStyle::State_HasFocus | QStyle::State_KeyboardFocusChange))
        paintFocusRing(painter, layout.backgroundRect, option.palette);

    // Symbols follow the text color. The other icons (e.g. tracker favicons) have their own colors.
    const auto icon = index.data(Qt::DecorationRole).value<QIcon>();
    if (icon.name().isEmpty())
        icon.paint(painter, layout.iconRect);
    else
        painter->drawPixmap(layout.iconRect, UIStyle::tintedIcon(icon, ICON_SIZE, (isAccented ? accentColor : secondaryColor), painter->device()->devicePixelRatio()));

    const int alignment = Qt::AlignVCenter | Qt::TextSingleLine;
    painter->setFont(option.font);
    painter->setPen(textColor);
    painter->drawText(layout.nameRect, (alignment | QStyle::visualAlignment(option.direction, Qt::AlignLeft))
            , option.fontMetrics.elidedText(layout.name, Qt::ElideRight, layout.nameRect.width()));
    painter->setFont(layout.countFont);
    painter->setPen(secondaryColor);
    if (layout.nameRect.width() > 0)
        painter->drawText(layout.countRect, (alignment | Qt::AlignHCenter), layout.count);

    painter->restore();
}

QSize FilterItemDelegate::sizeHint(const QStyleOptionViewItem &option, [[maybe_unused]] const QModelIndex &index) const
{
    // Items use the available width, there is no horizontal scrolling
    return {0, std::max(ROW_HEIGHT, (option.fontMetrics.height() + 8))};
}

bool FilterItemDelegate::helpEvent(QHelpEvent *event, QAbstractItemView *view, const QStyleOptionViewItem &option, const QModelIndex &index)
{
    if (event->type() == QEvent::ToolTip)
    {
        const ItemLayout layout = layoutItem(option, index);
        const bool isElided = option.fontMetrics.horizontalAdvance(layout.name) > layout.nameRect.width();
        QToolTip::showText(event->globalPos(), (isElided ? Qt::convertFromPlainText(index.data().toString()) : QString()), view);
        return true;
    }

    return QStyledItemDelegate::helpEvent(event, view, option, index);
}
