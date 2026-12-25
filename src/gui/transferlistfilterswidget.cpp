/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2023-2025  Vladimir Golovnev <glassez@yandex.ru>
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

#include "transferlistfilterswidget.h"

#include <QApplication>
#include <QEvent>
#include <QIcon>
#include <QListWidgetItem>
#include <QMenu>
#include <QPainter>
#include <QProxyStyle>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyleOptionSlider>
#include <QTreeView>
#include <QUrl>
#include <QVBoxLayout>

#include "base/bittorrent/session.h"
#include "base/global.h"
#include "base/preferences.h"
#include "base/utils/compare.h"
#include "transferlistfilters/categoryfilterwidget.h"
#include "transferlistfilters/filteritemdelegate.h"
#include "transferlistfilters/statusfilterwidget.h"
#include "transferlistfilters/tagfilterwidget.h"
#include "transferlistfilters/trackersfilterwidget.h"
#include "transferlistfilters/trackerstatusfilterwidget.h"
#include "transferlistfilterswidgetitem.h"
#include "transferlistwidget.h"
#include "uistyle.h"
#include "utils.h"

namespace
{
    // Thin scroll bar that lies in the margin of the rows and looks the same for all system settings
    class ScrollBarStyle final : public QProxyStyle
    {
    public:
        int styleHint(const StyleHint hint, const QStyleOption *option, const QWidget *widget, QStyleHintReturn *returnData) const override
        {
            return (hint == SH_ScrollBar_Transient) ? 0 : QProxyStyle::styleHint(hint, option, widget, returnData);
        }

        int pixelMetric(const PixelMetric metric, const QStyleOption *option, const QWidget *widget) const override
        {
            if ((metric == PM_ScrollBarExtent) || (metric == PM_ScrollView_ScrollBarOverlap))
                return FilterItemDelegate::BACKGROUND_MARGIN;

            return QProxyStyle::pixelMetric(metric, option, widget);
        }

        void drawComplexControl([[maybe_unused]] const ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const override
        {
            const QRect sliderRect = subControlRect(CC_ScrollBar, option, SC_ScrollBarSlider, widget);
            const QRectF thumbRect {(option->rect.x() + 2.0), (sliderRect.y() + 2.0), (option->rect.width() - 4.0), (sliderRect.height() - 4.0)};
            const bool isActive = option->activeSubControls.testFlag(SC_ScrollBarSlider);
            const QPalette &palette = option->palette;
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing);
            painter->setPen(Qt::NoPen);
            painter->setBrush(UIStyle::blend(palette.color(QPalette::Window), palette.color(QPalette::Text), (isActive ? 0.55 : 0.3)));
            painter->drawRoundedRect(thumbRect, (thumbRect.width() / 2), (thumbRect.width() / 2));
            painter->restore();
        }
    };

    // The built-in rows ("All" and "Uncategorized"/"Untagged") are of no use without the other ones
    void hideSectionWhenUnused(QWidget *section, QTreeView *view)
    {
        const auto update = [section, view]
        {
            const bool isUsed = (view->model()->rowCount() > 2);
            if (!isUsed)
                view->setCurrentIndex(view->model()->index(0, 0));
            section->setVisible(isUsed);
        };
        QObject::connect(view->model(), &QAbstractItemModel::rowsInserted, section, update);
        QObject::connect(view->model(), &QAbstractItemModel::rowsRemoved, section, update);
        QObject::connect(view->model(), &QAbstractItemModel::modelReset, section, update);
        update();
    }
}

