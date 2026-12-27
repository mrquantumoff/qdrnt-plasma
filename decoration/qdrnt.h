/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include "qdrntsettings.h"

#include <QList>
#include <QSharedPointer>

namespace Qdrnt
{
//* convenience typedefs
using InternalSettingsPtr = QSharedPointer<InternalSettings>;
using InternalSettingsList = QList<InternalSettingsPtr>;
using InternalSettingsListIterator = QListIterator<InternalSettingsPtr>;

//* metrics
namespace Metrics
{
// qdrnt: not settings()->smallSpacing(), which grows with the title's font: the corners
// have to stay those of the KWin effects that blur and outline the window (22 px)
static constexpr int SmallSpacing = 2;

//* corner radius, in units of small spacing
// Keep this value in sync with Bias_Default in
// kstyle/qdrntmetrics.h
static constexpr qreal Frame_FrameRadius = 2.5;
// qdrnt: rounder window corners (x smallSpacing), without widening the borders
static constexpr qreal Frame_CornerRadius = 11;

//* titlebar metrics, in units of small spacing
static constexpr int TitleBar_TopMargin = 2;
static constexpr int TitleBar_BottomMargin = 2;
static constexpr int TitleBar_SideMargin = 2;
static constexpr int TitleBar_ButtonSpacing = 2;
// qdrnt: from a rounded corner to the button in it, so that a default button's circle
// and the corner share a centre: corner radius 11, minus half of the 10 wide button
static constexpr int TitleBar_CornerMargin = 6;

// shadow dimensions (pixels)
static constexpr int Shadow_Overlap = 3;

// frame intensities (called bias in KColorUtilities::Mix)
// Keep this value in sync with Bias_Default in
// kstyle/qdrntmetrics.h
static constexpr qreal Bias_Default = 0.20;
}

//* standard pen widths
namespace PenWidth
{
/* Using 1 instead of slightly more than 1 causes symbols drawn with
 * pen strokes to look skewed. The exact amount added does not matter
 * as long as it isn't too visible.
 */
// The standard pen stroke width for symbols.
static constexpr qreal Symbol = 1.01;
}

//* exception
enum ExceptionMask {
    None = 0,
    BorderSize = 1 << 4,
};
}
