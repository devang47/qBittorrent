/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2025  Vladimir Golovnev <glassez@yandex.ru>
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

#include "transferlistdelegate.h"

#include <algorithm>

#include <QCache>
#include <QFontMetrics>
#include <QHeaderView>
#include <QIcon>
#include <QModelIndex>
#include <QPainter>
#include <QStaticText>
#include <QTextOption>
#include <QTreeView>

#include "base/global.h"
#include "base/types.h"
#include "transferlistmodel.h"
#include "uistyle.h"

namespace
{
    const int ROW_HEIGHT = 50;
    const int ROW_MARGIN = 6;
    const int PROGRESS_WIDTH = 150;
    const int BADGE_SIZE = 24;
    const int BADGE_ICON_SIZE = 14;
    const int BADGE_SPACING = 10;
    const int LINE_SPACING = 1;

    QFont nameFont(QFont font)
    {
        font.setWeight(QFont::Medium);
        return font;
    }

    QFont valueFont(QFont font)
    {
        if (font.pointSizeF() > 0)
            font.setPointSizeF(font.pointSizeF() - 1);
        return font;
    }

    struct TextKey
    {
        QString text;
        QFont font;
        int width;
        Qt::TextElideMode elideMode;

        bool operator==(const TextKey &other) const = default;
    };

    size_t qHash(const TextKey &key, const size_t seed = 0)
    {
        return qHashMulti(seed, key.text, key.font, key.width);
    }

    void drawText(QPainter *painter, const QRect &rect, const QString &text, const QFont &font, const QColor &color
            , const QStyleOptionViewItem &option, const Qt::Alignment alignment = (Qt::AlignLeft | Qt::AlignVCenter))
    {
        // Text layout is the slowest part of painting while most of the texts are the same every time.
        // Never deleted since the texts use fonts that don't exist anymore when static objects are destroyed
        static auto *const cache = new QCache<TextKey, QStaticText>(2000);

        painter->setFont(font);
        painter->setPen(color);

        const TextKey key {text, font, rect.width(), option.textElideMode};
        QStaticText *staticText = cache->object(key);
        if (!staticText)
        {
            const QString singleLineText = QString(text).replace(u'\n', u' ');
            staticText = new QStaticText(painter->fontMetrics().elidedText(singleLineText, option.textElideMode, rect.width()));
            staticText->setTextFormat(Qt::PlainText);
            QTextOption textOption;
            textOption.setTextDirection(option.direction);
            staticText->setTextOption(textOption);
            staticText->prepare(painter->transform(), font);
            cache->insert(key, staticText);
        }

        const QSizeF size = staticText->size();
        const bool isRightAligned = QStyle::visualAlignment(option.direction, alignment).testFlag(Qt::AlignRight);
        painter->drawStaticText(QPointF((rect.x() + (isRightAligned ? (rect.width() - size.width()) : 0))
                , (rect.y() + ((rect.height() - size.height()) / 2))), *staticText);
    }

    // Paints the part of the row background that belongs to the given cell.
    // Row width doesn't depend on the cell, so that all the parts form a single rounded shape.
    void paintBackground(QPainter *painter, const QStyleOptionViewItem &option)
    {
        if (!(option.state & (QStyle::State_Selected | QStyle::State_MouseOver)))
            return;

        const auto *view = static_cast<const QTreeView *>(option.widget);
        const QHeaderView *header = view->header();
        const QRect viewportRect = view->viewport()->rect();

        QRect rowRect = option.rect;
        rowRect.setLeft(-header->offset());
        rowRect.setWidth(std::max(header->length(), viewportRect.width()));

        QRect cellRect = QStyle::visualRect(option.direction, viewportRect, option.rect);
        if (cellRect.right() == (header->length() - header->offset() - 1))
            cellRect.setRight(rowRect.right());  // last column

        painter->save();
        painter->setClipRect(QStyle::visualRect(option.direction, viewportRect, cellRect), Qt::IntersectClip);
        UIStyle::paintRowBackground(painter, QStyle::visualRect(option.direction, viewportRect, rowRect.adjusted(ROW_MARGIN, 1, -ROW_MARGIN, -1))
                , option.state, option.palette);
        painter->restore();
    }
}

TransferListDelegate::TransferListDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QSize TransferListDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QFontMetrics nameMetrics {nameFont(option.font)};
    const QFontMetrics detailsMetrics {UIStyle::smallFont(option.font)};
    const int height = std::max(ROW_HEIGHT, (nameMetrics.height() + LINE_SPACING + detailsMetrics.height() + 12));

    int width = 0;
    switch (index.column())
    {
    case TransferListModel::TR_NAME:
        width = BADGE_SIZE + BADGE_SPACING
                + std::max(nameMetrics.horizontalAdvance(index.data().toString()), detailsMetrics.horizontalAdvance(detailsText(index)));
        break;
    case TransferListModel::TR_PROGRESS:
        return {PROGRESS_WIDTH, height};
    default:
        width = QFontMetrics(valueFont(option.font)).horizontalAdvance(index.data().toString());
        break;
    }

    // Text is elided when it is wider than its rounded width
    return {(width + 1 + (2 * CELL_PADDING)), height};
}

void TransferListDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    paintBackground(painter, option);

    QStyleOptionViewItem cellOption {option};
    cellOption.state &= ~(QStyle::State_Selected | QStyle::State_MouseOver);  // already painted
    cellOption.rect.adjust(CELL_PADDING, 0, -CELL_PADDING, 0);

    painter->save();
    switch (index.column())
    {
    case TransferListModel::TR_NAME:
        paintName(painter, cellOption, index);
        break;

    case TransferListModel::TR_PROGRESS:
        {
            const int progress = static_cast<int>(index.data(TransferListModel::UnderlyingDataRole).toReal());
            const auto color = index.data(Qt::ForegroundRole).value<QColor>();

            cellOption.rect.adjust(-ProgressBarPainter::MARGIN, 0, ProgressBarPainter::MARGIN, 0);
            cellOption.font = valueFont(option.font);
            cellOption.fontMetrics = QFontMetrics(cellOption.font);
            m_progressBarPainter.paint(painter, cellOption, index.data().toString(), progress, color);
        }
        break;

    default:
        {
            const bool isActiveSpeed = ((index.column() == TransferListModel::TR_DLSPEED) || (index.column() == TransferListModel::TR_UPSPEED))
                    && (index.data(TransferListModel::UnderlyingDataRole).toLongLong() > 0);
            const QColor color = isActiveSpeed ? option.palette.color(QPalette::Text) : UIStyle::secondaryText(option.palette);
            const QVariant alignment = index.data(Qt::TextAlignmentRole);

            drawText(painter, cellOption.rect, index.data().toString(), valueFont(option.font), color, option
                    , (alignment.isValid() ? alignment.value<Qt::Alignment>() : (Qt::AlignLeft | Qt::AlignVCenter)));
        }
        break;
    }
    painter->restore();
}

void TransferListDelegate::paintName(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QRect rect = option.rect;
    const auto toVisualRect = [&option, &rect](const QRect &logicalRect) -> QRect
    {
        return QStyle::visualRect(option.direction, rect, logicalRect);
    };

    QColor color = index.data(Qt::ForegroundRole).value<QColor>();
    if (!color.isValid())
        color = UIStyle::secondaryText(option.palette);

    painter->setClipRect(rect, Qt::IntersectClip);

    const QRect badgeRect = toVisualRect({rect.left(), (rect.top() + ((rect.height() - BADGE_SIZE) / 2)), BADGE_SIZE, BADGE_SIZE});
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(color.red(), color.green(), color.blue(), (color.alpha() * 15 / 100)));
    painter->drawEllipse(badgeRect);

    const int iconMargin = (BADGE_SIZE - BADGE_ICON_SIZE) / 2;
    const auto icon = index.data(Qt::DecorationRole).value<QIcon>();
    const QPoint iconPos = badgeRect.topLeft() + QPoint(iconMargin, iconMargin);
    if (icon.name().isEmpty())
    {
        // Not a symbol, it has its own colors
        icon.paint(painter, QRect(iconPos, QSize(BADGE_ICON_SIZE, BADGE_ICON_SIZE)));
    }
    else
    {
        const QPixmap pixmap = UIStyle::tintedIcon(icon, BADGE_ICON_SIZE, color, painter->device()->devicePixelRatio());
        // Symbols are too thin at this size, the second pass makes their antialiased edges stronger
        painter->drawPixmap(iconPos, pixmap);
        painter->drawPixmap(iconPos, pixmap);
    }

    const QFont font = nameFont(option.font);
    const QFont detailsFont = UIStyle::smallFont(option.font);
    const int nameHeight = QFontMetrics(font).height();
    const int detailsHeight = QFontMetrics(detailsFont).height();

    QRect lineRect = rect.adjusted((BADGE_SIZE + BADGE_SPACING), ((rect.height() - nameHeight - LINE_SPACING - detailsHeight) / 2), 0, 0);
    lineRect.setHeight(nameHeight);
    drawText(painter, toVisualRect(lineRect), index.data().toString(), font, option.palette.color(QPalette::Text), option);

    lineRect.translate(0, (nameHeight + LINE_SPACING));
    lineRect.setHeight(detailsHeight);
    drawText(painter, toVisualRect(lineRect), detailsText(index), detailsFont, UIStyle::secondaryText(option.palette), option);
}

QString TransferListDelegate::detailsText(const QModelIndex &index) const
{
    const auto value = [&index](const TransferListModel::Column column) -> QVariant
    {
        return index.siblingAtColumn(column).data(TransferListModel::UnderlyingDataRole);
    };
    const auto text = [&index](const TransferListModel::Column column) -> QString
    {
        return index.siblingAtColumn(column).data().toString();
    };

    QStringList parts {text(TransferListModel::TR_STATUS)};

    // size is unknown until the metadata is received
    if (value(TransferListModel::TR_SIZE).toLongLong() > 0)
    {
        const QString size = text(TransferListModel::TR_SIZE);
        const QString completed = text(TransferListModel::TR_COMPLETED);

        if (value(TransferListModel::TR_PROGRESS).toReal() >= 100)
        {
            parts.append(size);
            if (const QString ratio = text(TransferListModel::TR_RATIO); !ratio.isEmpty())
                parts.append(index.model()->headerData(TransferListModel::TR_RATIO, Qt::Horizontal).toString() + u' ' + ratio);
        }
        else
        {
            // zero value can be hidden by user
            parts.append(completed.isEmpty() ? size : tr("%1 of %2", "e.g.: 1.5 MiB of 3.0 GiB").arg(completed, size));
            if (value(TransferListModel::TR_ETA).toLongLong() < MAX_ETA)
                parts.append(tr("%1 left", "e.g.: 1h 20m left").arg(text(TransferListModel::TR_ETA)));
        }
    }

    return parts.join(u" \u00B7 "_s);
}
