/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2023  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (c) 2007  Trolltech ASA <info@trolltech.com>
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

#include "lineedit.h"

#include <chrono>

#include <QAction>
#include <QGuiApplication>
#include <QIcon>
#include <QIconEngine>
#include <QKeyEvent>
#include <QMenu>
#include <QPainter>
#include <QPalette>
#include <QTimer>

#include "base/global.h"
#include "uistyle.h"
#include "uithememanager.h"

using namespace std::chrono_literals;

namespace
{
    const std::chrono::milliseconds FILTER_INPUT_DELAY {400};

    // Magnifier with a small arrow, like the one of the native search field that has a menu
    class SearchMenuIconEngine final : public QIconEngine
    {
    public:
        void paint(QPainter *painter, const QRect &rect, const QIcon::Mode mode, const QIcon::State state) override
        {
            const int arrowSize = rect.width() * 6 / 16;
            const int searchSize = rect.width() - arrowSize + 2;
            const int top = rect.top() + ((rect.height() - searchSize) / 2);
            m_searchIcon.paint(painter, {rect.left(), top, searchSize, searchSize}, Qt::AlignCenter, mode, state);
            m_arrowIcon.paint(painter, {(rect.right() + 1 - arrowSize), (rect.center().y() - (arrowSize / 2) + 1), arrowSize, arrowSize}
                , Qt::AlignCenter, mode, state);
        }

        QIconEngine *clone() const override
        {
            return new SearchMenuIconEngine(*this);
        }

    private:
        QIcon m_searchIcon = UIThemeManager::instance()->getIcon(u"edit-find"_s);
        QIcon m_arrowIcon = UIThemeManager::instance()->getIcon(u"go-down"_s);
    };
}

LineEdit::LineEdit(QWidget *parent)
    : QLineEdit(parent)
    , m_delayedTextChangedTimer {new QTimer(this)}
{
    m_searchAction = addAction(UIThemeManager::instance()->getIcon(u"edit-find"_s), QLineEdit::LeadingPosition);

    setClearButtonEnabled(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

#ifdef Q_OS_MACOS
    // The rounded background is drawn in `paintEvent()`
    setFrame(false);
    setAttribute(Qt::WA_MacShowFocusRect, false);
    setTextMargins(0, 5, 2, 5);
    updatePalette();
#endif

    m_delayedTextChangedTimer->setSingleShot(true);
    connect(m_delayedTextChangedTimer, &QTimer::timeout, this, [this]
    {
        emit textUpdated(text());
    });
    connect(this, &QLineEdit::textChanged, this, [this]
    {
        m_delayedTextChangedTimer->start(FILTER_INPUT_DELAY);
    });
}

void LineEdit::setOptionsMenu(QMenu *menu)
{
    m_searchAction->setIcon(QIcon(new SearchMenuIconEngine));
    m_searchAction->setText(tr("Search options"));
    connect(m_searchAction, &QAction::triggered, menu, [this, menu] { menu->popup(mapToGlobal(QPoint(0, (height() + 4)))); });
}

void LineEdit::keyPressEvent(QKeyEvent *event)
{
    if ((event->modifiers() == Qt::NoModifier) && (event->key() == Qt::Key_Escape))
    {
        clear();
    }

    QLineEdit::keyPressEvent(event);
}

#ifdef Q_OS_MACOS
void LineEdit::changeEvent(QEvent *event)
{
    QLineEdit::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        updatePalette();
}

void LineEdit::paintEvent(QPaintEvent *event)
{
    {
        const QPalette palette = QGuiApplication::palette();
        QPainter painter {this};
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setBrush(UIStyle::field(palette));
        painter.setPen(hasFocus() ? QPen(palette.color(QPalette::Accent), 2) : QPen(Qt::NoPen));
        const qreal inset = hasFocus() ? 1 : 0;
        painter.drawRoundedRect(QRectF(rect()).adjusted(inset, inset, -inset, -inset), UIStyle::ROW_RADIUS, UIStyle::ROW_RADIUS);
    }
    QLineEdit::paintEvent(event);
}

void LineEdit::updatePalette()
{
    QPalette pal = palette();
    pal.setBrush(QPalette::Base, Qt::transparent);
    pal.setColor(QPalette::PlaceholderText, UIStyle::secondaryText(QGuiApplication::palette()));
    setPalette(pal);
}
#endif
