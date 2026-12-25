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

#include "uistyle.h"

#include <algorithm>

#include <QFont>
#include <QIcon>
#include <QPainter>
#include <QPixmapCache>
#include <QRectF>

#include "base/global.h"

namespace
{
    QColor withAlpha(QColor color, const int alpha)
    {
        color.setAlpha(alpha);
        return color;
    }

    bool isDark(const QPalette &palette)
    {
        return palette.color(QPalette::Active, QPalette::Base).lightness() < 127;
    }

    QColor textWithAlpha(const QPalette &palette, const int lightAlpha, const int darkAlpha)
    {
        return withAlpha(palette.color(QPalette::Active, QPalette::Text), (isDark(palette) ? darkAlpha : lightAlpha));
    }
}

QColor UIStyle::secondaryText(const QPalette &palette)
{
    return textWithAlpha(palette, 160, 165);
}

QColor UIStyle::selection(const QPalette &palette)
{
    return withAlpha(palette.color(QPalette::Active, QPalette::Accent), (isDark(palette) ? 70 : 36));
}

QColor UIStyle::hover(const QPalette &palette)
{
    return textWithAlpha(palette, 10, 14);
}

QColor UIStyle::field(const QPalette &palette)
{
    return textWithAlpha(palette, 15, 22);
}

QColor UIStyle::track(const QPalette &palette)
{
    return textWithAlpha(palette, 28, 38);
}

QColor UIStyle::separator(const QPalette &palette)
{
    return textWithAlpha(palette, 26, 30);
}

QColor UIStyle::blend(const QColor &from, const QColor &to, const qreal ratio)
{
    const auto blendChannel = [ratio](const int a, const int b) { return qRound(a + ((b - a) * ratio)); };
    return {blendChannel(from.red(), to.red()), blendChannel(from.green(), to.green()), blendChannel(from.blue(), to.blue())};
}

QFont UIStyle::smallFont(const QFont &font)
{
    QFont result = font;
    if (font.pointSizeF() > 0)
        result.setPointSizeF(std::max(font.pointSizeF() - 2, 9.0));
    return result;
}

void UIStyle::paintRowBackground(QPainter *painter, const QRect &rect, const QStyle::State state, const QPalette &palette)
{
    const bool isSelected = state.testFlag(QStyle::State_Selected);
    if (!isSelected && !state.testFlag(QStyle::State_MouseOver))
        return;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(isSelected ? selection(palette) : hover(palette));
    painter->drawRoundedRect(rect, ROW_RADIUS, ROW_RADIUS);
    painter->restore();
}

void UIStyle::paintProgress(QPainter *painter, const QRectF &rect, const qreal progress, const QColor &color, const QPalette &palette)
{
    const qreal radius = rect.height() / 2;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(track(palette));
    painter->drawRoundedRect(rect, radius, radius);

    if (progress > 0)
    {
        // never narrower than a dot, so that the first percents are visible and rounded
        QRectF filled = rect;
        filled.setWidth(std::clamp((rect.width() * progress), rect.height(), std::max(rect.width(), rect.height())));
        painter->setBrush(color);
        painter->drawRoundedRect(filled, radius, radius);
    }
    painter->restore();
}

QPixmap UIStyle::tintedIcon(const QIcon &icon, const int size, const QColor &color, const qreal devicePixelRatio)
{
    const QString cacheKey = u"tinted/%1/%2/%3/%4"_s.arg(icon.cacheKey()).arg(size).arg(color.rgba()).arg(devicePixelRatio);

    QPixmap pixmap;
    if (!QPixmapCache::find(cacheKey, &pixmap))
    {
        // Symbols have various aspect ratios, center them so that adjacent texts are aligned
        pixmap = QPixmap(QSize(size, size) * devicePixelRatio);
        pixmap.setDevicePixelRatio(devicePixelRatio);
        pixmap.fill(Qt::transparent);
        QPainter painter {&pixmap};
        icon.paint(&painter, QRect(0, 0, size, size));
        // Symbols have the opacity of the text color (85%), add the rest
        painter.setCompositionMode(QPainter::CompositionMode_Plus);
        painter.setOpacity(0.2);
        icon.paint(&painter, QRect(0, 0, size, size));
        painter.setOpacity(1);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(QRect(0, 0, size, size), color);
        painter.end();
        QPixmapCache::insert(cacheKey, pixmap);
    }

    return pixmap;
}