TransferListFiltersWidget::TransferListFiltersWidget(QWidget *parent, TransferListWidget *transferList, const bool downloadFavicon)
    : QWidget(parent)
    , m_transferList {transferList}
{
    updatePalette();

    Preferences *const pref = Preferences::instance();

    // Construct lists
    auto *mainWidget = new QWidget;
    auto *mainWidgetLayout = new QVBoxLayout(mainWidget);
    mainWidgetLayout->setContentsMargins(0, 8, 0, 8);
    mainWidgetLayout->setSpacing(10);
    mainWidgetLayout->setAlignment(Qt::AlignTop);

    {
        auto *statusFilterWidget = new StatusFilterWidget(this, transferList);
        auto *item = new TransferListFiltersWidgetItem(tr("Status"), statusFilterWidget, this);
        item->setChecked(pref->getStatusFilterState());
        connect(item, &TransferListFiltersWidgetItem::toggled, statusFilterWidget, &StatusFilterWidget::toggleFilter);
        connect(item, &TransferListFiltersWidgetItem::toggled, pref, &Preferences::setStatusFilterState);
        statusFilterWidget->toggleFilter(item->isChecked());
        mainWidgetLayout->addWidget(item);
    }

    {
        auto *categoryFilterWidget = new CategoryFilterWidget(this);
        connect(categoryFilterWidget, &CategoryFilterWidget::actionDeleteTorrentsTriggered
                , transferList, &TransferListWidget::deleteVisibleTorrents);
        connect(categoryFilterWidget, &CategoryFilterWidget::actionStopTorrentsTriggered
                , transferList, &TransferListWidget::stopVisibleTorrents);
        connect(categoryFilterWidget, &CategoryFilterWidget::actionStartTorrentsTriggered
                , transferList, &TransferListWidget::startVisibleTorrents);
        connect(categoryFilterWidget, &CategoryFilterWidget::actionForceStartTorrentsTriggered
                , transferList, &TransferListWidget::forceStartVisibleTorrents);
        connect(categoryFilterWidget, &CategoryFilterWidget::categoryChanged
                , transferList, &TransferListWidget::applyCategoryFilter);

        auto *item = new TransferListFiltersWidgetItem(tr("Categories"), categoryFilterWidget, this);
        item->setChecked(pref->getCategoryFilterState());
        connect(item, &TransferListFiltersWidgetItem::toggled, this, [this, categoryFilterWidget](const bool enabled)
        {
            m_transferList->applyCategoryFilter(enabled ? categoryFilterWidget->currentCategory() : QString());
        });
        connect(item, &TransferListFiltersWidgetItem::toggled, pref, &Preferences::setCategoryFilterState);
        mainWidgetLayout->addWidget(item);
        hideSectionWhenUnused(item, categoryFilterWidget);
    }

    {
        auto *tagFilterWidget = new TagFilterWidget(this);
        connect(tagFilterWidget, &TagFilterWidget::actionDeleteTorrentsTriggered
                , transferList, &TransferListWidget::deleteVisibleTorrents);
        connect(tagFilterWidget, &TagFilterWidget::actionStopTorrentsTriggered
                , transferList, &TransferListWidget::stopVisibleTorrents);
        connect(tagFilterWidget, &TagFilterWidget::actionStartTorrentsTriggered
                , transferList, &TransferListWidget::startVisibleTorrents);
        connect(tagFilterWidget, &TagFilterWidget::actionForceStartTorrentsTriggered
                , transferList, &TransferListWidget::forceStartVisibleTorrents);
        connect(tagFilterWidget, &TagFilterWidget::tagChanged
                , transferList, &TransferListWidget::applyTagFilter);

        auto *item = new TransferListFiltersWidgetItem(tr("Tags"), tagFilterWidget, this);
        item->setChecked(pref->getTagFilterState());
        connect(item, &TransferListFiltersWidgetItem::toggled, this, [this, tagFilterWidget](const bool enabled)
        {
            m_transferList->applyTagFilter(enabled ? tagFilterWidget->currentTag() : std::nullopt);
        });
        connect(item, &TransferListFiltersWidgetItem::toggled, pref, &Preferences::setTagFilterState);
        mainWidgetLayout->addWidget(item);
        hideSectionWhenUnused(item, tagFilterWidget);
    }

    const int trackerStatusItemPos = mainWidgetLayout->count();

    {
        m_trackersFilterWidget = new TrackersFilterWidget(this, transferList, downloadFavicon);

        auto *item = new TransferListFiltersWidgetItem(tr("Trackers"), m_trackersFilterWidget, this);
        item->setChecked(pref->getTrackerFilterState());
        connect(item, &TransferListFiltersWidgetItem::toggled, m_trackersFilterWidget, &TrackersFilterWidget::toggleFilter);
        connect(item, &TransferListFiltersWidgetItem::toggled, pref, &Preferences::setTrackerFilterState);
        m_trackersFilterWidget->toggleFilter(item->isChecked());
        mainWidgetLayout->addWidget(item);
    }

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidget(mainWidget);

    auto *scrollBarStyle = new ScrollBarStyle;
    scrollBarStyle->setParent(this);
    scroll->verticalScrollBar()->setStyle(scrollBarStyle);
    scroll->verticalScrollBar()->setAttribute(Qt::WA_OpaquePaintEvent, false);

    auto *vLayout = new QVBoxLayout(this);
    // leave a place for the separator
    vLayout->setContentsMargins((isRightToLeft() ? 1 : 0), 0, (isRightToLeft() ? 0 : 1), 0);
    vLayout->addWidget(scroll);

    const auto createTrackerStatusItem = [this, mainWidgetLayout, trackerStatusItemPos, pref]
    {
        auto *trackerStatusFilterWidget = new TrackerStatusFilterWidget(this, m_transferList);
        auto *item = new TransferListFiltersWidgetItem(tr("Tracker status"), trackerStatusFilterWidget, this);
        item->setChecked(pref->getTrackerStatusFilterState());
        connect(item, &TransferListFiltersWidgetItem::toggled, trackerStatusFilterWidget, &TrackerStatusFilterWidget::toggleFilter);
        connect(item, &TransferListFiltersWidgetItem::toggled, pref, &Preferences::setTrackerStatusFilterState);
        trackerStatusFilterWidget->toggleFilter(item->isChecked());
        mainWidgetLayout->insertWidget(trackerStatusItemPos, item);
    };

    const auto removeTrackerStatusItem = [mainWidgetLayout, trackerStatusItemPos]
    {
        QLayoutItem *layoutItem = mainWidgetLayout->takeAt(trackerStatusItemPos);
        delete layoutItem->widget();
        delete layoutItem;
    };

    m_useSeparateTrackerStatusFilter = pref->useSeparateTrackerStatusFilter();
    if (m_useSeparateTrackerStatusFilter)
        createTrackerStatusItem();

    connect(pref, &Preferences::changed, this, [this, pref, createTrackerStatusItem, removeTrackerStatusItem]
    {
        if (m_useSeparateTrackerStatusFilter == pref->useSeparateTrackerStatusFilter())
            return;

        m_useSeparateTrackerStatusFilter = !m_useSeparateTrackerStatusFilter;
        if (m_useSeparateTrackerStatusFilter)
            createTrackerStatusItem();
        else
            removeTrackerStatusItem();
    });
}

void TransferListFiltersWidget::setDownloadTrackerFavicon(bool value)
{
    m_trackersFilterWidget->setDownloadTrackerFavicon(value);
}

void TransferListFiltersWidget::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);

    if (event->type() == QEvent::PaletteChange)
        updatePalette();
}

void TransferListFiltersWidget::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    painter.fillRect(rect(), palette().color(QPalette::Window));
    painter.fillRect((isRightToLeft() ? 0 : (width() - 1)), 0, 1, height(), UIStyle::separator(palette()));
}

void TransferListFiltersWidget::updatePalette()
{
    // Tint the background a bit, so that the sidebar is distinct from the torrents list
    const QPalette appPalette = QApplication::palette();
    const QColor background = UIStyle::blend(appPalette.color(QPalette::Active, QPalette::Base), appPalette.color(QPalette::Active, QPalette::Text), 0.05);

    QPalette newPalette = palette();
    newPalette.setColor(QPalette::Window, background);
    newPalette.setColor(QPalette::Base, background);
    if (newPalette != palette())
        setPalette(newPalette);
}
