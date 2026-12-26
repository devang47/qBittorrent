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

#include "statusbar.h"

#include <QAbstractButton>
#include <QEvent>
#include <QLabel>
#include <QPainter>
#include <QStyle>

#include "base/bittorrent/session.h"
#include "base/bittorrent/sessionstatus.h"
#include "base/preferences.h"
#include "base/utils/misc.h"
#include "speedlimitdialog.h"
#include "uistyle.h"
#include "uithememanager.h"
#include "utils.h"

namespace
{
    const int BAR_HEIGHT = 28;
    const int BUTTON_ICON_SIZE = 13;
    const int BUTTON_PADDING = 6;
}

// Quiet text button: secondary colored icon, followed by text
class StatusBarButton final : public QAbstractButton
{
public:
    StatusBarButton(const QIcon &icon, const bool isTextSecondary, QWidget *parent)
        : QAbstractButton(parent)
        , m_isTextSecondary {isTextSecondary}
    {
        setIcon(icon);
        setIconSize({BUTTON_ICON_SIZE, BUTTON_ICON_SIZE});
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::NoFocus);
        setAttribute(Qt::WA_Hover);
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    }

    // The button is always wide enough for this text, so that its neighbors stay in place when the text changes
    void setWidestText(const QString &text)
    {
        if (text == m_widestText)
            return;

        m_widestText = text;
        updateGeometry();
    }

    QSize sizeHint() const override
    {
        const QFontMetrics metrics = fontMetrics();
        const int textWidth = std::max(metrics.horizontalAdvance(text()), metrics.horizontalAdvance(m_widestText));
        return {(iconSize().width() + ((textWidth > 0) ? (textWidth + SPACING) : 0) + (2 * BUTTON_PADDING)), (BAR_HEIGHT - 6)};
    }

private:
    void paintEvent([[maybe_unused]] QPaintEvent *event) override
    {
        QPainter painter {this};
        if (underMouse())
            UIStyle::paintRowBackground(&painter, rect(), QStyle::State_MouseOver, palette());

        const QColor iconColor = isChecked() ? palette().color(QPalette::Accent) : UIStyle::secondaryText(palette());
        const int iconWidth = iconSize().width();
        painter.drawPixmap(BUTTON_PADDING, ((height() - iconWidth) / 2), UIStyle::tintedIcon(icon(), iconWidth, iconColor, devicePixelRatio()));

        painter.setPen(m_isTextSecondary ? UIStyle::secondaryText(palette()) : palette().color(QPalette::Text));
        painter.drawText(rect().adjusted((BUTTON_PADDING + iconWidth + SPACING), 0, 0, 0), (Qt::AlignLeft | Qt::AlignVCenter), text());
    }

    static constexpr int SPACING = 4;

    bool m_isTextSecondary = false;
    QString m_widestText;
};

