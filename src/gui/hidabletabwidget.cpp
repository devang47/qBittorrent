/*
 * Bittorrent Client using Qt and libtorrent.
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

#include "hidabletabwidget.h"

#include <QTabBar>

#ifdef Q_OS_MACOS
#include <QFontMetrics>
#include <QPainter>
#include <QPaintEvent>
#include <QStyle>

#include "uistyle.h"

namespace
{
    // Segmented control, the same as the one of the details pane
    class SegmentedTabBar final : public QTabBar
    {
    public:
        explicit SegmentedTabBar(QWidget *parent)
            : QTabBar(parent)
        {
            setDrawBase(false);
            setExpanding(false);
            setAttribute(Qt::WA_Hover);
        }

    private:
        static constexpr int LEFT_MARGIN = 12; // belongs to the first tab
        static constexpr int MARGIN = 8;
        static constexpr int PADDING = 2;

        QSize tabSizeHint(const int index) const override
        {
            const int leftMargin = (index == 0) ? LEFT_MARGIN : 0;
            return {(leftMargin + fontMetrics().horizontalAdvance(tabText(index)) + 24), (fontMetrics().height() + 8 + (2 * MARGIN))};
        }

        QSize minimumTabSizeHint(const int index) const override
        {
            return tabSizeHint(index);
        }

        void paintEvent([[maybe_unused]] QPaintEvent *event) override
        {
            const auto segmentRect = [this](const int index)
            {
                return QRectF(tabRect(index)).adjusted(((index == 0) ? LEFT_MARGIN : 0), MARGIN, 0, -MARGIN);
            };
            const qreal radius = UIStyle::ROW_RADIUS;
            const bool isDark = palette().color(QPalette::Base).lightness() < 127;

            QPainter painter {this};
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(Qt::NoPen);
            painter.setBrush(UIStyle::field(palette()));
            painter.drawRoundedRect((segmentRect(0) | segmentRect(count() - 1)), radius, radius);

            const int hoveredIndex = underMouse() ? tabAt(mapFromGlobal(QCursor::pos())) : -1;
            for (int i = 0; i < count(); ++i)
            {
                const QRectF rect = segmentRect(i).adjusted(PADDING, PADDING, -PADDING, -PADDING);
                if (i == currentIndex())
                {
                    painter.setPen(hasFocus() ? QPen(palette().color(QPalette::Accent), 2) : QPen(Qt::NoPen));
                    painter.setBrush(isDark ? QColor(0x5a, 0x5a, 0x60) : palette().color(QPalette::Base));
                }
                else
                {
                    painter.setPen(Qt::NoPen);
                    painter.setBrush((i == hoveredIndex) ? UIStyle::hover(palette()) : QColor(Qt::transparent));
                }
                painter.drawRoundedRect(rect, (radius - PADDING), (radius - PADDING));
                painter.setPen(palette().color(QPalette::Text));
                painter.drawText(rect, (Qt::AlignCenter | Qt::TextShowMnemonic), tabText(i));
            }
        }
    };
}
#endif

HidableTabWidget::HidableTabWidget(QWidget *parent)
    : QTabWidget(parent)
{
#ifdef Q_OS_MACOS
    setTabBar(new SegmentedTabBar(this));
    // Let the pages reach the window edges
    setDocumentMode(true);
#endif

    // Skip single tab in keyboard navigation (no point navigating to it)
    tabBar()->setFocusPolicy(Qt::NoFocus);
}

void HidableTabWidget::tabInserted(const int index)
{
    QTabWidget::tabInserted(index);
    tabsCountChanged();
}

void HidableTabWidget::tabRemoved(const int index)
{
    QTabWidget::tabRemoved(index);
    tabsCountChanged();
}

void HidableTabWidget::tabsCountChanged()
{
    const qsizetype tabsCount = count();
    tabBar()->setVisible(tabsCount != 1);
    // Skip single tab in keyboard navigation (no point navigating to it)
    tabBar()->setFocusPolicy((tabsCount > 1) ? Qt::StrongFocus : Qt::NoFocus);
}

#ifdef Q_OS_MACOS
void HidableTabWidget::paintEvent(QPaintEvent *event)
{
    // Hide the pane for macintosh style
    if (!style()->inherits("QMacStyle"))
        QTabWidget::paintEvent(event);
}
#endif
