/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "qdrntwidgetstatedata.h"

namespace Qdrnt
{
//______________________________________________
bool WidgetStateData::updateState(bool value)
{
    if (!_initialized) {
        _state = value;
        _initialized = true;
        initializeOpacity(value ? 1.0 : 0.0);
        return false;

    } else if (_state == value) {
        return false;

    } else {
        _state = value;
        animation().data()->runTo(opacity(), _state ? 1.0 : 0.0);
        return true;
    }
}

//______________________________________________
bool PressData::updateState(bool value)
{
    if (!WidgetStateData::updateState(value)) {
        return false;
    }
    animation().data()->setDuration(value ? _duration * Spring::Press / Spring::Fade : _duration);
    return true;
}

}
