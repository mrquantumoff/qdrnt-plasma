/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QPixmap>
#include <QWidget>

namespace Qdrnt
{
//* what the window showed last of a part of a widget, with the background. Null if that can't be told
/**
For what is about to go. Painting it once more would be too late: applications delete
what a row or page shows before they take the row away or leave the page.
*/
QPixmap lastFrame(const QWidget *widget, const QRect &part);
}
