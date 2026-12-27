/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QPointer>
#include <QWidget>

#include <vector>

namespace Qdrnt
{
//* makes Qt paint what lies behind the opaque children of a widget with a graphics effect
/**
It leaves that out to save work, also where the effect has moved a child away. Off,
the place of a text view or a tree's header shows what was there before.
*/
class SeeThrough
{
public:
    //* right after the widget got its effect
    void begin(QWidget *widget);
    void end();

private:
    std::vector<QPointer<QWidget>> _opaque;
};
}
