/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QObject>

namespace Qdrnt
{
/**
 * Tells the qdrnt_motion KWin effect what Plasma's popups and tooltips and the
 * tooltips of widgets belong to, so that they can grow out of it. On Wayland
 * KWin cannot know. Without the effect nobody listens, and nothing happens.
 */
class Origin : public QObject
{
    Q_OBJECT

public:
    explicit Origin(QObject *parent);

    bool eventFilter(QObject *object, QEvent *event) override;

private Q_SLOTS:
    void visualParentChanged();

private:
    void tellPopup(const QObject *popup);
    void tellToolTip();
};
}
