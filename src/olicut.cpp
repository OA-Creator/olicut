/*
 * Copyright (c) 2026 OA-Creator (OliCut)
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "olicut.h"

#include "Logger.h"
#include "settings.h"

#include <QApplication>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QIcon>
#include <QPalette>
#include <QStyleFactory>
#include <QUrl>

namespace {

struct ProfileDef
{
    const char *file;
    const char *title;
    int width;
    int height;
    int fps;
};

// Hochkant 9:16 – Shorts, TikTok, Instagram Reels
const ProfileDef kProfiles[] = {
    {"olicut_shorts_1080_12", "Shorts 1080×1920 12 fps", 1080, 1920, 12},
    {"olicut_shorts_1080_24", "Shorts 1080×1920 24 fps", 1080, 1920, 24},
    {"olicut_shorts_1080_25", "Shorts 1080×1920 25 fps", 1080, 1920, 25},
    {"olicut_shorts_1080_30", "Shorts 1080×1920 30 fps", 1080, 1920, 30},
    {"olicut_shorts_1080_50", "Shorts 1080×1920 50 fps", 1080, 1920, 50},
    {"olicut_shorts_1080_60", "Shorts 1080×1920 60 fps", 1080, 1920, 60},
    {"olicut_shorts_2160_30", "Shorts 4K 2160×3840 30 fps", 2160, 3840, 30},
    {"olicut_shorts_2160_60", "Shorts 4K 2160×3840 60 fps", 2160, 3840, 60},
};

QString profilesDir()
{
    QDir dir(Settings.appDataLocation());
    dir.mkpath(QStringLiteral("olicut-profiles"));
    dir.cd(QStringLiteral("olicut-profiles"));
    return dir.absolutePath();
}

void writeIfChanged(const QString &path, const QByteArray &content)
{
    QFile f(path);
    if (f.open(QIODevice::ReadOnly)) {
        if (f.readAll() == content)
            return;
        f.close();
    }
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(content);
    else
        LOG_WARNING() << "OliCut: cannot write" << path;
}

void installProfiles()
{
    const QString dir = profilesDir();
    for (const auto &p : kProfiles) {
        QByteArray s;
        s += "description=" + QByteArray(p.title) + "\n";
        s += "frame_rate_num=" + QByteArray::number(p.fps) + "\n";
        s += "frame_rate_den=1\n";
        s += "width=" + QByteArray::number(p.width) + "\n";
        s += "height=" + QByteArray::number(p.height) + "\n";
        s += "progressive=1\n";
        s += "sample_aspect_num=1\n";
        s += "sample_aspect_den=1\n";
        s += "display_aspect_num=9\n";
        s += "display_aspect_den=16\n";
        s += "colorspace=709\n";
        writeIfChanged(QDir(dir).filePath(QString::fromLatin1(p.file)), s);
    }
}

void installPresets()
{
    QDir dir(Settings.appDataLocation());
    dir.mkpath(QStringLiteral("presets/encode"));
    if (!dir.cd(QStringLiteral("presets/encode")))
        return;

    // Kategorie „Shorts“ (alles vor der ')' wird in der Export-Liste zum Ordner)
    struct PresetDef
    {
        const char *name;
        const char *props;
    };
    const PresetDef presets[] = {
        {"Shorts)1 Beste Qualität (Prozessor)",
         "f=mp4\n"
         "movflags=+faststart\n"
         "vcodec=libx264\n"
         "crf=16\n"
         "preset=slow\n"
         "bf=2\n"
         "pix_fmt=yuv420p\n"
         "acodec=aac\n"
         "ab=320k\n"
         "ar=48000\n"
         "channels=2\n"
         "meta.preset.extension=mp4\n"},
        {"Shorts)2 Schnell (AMD Grafikkarte)",
         "f=mp4\n"
         "movflags=+faststart\n"
         "vcodec=h264_amf\n"
         "vq=16\n"
         "quality=quality\n"
         "pix_fmt=yuv420p\n"
         "acodec=aac\n"
         "ab=320k\n"
         "ar=48000\n"
         "channels=2\n"
         "meta.preset.extension=mp4\n"},
        {"Shorts)3 HEVC klein (AMD Grafikkarte)",
         "f=mp4\n"
         "movflags=+faststart\n"
         "vcodec=hevc_amf\n"
         "vq=20\n"
         "quality=quality\n"
         "vtag=hvc1\n"
         "pix_fmt=yuv420p\n"
         "acodec=aac\n"
         "ab=320k\n"
         "ar=48000\n"
         "channels=2\n"
         "meta.preset.extension=mp4\n"},
    };
    for (const auto &p : presets) {
        const QString display = QString::fromUtf8(p.name);
        const QString file = QString::fromLatin1(QUrl::toPercentEncoding(display));
        writeIfChanged(dir.filePath(file), QByteArray(p.props));
    }
}

} // namespace

namespace OliCut {

void installDefaults()
{
    installProfiles();
    installPresets();
}

QList<QPair<QString, QString>> shortsProfiles()
{
    QList<QPair<QString, QString>> list;
    const QString dir = profilesDir();
    for (const auto &p : kProfiles)
        list << qMakePair(QString::fromUtf8(p.title),
                          QDir(dir).filePath(QString::fromLatin1(p.file)));
    return list;
}

void applyTheme()
{
    QApplication::setStyle(QStringLiteral("Fusion"));
    const QColor green(kGreen);
    QPalette pal;
    pal.setColor(QPalette::Window, QColor("#1b2230"));
    pal.setColor(QPalette::WindowText, QColor("#e8edf2"));
    pal.setColor(QPalette::Base, QColor("#121822"));
    pal.setColor(QPalette::AlternateBase, QColor("#18202c"));
    pal.setColor(QPalette::Button, QColor("#242d3d"));
    pal.setColor(QPalette::ButtonText, QColor("#e8edf2"));
    pal.setColor(QPalette::Text, QColor("#e8edf2"));
    pal.setColor(QPalette::BrightText, QColor("#ff5555"));
    pal.setColor(QPalette::Highlight, green);
    pal.setColor(QPalette::HighlightedText, QColor("#06210c"));
    pal.setColor(QPalette::ToolTipBase, QColor("#242d3d"));
    pal.setColor(QPalette::ToolTipText, QColor("#e8edf2"));
    pal.setColor(QPalette::Link, green);
    pal.setColor(QPalette::LinkVisited, green.darker(130));
    pal.setColor(QPalette::PlaceholderText, QColor("#8a96a8"));
    pal.setColor(QPalette::Light, QColor("#2e3a4e"));
    pal.setColor(QPalette::Midlight, QColor("#28324a"));
    pal.setColor(QPalette::Mid, QColor("#161c27"));
    pal.setColor(QPalette::Dark, QColor("#0e131b"));
    pal.setColor(QPalette::Shadow, QColor("#05070a"));
    pal.setColor(QPalette::Disabled, QPalette::Text, QColor("#5d6878"));
    pal.setColor(QPalette::Disabled, QPalette::WindowText, QColor("#5d6878"));
    pal.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#5d6878"));
    pal.setColor(QPalette::Disabled, QPalette::Base, QColor("#161c27"));
    pal.setColor(QPalette::Disabled, QPalette::Light, Qt::transparent);
    QApplication::setPalette(pal);
    qApp->setStyleSheet(QStringLiteral(
        "QTabBar::tab { background: #121822; color: #9aa6b8; padding: 4px 8px;"
        " border: 1px solid #0e131b; }"
        "QTabBar::tab:top { border-bottom: none;"
        " border-top-left-radius: 4px; border-top-right-radius: 4px; }"
        "QTabBar::tab:bottom { border-top: none;"
        " border-bottom-left-radius: 4px; border-bottom-right-radius: 4px; }"
        "QTabBar::tab:selected { background: #1b2230; color: #e8edf2; }"
        "QTabBar::tab:top:selected { background: #242d3d; border-top: 2px solid #39D353; }"
        "QTabBar::tab:bottom:selected { border-bottom: 2px solid #39D353; }"
        "QTabBar::tab:hover:!selected { background: #1f2735; }"
        "QTabBar::tab:top:!selected { margin-top: 2px; }"
        "QTabBar::tab:bottom:!selected { margin-bottom: 2px; }"
        "QToolTip { border: 1px solid #39D353; }"));
    QIcon::setThemeName(QStringLiteral("dark"));
    ::qputenv("QT_QUICK_CONTROLS_CONF", ":/resources/qtquickcontrols2-olicut.conf");
}

} // namespace OliCut
