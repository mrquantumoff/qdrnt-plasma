/*
 * SPDX-FileCopyrightText: 2014 Martin Gräßlin <mgraesslin@kde.org>
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include "qdrntdecoration.h"
#include <KDecoration3/DecorationButton>

#include <QHash>
#include <QImage>
#include <QVariantAnimation>

namespace Qdrnt
{
class Button : public KDecoration3::DecorationButton
{
    Q_OBJECT

public:
    //* constructor
    explicit Button(QObject *parent, const QVariantList &args);

    //* destructor
    virtual ~Button() = default;

    //* button creation
    static Button *create(KDecoration3::DecorationButtonType type, KDecoration3::Decoration *decoration, QObject *parent);

    //* render
    void paint(QPainter *painter, const QRectF &repaintRegion) override;

    //* padding
    void setPadding(const QMargins &value)
    {
        m_padding = value;
    }

    //* left padding, for rendering
    void setLeftPadding(qreal value)
    {
        m_padding.setLeft(value);
    }

    //* right padding, for rendering
    void setRightPadding(qreal value)
    {
        m_padding.setRight(value);
    }

    void setPreferredSize(const QSizeF &size)
    {
        m_preferredSize = size;
    }

    QSizeF preferredSize() const
    {
        return m_preferredSize;
    }

private Q_SLOTS:

    //* apply configuration changes
    void reconfigure();

private:
    //* qdrnt: how far the button is into a state, from 0 to 1
    struct Fade {
        QVariantAnimation animation;
        qreal value = 0;
    };

    void fade(Fade &fade, bool on, qreal time);

    //* private constructor
    explicit Button(KDecoration3::DecorationButtonType type, Decoration *decoration, QObject *parent = nullptr);

    //* draw button icon
    void drawIcon(QPainter *) const;

    //*@name colors
    //@{
    //* qdrnt: a toggle that is on keeps its circle
    bool isLatched() const;

    QColor foregroundColor() const;
    QColor backgroundColor() const;
    //@}

    Fade m_hover;
    Fade m_press;

    //* padding (for rendering)
    QMargins m_padding;

    //* implicit size
    QSizeF m_preferredSize;
};

} // namespace
