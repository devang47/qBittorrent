/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2025  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2020  Prince Gupta <jagannatharjun11@gmail.com>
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

#include "progressbarpainter.h"

#include <algorithm>

#include <QApplication>
#include <QPainter>
#include <QPalette>
#include <QStyle>
#include <QStyleOptionViewItem>

#include "base/global.h"
#include "uistyle.h"
#include "uithememanager.h"

namespace
{
    const int BAR_HEIGHT = 5;
    const int MIN_BAR_WIDTH = 24;
    const int SPACING = 8;
}

ProgressBarPainter::ProgressBarPainter(QObject *parent)
    : QObject(parent)
{
    applyUITheme();
    connect(UIThemeManager::instance(), &UIThemeManager::themeChanged, this, &ProgressBarPainter::applyUITheme);
}

void ProgressBarPainter::paint(QPainter *painter, const QStyleOptionViewItem &option, const QString &text, const int progress, const QColor &color) const
{
    const QStyle *style = option.widget ? option.widget->style() : QApplication::style();
    const bool isEnabled = option.state.testFlag(QStyle::State_Enabled);
    // Bar in its regular color isn't visible on the accent color, selection of inactive window is gray
    const bool isHighlighted = option.state.testFlag(QStyle::State_Selected) && option.state.testFlag(QStyle::State_Active);

    QPalette palette = option.palette;
    if (!isEnabled)
        palette.setCurrentColorGroup(QPalette::Disabled);
    if (isHighlighted)
        palette.setColor(QPalette::Text, palette.color(QPalette::HighlightedText));

    const QColor textColor = palette.color(QPalette::Text);
    QColor barColor = textColor;
    if (isEnabled && !isHighlighted)
    {
        if (color.isValid())
            barColor = color;
        else
            barColor = m_chunkColor.isValid() ? m_chunkColor : palette.color(QPalette::Accent);
    }

    const QRect rect = option.rect.adjusted(MARGIN, 0, -MARGIN, 0);
    // Reserve the same space in all rows, so that the bars have the same length
    const int textWidth = std::max(option.fontMetrics.horizontalAdvance(u"99.9%"_s), option.fontMetrics.horizontalAdvance(text));
    const int barWidth = rect.width() - textWidth - SPACING;

    painter->save();
    style->drawPrimitive(QStyle::PE_PanelItemViewItem, &option, painter, option.widget);

    if (barWidth >= MIN_BAR_WIDTH)
    {
        const QRect barRect {rect.left(), (rect.top() + ((rect.height() - BAR_HEIGHT) / 2)), barWidth, BAR_HEIGHT};
        UIStyle::paintProgress(painter, QStyle::visualRect(option.direction, rect, barRect), (progress / 100.0), barColor, palette);
    }

    painter->setFont(option.font);
    painter->setPen(textColor);
    painter->drawText(rect, (QStyle::visualAlignment(option.direction, Qt::AlignRight) | Qt::AlignVCenter | Qt::TextSingleLine)
            , option.fontMetrics.elidedText(text, option.textElideMode, rect.width()));
    painter->restore();
}

void ProgressBarPainter::applyUITheme()
{
    m_chunkColor = UIThemeManager::instance()->getColor(u"ProgressBar"_s);
}
