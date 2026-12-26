/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2025  Vladimir Golovnev <glassez@yandex.ru>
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

#include "transferlistfilterswidgetitem.h"

#include <QCheckBox>
#include <QFont>
#include <QPainter>
#include <QString>
#include <QStyleOption>
#include <QVBoxLayout>

#include "transferlistfilters/filteritemdelegate.h"
#include "uistyle.h"

namespace
{
    const int ARROW_SIZE = 7;

    class ArrowCheckBox final : public QCheckBox
    {
    public:
        using QCheckBox::QCheckBox;

    private:
        bool hitButton(const QPoint &pos) const override
        {
            return rect().contains(pos);
        }

        void paintEvent(QPaintEvent *) override
        {
            QPainter painter {this};

            if (hasFocus())
                FilterItemDelegate::paintFocusRing(&painter, rect().adjusted(FilterItemDelegate::BACKGROUND_MARGIN, 0, -FilterItemDelegate::BACKGROUND_MARGIN, 0), palette());

            const QRect contentRect = rect().adjusted(FilterItemDelegate::CONTENT_MARGIN, 0, -FilterItemDelegate::CONTENT_MARGIN, 0);
            const QRect arrowRect {(contentRect.right() + 1 - ARROW_SIZE), contentRect.top(), ARROW_SIZE, contentRect.height()};

            QStyleOption option;
            option.initFrom(this);
            FilterItemDelegate::paintExpandArrow(&painter, QStyle::visualRect(layoutDirection(), rect(), arrowRect), option, isChecked());

            const QRect textRect = QStyle::visualRect(layoutDirection(), rect(), contentRect.adjusted(0, 0, -(2 * ARROW_SIZE), 0));
            painter.setPen(UIStyle::secondaryText(palette()));
            painter.drawText(textRect, (Qt::AlignVCenter | QStyle::visualAlignment(layoutDirection(), Qt::AlignLeft))
                , fontMetrics().elidedText(text(), Qt::ElideRight, textRect.width()));
        }
    };
}

TransferListFiltersWidgetItem::TransferListFiltersWidgetItem(const QString &caption, QWidget *filterWidget, QWidget *parent)
    : QWidget(parent)
    , m_caption {new ArrowCheckBox(caption, this)}
    , m_filterWidget {filterWidget}
{
    QFont font = UIStyle::smallFont(this->font());
    font.setWeight(QFont::DemiBold);
    m_caption->setFont(font);
    // Otherwise native margins of the check box are applied to the entire section
    m_caption->setAttribute(Qt::WA_LayoutUsesWidgetRect);
#ifdef Q_OS_MACOS
    m_caption->setAttribute(Qt::WA_MacShowFocusRect, false);
#endif
    m_caption->setFixedHeight(m_caption->fontMetrics().height() + 8);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->setAlignment(Qt::AlignTop);
    layout->addWidget(m_caption);
    layout->addWidget(m_filterWidget);

    m_filterWidget->setVisible(m_caption->isChecked());

    connect(m_caption, &QCheckBox::toggled, m_filterWidget, &QWidget::setVisible);
    connect(m_caption, &QCheckBox::toggled, this, &TransferListFiltersWidgetItem::toggled);
}

bool TransferListFiltersWidgetItem::isChecked() const
{
    return m_caption->isChecked();
}

void TransferListFiltersWidgetItem::setChecked(const bool value)
{
    m_caption->setChecked(value);
}
