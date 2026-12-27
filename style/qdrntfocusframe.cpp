/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrntfocusframe.h"

#include <QSignalBlocker>
#include <QStyleOption>
#include <QStylePainter>

namespace Qdrnt
{
FocusFrame::FocusFrame(QWidget *target)
    : QFocusFrame(target)
{
    connect(&_fade, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        _opacity = value.toReal();
        update();
    });
    connect(&_fade, &QAbstractAnimation::finished, this, [this] {
        if (_fade.endValue().toReal() == 0) {
            setWidget(nullptr);
            deleteLater();
        }
    });
    setWidget(target);
}

void FocusFrame::enter(int duration)
{
    fade(1, duration);
}

void FocusFrame::leave(int duration)
{
    if (duration <= 0 || !isVisible() || _opacity == 0) {
        _fade.stop();
        setWidget(nullptr);
        deleteLater();
        return;
    }
    fade(0, duration);
}

void FocusFrame::fade(qreal to, int duration)
{
    _fade.stop();
    {
        // one that ran before tells of a new value with each of these
        const QSignalBlocker blocker(_fade);
        _fade.setCurrentTime(0);
        _fade.setStartValue(_opacity);
        _fade.setEndValue(to);
        _fade.setDuration(duration);
    }
    if (duration <= 0) {
        _opacity = to;
    }
    // a frame that is hidden by now is not painted, and has to go nonetheless
    _waits = duration > 0 && to > 0;
    if (duration > 0 && !_waits) {
        _fade.start();
    }
    update();
}

void FocusFrame::paintEvent(QPaintEvent *)
{
    if (_waits) {
        _waits = false;
        _fade.start();
    }
    if (_opacity == 0) {
        return;
    }
    QStylePainter painter(this);
    painter.setOpacity(_opacity);
    QStyleOption option;
    initStyleOption(&option);
    painter.drawControl(QStyle::CE_FocusFrame, option);
}
}
