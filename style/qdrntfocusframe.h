/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QFocusFrame>
#include <QVariantAnimation>

namespace Qdrnt
{
/**
The ring around a widget that got the focus from the keyboard. It fades like the rest of
the widget does, so there is one for each widget: the old one goes while the new one comes.
*/
class FocusFrame : public QFocusFrame
{
public:
    explicit FocusFrame(QWidget *target);

    //* `duration` is for the whole way, in ms
    void enter(int duration);

    //* deletes the frame once it is gone
    void leave(int duration);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void fade(qreal to, int duration);

    QVariantAnimation _fade;
    qreal _opacity = 0;
    //* the fade of the widget starts when it is painted, and this one with it
    bool _waits = false;
};
}
