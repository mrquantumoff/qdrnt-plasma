/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "motion.h"

namespace KWin
{
KWIN_EFFECT_FACTORY_SUPPORTED(MotionEffect, "metadata.json", return MotionEffect::supported();)
}

#include "main.moc"