StatusBar::StatusBar(QWidget *parent)
    : QStatusBar(parent)
{
#ifdef Q_OS_MACOS
    setSizeGripEnabled(false);
    setFixedHeight(BAR_HEIGHT);
    setContentsMargins(6, 0, 4, 0);
#else
    setStyleSheet(u"QWidget { margin: 0; } QStatusBar::item { border-width: 0; }"_s);
#endif
    setFont(UIStyle::smallFont(font()));

    const auto *session = BitTorrent::Session::instance();
    connect(session, &BitTorrent::Session::speedLimitModeChanged, this, &StatusBar::updateAltSpeedsBtn);

    const UIThemeManager *themeManager = UIThemeManager::instance();

    m_dlSpeedLbl = new StatusBarButton(themeManager->getIcon(u"downloading"_s, u"downloading_small"_s), false, this);
    connect(m_dlSpeedLbl, &QAbstractButton::clicked, this, &StatusBar::capSpeed);

    m_upSpeedLbl = new StatusBarButton(themeManager->getIcon(u"upload"_s, u"seeding"_s), false, this);
    connect(m_upSpeedLbl, &QAbstractButton::clicked, this, &StatusBar::capSpeed);

    m_DHTLbl = new QLabel(this);
    m_freeDiskSpaceLbl = new QLabel(tr("Free space: N/A"), this);
    m_lastExternalIPsLbl = new QLabel(tr("External IP: N/A"), this);

    m_connecStatusLblIcon = new StatusBarButton(themeManager->getIcon(u"firewalled"_s), true, this);
    connect(m_connecStatusLblIcon, &QAbstractButton::clicked, this, &StatusBar::connectionButtonClicked);

    m_altSpeedsBtn = new StatusBarButton(themeManager->getIcon(u"slow_off"_s), true, this);
    m_altSpeedsBtn->setIconSize({16, 16});
    m_altSpeedsBtn->setCheckable(true);
    m_altSpeedsBtn->setAccessibleName(tr("Alternative speed limits"));
    connect(m_altSpeedsBtn, &QAbstractButton::clicked, this, &StatusBar::alternativeSpeedsButtonClicked);

    addWidget(m_dlSpeedLbl);
    addWidget(m_upSpeedLbl);
    addWidget(m_DHTLbl);
    addPermanentWidget(m_freeDiskSpaceLbl);
    addPermanentWidget(m_lastExternalIPsLbl);
    addPermanentWidget(m_connecStatusLblIcon);
    addPermanentWidget(m_altSpeedsBtn);

    updateLabelsPalette();
    updateExternalAddressesVisibility();

    updateAltSpeedsBtn(session->isAltGlobalSpeedLimitEnabled());
    connect(session, &BitTorrent::Session::statsUpdated, this, &StatusBar::refresh);

    updateFreeDiskSpaceVisibility();
    updateFreeDiskSpaceLabel(session->freeDiskSpace());
    connect(session, &BitTorrent::Session::freeDiskSpaceChecked, this, &StatusBar::updateFreeDiskSpaceLabel);

    connect(Preferences::instance(), &Preferences::changed, this, &StatusBar::optionsSaved);
}

void StatusBar::changeEvent(QEvent *event)
{
    QStatusBar::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        updateLabelsPalette();
}

#ifdef Q_OS_MACOS
void StatusBar::paintEvent(QPaintEvent *event)
{
    // The regular panel has a darker line
    if (!currentMessage().isEmpty())
        QStatusBar::paintEvent(event);

    QPainter painter {this};
    painter.fillRect(0, 0, width(), 1, UIStyle::separator(palette()));
}
#endif

void StatusBar::updateLabelsPalette()
{
    QPalette labelPalette;
    labelPalette.setColor(QPalette::WindowText, UIStyle::secondaryText(palette()));
    for (QLabel *label : {m_DHTLbl, m_freeDiskSpaceLbl, m_lastExternalIPsLbl})
    {
        if (label) // it can be called before the labels are created
            label->setPalette(labelPalette);
    }
}

void StatusBar::showRestartRequired()
{
    // Restart required notification
    const QString restartText = tr("qBittorrent needs to be restarted!");

    const QPixmap pixmap = style()->standardIcon(QStyle::SP_MessageBoxWarning).pixmap(Utils::Gui::smallIconSize());
    auto *restartIconLbl = new QLabel(this);
    restartIconLbl->setPixmap(pixmap);
    restartIconLbl->setToolTip(restartText);
    insertWidget(0, restartIconLbl);

    auto *restartLbl = new QLabel(this);
    restartLbl->setText(restartText);
    insertWidget(1, restartLbl);
}

void StatusBar::updateConnectionStatus()
{
    QString iconId;
    QString text;
    QString details;
    if (!BitTorrent::Session::instance()->isListening())
    {
        iconId = u"disconnected"_s;
        text = tr("Offline");
        details = tr("Offline. This usually means that qBittorrent failed to listen on the selected port for incoming connections.");
    }
    else if (BitTorrent::Session::instance()->status().hasIncomingConnections)
    {
        iconId = u"connected"_s;
        text = tr("Connected");
        details = tr("Online");
    }
    else
    {
        iconId = u"firewalled"_s;
        text = tr("No direct connections");
        details = u"<i>%1</i>"_s.arg(tr("No direct connections. This may indicate network configuration problems."));
    }

    // Setting the same icon would repaint the status bar at every refresh
    if (const QIcon icon = UIThemeManager::instance()->getIcon(iconId); icon.cacheKey() != m_connecStatusLblIcon->icon().cacheKey())
        m_connecStatusLblIcon->setIcon(icon);
    m_connecStatusLblIcon->setText(text);
    m_connecStatusLblIcon->setToolTip(u"<b>%1</b><br>%2"_s.arg(tr("Connection Status:"), details));
}

