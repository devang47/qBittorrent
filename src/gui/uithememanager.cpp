/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2023-2026  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2019, 2021  Prince Gupta <jagannatharjun11@gmail.com>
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301,
 * USA.
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If
 * you modify file(s), you may extend this exception to your version of the
 * file(s), but you are not obligated to do so. If you do not wish to do so,
 * delete this exception statement from your version.
 */

#include "uithememanager.h"

#include <QApplication>
#include <QPalette>
#include <QPixmapCache>
#include <QResource>
#include <QStyle>
#include <QStyleHints>

#include "base/logger.h"
#include "base/path.h"
#include "base/profile.h"
#include "base/preferences.h"
#include "uithemecommon.h"

#ifdef Q_OS_WIN
#include "base/utils/reg.h"
#endif

using namespace Qt::Literals::StringLiterals;

namespace
{
#ifdef Q_OS_MACOS
    // Icons that have no entry here (e.g. the application logo) use the bundled SVG files
    QString sfSymbolName(const QString &iconId)
    {
        static const QHash<QString, QString> symbols
        {
            {u"application-exit"_s, u"power"_s},
            {u"application-rss"_s, u"dot.radiowaves.up.forward"_s},
            {u"application-url"_s, u"globe"_s},
            {u"browser-cookies"_s, u"network.badge.shield.half.filled"_s},
            {u"chart-line"_s, u"chart.xyaxis.line"_s},
            {u"checked-completed"_s, u"checkmark"_s},
            {u"configure"_s, u"gearshape"_s},
            {u"connected"_s, u"network"_s},
            {u"dialog-warning"_s, u"exclamationmark.triangle"_s},
            {u"directory"_s, u"folder"_s},
            {u"disconnected"_s, u"network.slash"_s},
            {u"download"_s, u"arrow.down"_s},
            {u"downloading"_s, u"arrow.down"_s},
            {u"edit-clear"_s, u"xmark.circle"_s},
            {u"edit-copy"_s, u"doc.on.doc"_s},
            {u"edit-find"_s, u"magnifyingglass"_s},
            {u"edit-rename"_s, u"pencil"_s},
            {u"error"_s, u"exclamationmark.circle"_s},
            {u"fileicon"_s, u"doc"_s},
            {u"filter-active"_s, u"bolt"_s},
            {u"filter-all"_s, u"list.bullet"_s},
            {u"filter-inactive"_s, u"moon"_s},
            {u"filter-stalled"_s, u"clock"_s},
            {u"firewalled"_s, u"flame"_s},
            {u"folder-documents"_s, u"folder"_s},
            {u"folder-new"_s, u"folder.badge.plus"_s},
            {u"folder-remote"_s, u"externaldrive.connected.to.line.below"_s},
            {u"force-recheck"_s, u"checkmark.arrow.trianglehead.counterclockwise"_s},
            {u"go-bottom"_s, u"arrow.down.to.line"_s},
            {u"go-down"_s, u"chevron.down"_s},
            {u"go-top"_s, u"arrow.up.to.line"_s},
            {u"go-up"_s, u"chevron.up"_s},
            {u"hash"_s, u"number"_s},
            {u"help-about"_s, u"info.circle"_s},
            {u"help-contents"_s, u"questionmark.circle"_s},
            {u"insert-link"_s, u"link"_s},
            {u"ip-blocked"_s, u"nosign"_s},
            {u"list-add"_s, u"plus"_s},
            {u"list-remove"_s, u"trash"_s},
            {u"loading"_s, u"hourglass"_s},
            {u"mail-inbox"_s, u"tray"_s},
            {u"name"_s, u"textformat"_s},
            {u"network-connect"_s, u"network"_s},
            {u"network-server"_s, u"server.rack"_s},
            {u"object-locked"_s, u"lock"_s},
            {u"pause-session"_s, u"pause.circle"_s},
            {u"paused"_s, u"pause"_s},
            {u"peers"_s, u"person.2"_s},
            {u"peers-add"_s, u"person.badge.plus"_s},
            {u"peers-remove"_s, u"person.badge.minus"_s},
            {u"plugins"_s, u"puzzlepiece.extension"_s},
            {u"preferences-advanced"_s, u"wrench.and.screwdriver"_s},
            {u"preferences-bittorrent"_s, u"arrow.up.arrow.down"_s},
            {u"preferences-desktop"_s, u"macwindow"_s},
            {u"preferences-webui"_s, u"globe"_s},
            {u"queued"_s, u"ellipsis"_s},
            {u"ratio"_s, u"chart.pie"_s},
            {u"reannounce"_s, u"megaphone"_s},
            {u"rss_read_article"_s, u"envelope.open"_s},
            {u"rss_unread_article"_s, u"envelope.badge"_s},
            {u"security-high"_s, u"lock.shield"_s},
            {u"security-low"_s, u"lock.open"_s},
            {u"set-location"_s, u"folder.badge.gearshape"_s},
            {u"slow"_s, u"tortoise.fill"_s},
            {u"slow_off"_s, u"tortoise"_s},
            {u"speedometer"_s, u"speedometer"_s},
            {u"stalledDL"_s, u"clock"_s},
            {u"stalledUP"_s, u"arrow.up"_s},
            {u"stopped"_s, u"pause"_s},
            {u"system-log-out"_s, u"rectangle.portrait.and.arrow.right"_s},
            {u"tags"_s, u"tag"_s},
            {u"task-complete"_s, u"checkmark.circle"_s},
            {u"task-reject"_s, u"xmark.circle"_s},
            {u"torrent-creator"_s, u"doc.badge.plus"_s},
            {u"torrent-magnet"_s, u"link"_s},
            {u"torrent-start"_s, u"play"_s},
            {u"torrent-start-forced"_s, u"forward"_s},
            {u"torrent-stop"_s, u"pause"_s},
            {u"tracker-error"_s, u"exclamationmark.octagon"_s},
            {u"tracker-warning"_s, u"exclamationmark.triangle"_s},
            {u"trackerless"_s, u"questionmark.circle"_s},
            {u"trackers"_s, u"antenna.radiowaves.left.and.right"_s},
            {u"upload"_s, u"arrow.up"_s},
            {u"view-categories"_s, u"square.grid.2x2"_s},
            {u"view-preview"_s, u"eye"_s},
            {u"view-refresh"_s, u"arrow.clockwise"_s},
            {u"view-statistics"_s, u"chart.bar"_s}
        };

        return symbols.value(iconId);
    }
#endif

