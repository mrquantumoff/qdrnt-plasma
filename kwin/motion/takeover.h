/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QObject>
#include <QPointer>
#include <QStringList>

namespace KWin
{
class Effect;
class SlideManagerInterface;

/**
 * Keeps the effects that would move the same windows unloaded, whatever the
 * user's settings say, and puts them back when this one goes.
 */
class Takeover : public QObject
{
    Q_OBJECT

public:
    Takeover();
    ~Takeover() override;

private Q_SLOTS:
    void loaded(KWin::Effect *effect, const QString &name);

private:
    void unload(const QString &name);
    void offerSlide();

    QStringList m_unloaded;
    QPointer<SlideManagerInterface> m_slide;
};
}