void StatusBar::updateDHTNodesNumber()
{
    const bool isDHTEnabled = BitTorrent::Session::instance()->isDHTEnabled();
    m_DHTLbl->setVisible(isDHTEnabled);
    if (isDHTEnabled)
        m_DHTLbl->setText(tr("DHT: %1 nodes").arg(BitTorrent::Session::instance()->status().dhtNodes));
}

void StatusBar::updateFreeDiskSpaceLabel(const qint64 value)
{
    m_freeDiskSpaceLbl->setText(tr("Free space: ") + Utils::Misc::friendlyUnit(value));
}

void StatusBar::updateFreeDiskSpaceVisibility()
{
    m_freeDiskSpaceLbl->setVisible(Preferences::instance()->isStatusbarFreeDiskSpaceDisplayed());
}

void StatusBar::updateExternalAddressesLabel()
{
    const QString lastExternalIPv4Address = BitTorrent::Session::instance()->lastExternalIPv4Address();
    const QString lastExternalIPv6Address = BitTorrent::Session::instance()->lastExternalIPv6Address();
    QString addressText = tr("External IP: N/A");

    const bool hasIPv4Address = !lastExternalIPv4Address.isEmpty();
    const bool hasIPv6Address = !lastExternalIPv6Address.isEmpty();

    if (hasIPv4Address && hasIPv6Address)
        addressText = tr("External IPs: %1, %2").arg(lastExternalIPv4Address, lastExternalIPv6Address);
    else if (hasIPv4Address || hasIPv6Address)
        addressText = tr("External IP: %1%2").arg(lastExternalIPv4Address, lastExternalIPv6Address);

    m_lastExternalIPsLbl->setText(addressText);
}

void StatusBar::updateExternalAddressesVisibility()
{
    m_lastExternalIPsLbl->setVisible(Preferences::instance()->isStatusbarExternalIPDisplayed());
}

void StatusBar::updateSpeedLabels()
{
    const auto updateLabel = [](StatusBarButton *label, const QString &description, const qint64 speed, const int limit, const qint64 total)
    {
        const QString speedText = Utils::Misc::friendlyUnit(speed, true);
        const QString limitText = (limit > 0) ? (u" [" + Utils::Misc::friendlyUnit(limit, true) + u']') : QString();
        label->setWidestText(Utils::Misc::friendlyUnit((1023 * 1024 * 1024), true) + limitText);
        label->setText(speedText + limitText);
        label->setToolTip(u"%1: %2 (%3)"_s.arg(description, (speedText + limitText), Utils::Misc::friendlyUnit(total)));
    };

    const auto *session = BitTorrent::Session::instance();
    const BitTorrent::SessionStatus &sessionStatus = session->status();
    updateLabel(m_dlSpeedLbl, tr("Download speed"), sessionStatus.payloadDownloadRate, session->downloadSpeedLimit(), sessionStatus.totalPayloadDownload);
    updateLabel(m_upSpeedLbl, tr("Upload speed"), sessionStatus.payloadUploadRate, session->uploadSpeedLimit(), sessionStatus.totalPayloadUpload);
}

void StatusBar::refresh()
{
    updateConnectionStatus();
    updateDHTNodesNumber();
    updateExternalAddressesLabel();
    updateSpeedLabels();
}

void StatusBar::updateAltSpeedsBtn(const bool alternative)
{
    if (alternative)
    {
        m_altSpeedsBtn->setIcon(UIThemeManager::instance()->getIcon(u"slow"_s));
        m_altSpeedsBtn->setToolTip(tr("Click to switch to regular speed limits"));
    }
    else
    {
        m_altSpeedsBtn->setIcon(UIThemeManager::instance()->getIcon(u"slow_off"_s));
        m_altSpeedsBtn->setToolTip(tr("Click to switch to alternative speed limits"));
    }
    m_altSpeedsBtn->setChecked(alternative);
    refresh();
}

void StatusBar::capSpeed()
{
    auto *dialog = new SpeedLimitDialog {parentWidget()};
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->open();
}

void StatusBar::optionsSaved()
{
    updateFreeDiskSpaceVisibility();
    updateExternalAddressesVisibility();
}
