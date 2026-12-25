/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2010  Christophe Dumez <chris@qbittorrent.org>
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

#include "proptabbar.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QPainter>
#include <QRadioButton>

#include "base/global.h"
#include "gui/uistyle.h"

namespace
{
    const int TRACK_PADDING = 2;
    const int TRACK_RADIUS = 7;
    const int SEGMENT_RADIUS = TRACK_RADIUS - TRACK_PADDING;
    const int SEGMENT_PADDING = 10;

    bool isDark(const QPalette &palette)
    {
        return palette.color(QPalette::Active, QPalette::Base).lightness() < 127;
    }

    // Segments are radio buttons, so that the keyboard and accessibility tools handle them as such
    class SegmentButton final : public QRadioButton
    {
    public:
        using QRadioButton::QRadioButton;

        QSize sizeHint() const override
        {
            const QFontMetrics metrics = fontMetrics();
            return {(metrics.horizontalAdvance(text()) + (2 * SEGMENT_PADDING)), (metrics.height() + 8)};
        }

    private:
        bool hitButton(const QPoint &pos) const override
        {
            return rect().contains(pos);
        }

        void paintEvent([[maybe_unused]] QPaintEvent *event) override
        {
            QPainter painter {this};
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(Qt::NoPen);

            // The background of the checked one is painted by the tab bar
            if (underMouse() && !isChecked())
            {
                painter.setBrush(UIStyle::hover(palette()));
                painter.drawRoundedRect(rect(), SEGMENT_RADIUS, SEGMENT_RADIUS);
            }

            if (hasFocus())
            {
                painter.setPen(QPen(palette().color(QPalette::Active, QPalette::Accent), 2));
                painter.setBrush(Qt::NoBrush);
                painter.drawRoundedRect(rect().adjusted(1, 1, -1, -1), (SEGMENT_RADIUS - 1), (SEGMENT_RADIUS - 1));
            }

            painter.setPen(palette().color(QPalette::Active, QPalette::Text));
            painter.drawText(rect(), (Qt::AlignCenter | Qt::TextSingleLine), text());
        }
    };
}

PropTabBar::PropTabBar(QWidget *parent)
    : QWidget(parent)
    , m_btnGroup {new QButtonGroup(this)}
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins((14 + TRACK_PADDING), (9 + TRACK_PADDING), (14 + TRACK_PADDING), (9 + TRACK_PADDING));
    layout->setSpacing(1);

    QFont buttonFont = font();
    buttonFont.setPointSizeF(buttonFont.pointSizeF() - 1);

    const auto addButton = [this, layout, buttonFont](const PropertyTab tab, const QString &text, const Qt::Key shortcutKey)
    {
        auto *button = new SegmentButton(text, this);
        button->setFont(buttonFont);
        button->setAttribute(Qt::WA_LayoutUsesWidgetRect);
        button->setShortcut(Qt::ALT | shortcutKey);
        layout->addWidget(button);
        m_btnGroup->addButton(button, tab);
    };
    addButton(MainTab, tr("General"), Qt::Key_G);
    addButton(TrackersTab, tr("Trackers"), Qt::Key_C);
    addButton(PeersTab, tr("Peers"), Qt::Key_R);
    addButton(URLSeedsTab, tr("HTTP Sources"), Qt::Key_B);
    addButton(FilesTab, tr("Content"), Qt::Key_Z);
    addButton(SpeedTab, tr("Speed"), Qt::Key_D);
    layout->addStretch();

    // SIGNAL/SLOT
    connect(m_btnGroup, &QButtonGroup::idClicked
            , this, &PropTabBar::setCurrentIndex);
}

int PropTabBar::currentIndex() const
{
    return m_currentIndex;
}

void PropTabBar::setCurrentIndex(int index)
{
    if (index >= m_btnGroup->buttons().size())
        index = 0;
    // If asked to hide or if the currently selected tab is clicked
    if ((index < 0) || (m_currentIndex == index))
    {
        if (m_currentIndex >= 0)
        {
            // The checked button of an exclusive group cannot be unchecked
            m_btnGroup->setExclusive(false);
            m_btnGroup->button(m_currentIndex)->setChecked(false);
            m_btnGroup->setExclusive(true);
            m_currentIndex = -1;
            update();
            emit visibilityToggled(false);
        }
        return;
    }
    // Nothing was selected, show!
    if (m_currentIndex < 0)
        emit visibilityToggled(true);
    // Select the new button
    m_btnGroup->button(index)->setChecked(true);
    m_currentIndex = index;
    update();
    // Emit the signal
    emit tabChanged(index);
}

void PropTabBar::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};

    // The splitter handle is hidden when the pane is collapsed
    if (m_currentIndex < 0)
        painter.fillRect(0, 0, width(), 1, UIStyle::separator(palette()));

    const QRect segmentsRect = m_btnGroup->button(MainTab)->geometry() | m_btnGroup->button(SpeedTab)->geometry();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(isDark(palette()) ? QColor(255, 255, 255, 20) : QColor(0, 0, 0, 13));
    painter.drawRoundedRect(segmentsRect.adjusted(-TRACK_PADDING, -TRACK_PADDING, TRACK_PADDING, TRACK_PADDING), TRACK_RADIUS, TRACK_RADIUS);

    if (m_currentIndex >= 0)
    {
        const QRect segmentRect = m_btnGroup->button(m_currentIndex)->geometry();
        painter.setBrush(QColor(0, 0, 0, 40));
        painter.drawRoundedRect(segmentRect.translated(0, 1), SEGMENT_RADIUS, SEGMENT_RADIUS);
        painter.setBrush(isDark(palette()) ? QColor(0x5a, 0x5a, 0x60) : palette().color(QPalette::Active, QPalette::Base));
        painter.drawRoundedRect(segmentRect, SEGMENT_RADIUS, SEGMENT_RADIUS);
    }
}
