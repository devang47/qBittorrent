/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2023  Nick Korotysh <nick.korotysh@gmail.com>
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

#include "badger.h"

#include <chrono>

#include <QElapsedTimer>

#import "badgeview.h"

using namespace std::chrono_literals;

// Redrawing the Dock icon costs more than updating a torrent in the list
static const std::chrono::milliseconds UPDATE_INTERVAL = 5s;

namespace MacUtils
{
    struct Badger::Impl
    {
        BadgeView *view = nullptr;
        QElapsedTimer lastUpdateTimer;
        bool isShown = false;
    };

    Badger::Badger()
        : m_impl(std::make_unique<Impl>())
    {
    }

    Badger::~Badger() = default;

    void Badger::updateSpeed(const int64_t dlRate, const int64_t ulRate)
    {
        const bool isShown = (dlRate > 0) || (ulRate > 0);
        if (isShown && m_impl->isShown && !m_impl->lastUpdateTimer.hasExpired(UPDATE_INTERVAL.count()))
            return;

        if (!m_impl->view)
        {
            if (!isShown)
                return;

            m_impl->view = [[BadgeView alloc] init];
            NSApp.dockTile.contentView = m_impl->view;
        }

        m_impl->isShown = isShown;
        m_impl->lastUpdateTimer.start();
        // only update if the badged values change
        if ([m_impl->view setRatesWithDownload:dlRate upload:ulRate])
            [NSApp.dockTile display];
    }
}
