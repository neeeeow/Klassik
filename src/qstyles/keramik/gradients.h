/*
   SPDX-FileCopyrightText: 2026-2027 neeeeow <https://github.com/neeeeow>

   SPDX-FileCopyrightText: 2002 Malte Starostik <malte@kde.org>
   SPDX-FileCopyrightText: 2002 Maksim Orlovich <mo002j@mail.rochester.edu>

   SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

#include <QColor>
#include <QPainter>
#include <QRect>

class GradientPainter
{
public:
	static void renderGradient(QPainter *p, const QRect &r, const QColor &c,
							   bool horizontal, bool menu = false,
							   int px = 0, int py = 0, int pwidth = -1, int pheight = -1);
};