    Path resolveThemePath(const Path &themePath)
    {
        return (themePath.isAbsolute() ? themePath : (Profile::instance()->location(SpecialFolder::Config) / themePath));
    }
}

UIThemeManager *UIThemeManager::m_instance = nullptr;

void UIThemeManager::freeInstance()
{
    delete m_instance;
    m_instance = nullptr;
}

void UIThemeManager::initInstance()
{
    if (!m_instance)
        m_instance = new UIThemeManager;
}

UIThemeManager::UIThemeManager()
    : m_useCustomTheme {Preferences::instance()->useCustomUITheme()}
#ifdef QBT_HAS_COLORSCHEME_OPTION
    , m_colorSchemeSetting {u"Appearance/ColorScheme"_s}
#endif
    , m_trayIconStyleSetting {u"Appearance/TrayIconStyle"_s}
#if (defined(Q_OS_UNIX) && !defined(Q_OS_MACOS))
    , m_useSystemIcons {Preferences::instance()->useSystemIcons()}
#endif
{
#ifdef Q_OS_WIN
    updateSystemColorMode();
#endif

    if (const QString styleName = Preferences::instance()->getStyle(); styleName.compare(u"system", Qt::CaseInsensitive) != 0)
    {
        if (!QApplication::setStyle(styleName))
            LogMsg(tr("Set app style failed. Unknown style: \"%1\"").arg(styleName), Log::WARNING);
    }

#ifdef QBT_HAS_COLORSCHEME_OPTION
    applyColorScheme();
#endif

    // Queued because the application palette is updated right after the signal is emitted
    // and `themeChanged()` receivers use its colors
    connect(QApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, &UIThemeManager::onColorSchemeChanged, Qt::QueuedConnection);

    if (m_useCustomTheme)
    {
        const Path themePath = resolveThemePath(Preferences::instance()->customUIThemePath());

        if (themePath.hasExtension(u".qbtheme"_s))
        {
            if (QResource::registerResource(themePath.data(), u"/uitheme"_s))
                m_themeSource = std::make_unique<QRCThemeSource>();
            else
                LogMsg(tr("Failed to load UI theme from file: \"%1\"").arg(themePath.toString()), Log::WARNING);
        }
        else if (themePath.filename() == CONFIG_FILE_NAME)
        {
            m_themeSource = std::make_unique<FolderThemeSource>(themePath.parentPath());
        }
    }

    if (!m_themeSource)
        m_themeSource = std::make_unique<DefaultThemeSource>();

    if (m_useCustomTheme)
    {
        applyPalette();
        applyStyleSheet();
    }
}

UIThemeManager *UIThemeManager::instance()
{
    return m_instance;
}

#ifdef QBT_HAS_COLORSCHEME_OPTION
ColorScheme UIThemeManager::colorScheme() const
{
    return m_colorSchemeSetting.get(ColorScheme::System);
}

void UIThemeManager::setColorScheme(const ColorScheme value)
{
    if (value == colorScheme())
        return;

    m_colorSchemeSetting = value;
}

