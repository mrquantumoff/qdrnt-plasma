/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <algorithm>

#include "qdrnt.h"
#include "qdrntbaseengine.h"
#include "qdrntdatamap.h"
#include "qdrntwidgetstatedata.h"

namespace Qdrnt
{
//* used for simple widgets
class WidgetStateEngine : public BaseEngine
{
    Q_OBJECT

public:
    //* constructor
    explicit WidgetStateEngine(QObject *parent)
        : BaseEngine(parent)
    {
    }

    //* register widget
    bool registerWidget(QObject *target, AnimationModes modes);

    //* true if widget hover state is changed
    bool updateState(const QObject *, AnimationMode, bool);

    //* true if widget is animated
    // void* because object is just used as key for lookup
    bool isAnimated(const void *, AnimationMode);

    //* animation opacity,
    // void* because object is just used as key for lookup
    qreal opacity(const void *object, AnimationMode mode)
    {
        return isAnimated(object, mode) ? std::clamp(data(object, mode).data()->opacity(), 0.0, 1.0) : AnimationData::OpacityInvalid;
    }

    //* qdrnt: how far the widget is into a state, 0 to 1
    qreal progress(const void *object, AnimationMode mode, bool state)
    {
        return isAnimated(object, mode) ? data(object, mode).data()->opacity() : (state ? 1.0 : 0.0);
    }

    //* animation mode
    /** precedence on focus */
    AnimationMode frameAnimationMode(const QObject *object)
    {
        if (isAnimated(object, AnimationEnable)) {
            return AnimationEnable;
        } else if (isAnimated(object, AnimationFocus)) {
            return AnimationFocus;
        } else if (isAnimated(object, AnimationHover)) {
            return AnimationHover;
        } else {
            return AnimationNone;
        }
    }

    //* animation opacity
    /** precedence on focus */
    qreal frameOpacity(const QObject *object)
    {
        if (isAnimated(object, AnimationEnable)) {
            return opacity(object, AnimationEnable);
        } else if (isAnimated(object, AnimationFocus)) {
            return opacity(object, AnimationFocus);
        } else if (isAnimated(object, AnimationHover)) {
            return opacity(object, AnimationHover);
        } else {
            return AnimationData::OpacityInvalid;
        }
    }

    //* animation mode
    /** precedence on mouseOver */
    AnimationMode buttonAnimationMode(const QObject *object)
    {
        if (isAnimated(object, AnimationEnable)) {
            return AnimationEnable;
        } else if (isAnimated(object, AnimationHover)) {
            return AnimationHover;
        } else if (isAnimated(object, AnimationFocus)) {
            return AnimationFocus;
        } else {
            return AnimationNone;
        }
    }

    //* animation opacity
    /** precedence on mouseOver */
    qreal buttonOpacity(const QObject *object)
    {
        if (isAnimated(object, AnimationEnable)) {
            return opacity(object, AnimationEnable);
        } else if (isAnimated(object, AnimationHover)) {
            return opacity(object, AnimationHover);
        } else if (isAnimated(object, AnimationFocus)) {
            return opacity(object, AnimationFocus);
        } else {
            return AnimationData::OpacityInvalid;
        }
    }

    //* duration
    void setEnabled(bool value) override
    {
        BaseEngine::setEnabled(value);
        _hoverData.setEnabled(value);
        _focusData.setEnabled(value);
        _enableData.setEnabled(value);
        _pressedData.setEnabled(value);
        _sizeData.setEnabled(value);
    }

    //* duration
    void setDuration(int value) override
    {
        BaseEngine::setDuration(value);
        _hoverData.setDuration(value);
        _focusData.setDuration(value);
        _enableData.setDuration(value);
        _pressedData.setDuration(value);
        _sizeData.setDuration(sizeDuration());
    }

public Q_SLOTS:

    //* remove widget from map
    bool unregisterWidget(QObject *object) override
    {
        if (!object) {
            return false;
        }
        bool found = false;
        if (_hoverData.unregisterWidget(object)) {
            found = true;
        }
        if (_focusData.unregisterWidget(object)) {
            found = true;
        }
        if (_enableData.unregisterWidget(object)) {
            found = true;
        }
        if (_pressedData.unregisterWidget(object)) {
            found = true;
        }
        if (_sizeData.unregisterWidget(object)) {
            found = true;
        }
        return found;
    }

protected:
    //* returns data associated to widget
    // void* because object is just used as key for lookup
    DataMap<WidgetStateData>::Value data(const void *, AnimationMode);

    //* returns data map associated to animation mode
    DataMap<WidgetStateData> &dataMap(AnimationMode);

private:
    //* qdrnt: of the springs; duration() is that of a fade
    int sizeDuration() const
    {
        return duration() / Spring::Fade * Spring::Move * Spring::Span;
    }

    //* maps
    DataMap<WidgetStateData> _hoverData;
    DataMap<WidgetStateData> _focusData;
    DataMap<WidgetStateData> _enableData;
    DataMap<WidgetStateData> _pressedData;
    DataMap<WidgetStateData> _sizeData;
};

}
