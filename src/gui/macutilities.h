/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2017  Brian Kendall <brian@briankendall.net>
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

#include <objc/objc.h>

#include "base/pathfwd.h"

class QMenu;
class QPixmap;
class QSize;
class QString;
class QWidget;

namespace MacUtils
{
    // Makes the system load what it needs for icons on another thread while the application is being created
    void preloadIconSupport();

    QPixmap pixmapForExtension(const QString &ext, const QSize &size);
    void overrideDockClickHandler(bool (*dockClickHandler)(id, SEL, ...));
    void askForNotificationPermission();
    void displayNotification(const QString &title, const QString &message);
    void openFiles(const PathList &pathList);

    bool isMagnetLinkAssocSet();
    void setMagnetLinkAssoc();
    bool isTorrentFileAssocSet();
    void setTorrentFileAssoc();

    QString badgeLabelText();
    void setBadgeLabelText(const QString &text);

    void setupWindowMenu(QMenu *windowMenu);

    // Draws the shown windows now instead of after the pending events
    void flushWindows();

    // Qt keeps up to 3 images of a window (15 MB each for 1200x760 on a Retina display).
    // Frees all of them except the visible one and, optionally, the one to paint to. Qt creates them again when needed
    void releaseSpareWindowBuffers(const QWidget *window, bool keepOne);
    // Also free the visible one. The window must be hidden in between
    void beginHidingWindow(const QWidget *window);
    void endHidingWindow(const QWidget *window);
    // The window must exist as long as the application
    void releaseBuffersWhenAppIsHidden(const QWidget *window);

    // Makes the title bar as tall as the toolbar that is placed in it and hides the title
    void setTitleBarHostsToolBar(const QWidget *window, bool value);
    void performTitleBarDoubleClickAction(const QWidget *window);
}