void UIThemeManager::applyColorScheme() const
{
    switch (colorScheme())
    {
    case ColorScheme::System:
    default:
        qApp->styleHints()->unsetColorScheme();
        break;
    case ColorScheme::Light:
        qApp->styleHints()->setColorScheme(Qt::ColorScheme::Light);
        break;
    case ColorScheme::Dark:
        qApp->styleHints()->setColorScheme(Qt::ColorScheme::Dark);
        break;
    }
}
#endif

TrayIconStyle UIThemeManager::trayIconStyle() const
{
    return m_trayIconStyleSetting.get(TrayIconStyle::Normal);
}

void UIThemeManager::setTrayIconStyle(const TrayIconStyle value)
{
    if (value == trayIconStyle())
        return;

    m_trayIconStyleSetting = value;
}

bool UIThemeManager::isDarkTheme() const
{
#ifdef Q_OS_MACOS
    // The palette is still the old one when `QStyleHints::colorSchemeChanged` is emitted
    if (!m_useCustomTheme)
        return (qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark);
#endif

    const QPalette palette = qApp->palette();
    const QColor &color = palette.color(QPalette::Active, QPalette::Base);
    return (color.lightness() < 127);
}

void UIThemeManager::applyStyleSheet() const
{
    qApp->setStyleSheet(QString::fromUtf8(m_themeSource->readStyleSheet()));
}

void UIThemeManager::onColorSchemeChanged()
{
    emit themeChanged();

    // workaround to refresh styled controls once color scheme is changed
    QApplication::setStyle(QApplication::style()->name());
}

QIcon UIThemeManager::getIcon(const QString &iconId, [[maybe_unused]] const QString &fallback, const ColorMode colorMode) const
{
    auto &icons = (colorMode == ColorMode::Dark) ? m_darkModeIcons : m_icons;

    const auto iter = icons.find(iconId);
    if (iter != icons.end())
        return *iter;

#if (defined(Q_OS_UNIX) && !defined(Q_OS_MACOS))
    // Don't cache system icons because users might change them at run time
    if (m_useSystemIcons)
    {
        auto icon = QIcon::fromTheme(iconId);
        if (icon.isNull() || icon.availableSizes().isEmpty())
            icon = QIcon::fromTheme(fallback, QIcon(m_themeSource->getIconPath(iconId, colorMode).data()));
        return icon;
    }
#endif

    const QString iconPath = m_themeSource->getIconPath(iconId, colorMode).data();
    QIcon icon;
#ifdef Q_OS_MACOS
    // Symbols replace the bundled icons only, users can still provide their own ones
    if (const QString symbolName = sfSymbolName(iconId); !m_useCustomTheme && iconPath.startsWith(u":/") && !symbolName.isEmpty())
        icon = QIcon::fromTheme(symbolName);
    // The symbol may be unavailable on older macOS versions
    if (icon.isNull())
#endif
        icon = QIcon(iconPath);
    icons[iconId] = icon;
    return icon;
}

QIcon UIThemeManager::getIcon(const QString &iconId, const QString &fallback) const
{
    const auto colorMode = isDarkTheme() ? ColorMode::Dark : ColorMode::Light;
    return getIcon(iconId, fallback, colorMode);
}

QIcon UIThemeManager::getSystrayIcon() const
{
#ifdef Q_OS_WIN
    const auto colorMode = m_systemColorMode;
#else
    const auto colorMode = (qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark)
            ? ColorMode::Dark : ColorMode::Light;
#endif
    const QString fallback = (colorMode == ColorMode::Light)
            ? u"qbittorrent-tray-light"_s : u"qbittorrent-tray-dark"_s;

    switch (trayIconStyle())
    {
    case TrayIconStyle::Normal:
        return getIcon(u"qbittorrent-tray"_s, {}, colorMode);

    case TrayIconStyle::Monochrome:
        return getIcon(u"qbittorrent-tray-mono"_s, fallback, colorMode);
    }

    Q_UNREACHABLE_RETURN({});
}

QIcon UIThemeManager::getFlagIcon(const QString &countryIsoCode) const
{
    if (countryIsoCode.isEmpty())
        return {};

    const QString key = countryIsoCode.toLower();
    const auto iter = m_flags.constFind(key);
    if (iter != m_flags.cend())
        return *iter;

    const QIcon icon {u":/icons/flags/" + key + u".svg"};
    m_flags[key] = icon;
    return icon;
}

QPixmap UIThemeManager::getScaledPixmap(const QString &iconId, const int height) const
{
    // (workaround) svg images require the use of `QIcon()` to load and scale losslessly,
    // otherwise other image classes will convert it to pixmap first and follow-up scaling will become lossy.

    Q_ASSERT(height > 0);

    // Symbols follow the text color
    const QString cacheKey = iconId + u'@' + QString::number(height) + (isDarkTheme() ? u"@dark" : u"@light");

    QPixmap pixmap;
    if (!QPixmapCache::find(cacheKey, &pixmap))
    {
        pixmap = getIcon(iconId).pixmap(height);
        QPixmapCache::insert(cacheKey, pixmap);
    }

    return pixmap;
}

QColor UIThemeManager::getColor(const QString &id) const
{
    const QColor color = m_themeSource->getColor(id, (isDarkTheme() ? ColorMode::Dark : ColorMode::Light));
    return color;
}

#ifdef Q_OS_WIN
void UIThemeManager::updateSystemColorMode()
{
    const HKEY hkRoot = HKEY_CURRENT_USER;
    const REGSAM samDesired = KEY_READ;

    HKEY hkPersonalize = nullptr;
    const LSTATUS status = ::RegOpenKeyExW(hkRoot, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0, samDesired, &hkPersonalize);
    if (status != ERROR_SUCCESS)
        return;

    [[maybe_unused]] const auto hkPersonalizeGuard = qScopeGuard([&hkPersonalize] { ::RegCloseKey(hkPersonalize); });

    const ulong val = Utils::Reg::getULongValue(hkPersonalize, u"SystemUsesLightTheme"_s);
    const auto systemUsesLightTheme = static_cast<bool>(val);
    const auto systemColorMode = systemUsesLightTheme ? ColorMode::Light : ColorMode::Dark;
    if (systemColorMode != m_systemColorMode)
    {
        m_systemColorMode = systemColorMode;
        onColorSchemeChanged();
    }
}
#endif

void UIThemeManager::applyPalette() const
{
    struct ColorDescriptor
    {
        QString id;
        QPalette::ColorRole colorRole;
        QPalette::ColorGroup colorGroup;
    };

    const ColorDescriptor paletteColorDescriptors[] =
    {
        {u"Palette.Window"_s, QPalette::Window, QPalette::Normal},
        {u"Palette.WindowText"_s, QPalette::WindowText, QPalette::Normal},
        {u"Palette.Base"_s, QPalette::Base, QPalette::Normal},
        {u"Palette.AlternateBase"_s, QPalette::AlternateBase, QPalette::Normal},
        {u"Palette.Text"_s, QPalette::Text, QPalette::Normal},
        {u"Palette.ToolTipBase"_s, QPalette::ToolTipBase, QPalette::All},
        {u"Palette.ToolTipText"_s, QPalette::ToolTipText, QPalette::All},
        {u"Palette.BrightText"_s, QPalette::BrightText, QPalette::Normal},
        {u"Palette.Highlight"_s, QPalette::Highlight, QPalette::Normal},
        {u"Palette.HighlightedText"_s, QPalette::HighlightedText, QPalette::Normal},
        {u"Palette.Button"_s, QPalette::Button, QPalette::Normal},
        {u"Palette.ButtonText"_s, QPalette::ButtonText, QPalette::Normal},
        {u"Palette.Link"_s, QPalette::Link, QPalette::Normal},
        {u"Palette.LinkVisited"_s, QPalette::LinkVisited, QPalette::Normal},
        {u"Palette.Light"_s, QPalette::Light, QPalette::Normal},
        {u"Palette.Midlight"_s, QPalette::Midlight, QPalette::Normal},
        {u"Palette.Mid"_s, QPalette::Mid, QPalette::Normal},
        {u"Palette.Dark"_s, QPalette::Dark, QPalette::Normal},
        {u"Palette.Shadow"_s, QPalette::Shadow, QPalette::Normal},
        {u"Palette.WindowTextDisabled"_s, QPalette::WindowText, QPalette::Disabled},
        {u"Palette.TextDisabled"_s, QPalette::Text, QPalette::Disabled},
        {u"Palette.ToolTipTextDisabled"_s, QPalette::ToolTipText, QPalette::Disabled},
        {u"Palette.BrightTextDisabled"_s, QPalette::BrightText, QPalette::Disabled},
        {u"Palette.HighlightedTextDisabled"_s, QPalette::HighlightedText, QPalette::Disabled},
        {u"Palette.ButtonTextDisabled"_s, QPalette::ButtonText, QPalette::Disabled}
    };

    QPalette palette = qApp->palette();
    for (const ColorDescriptor &colorDescriptor : paletteColorDescriptors)
    {
        // For backward compatibility, the palette color overrides are read from the section of the "light mode" colors
        const QColor newColor = m_themeSource->getColor(colorDescriptor.id, ColorMode::Light);
        if (newColor.isValid())
            palette.setColor(colorDescriptor.colorGroup, colorDescriptor.colorRole, newColor);
    }

    qApp->setPalette(palette);
}
