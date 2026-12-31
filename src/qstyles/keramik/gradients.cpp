/*
   SPDX-FileCopyrightText: 2026-2027 neeeeow <https://github.com/neeeeow>

   SPDX-FileCopyrightText: 2002 Malte Starostik <malte@kde.org>
   SPDX-FileCopyrightText: 2002 Maksim Orlovich <mo002j@mail.rochester.edu>

   SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "gradients.h"
#include "colorutil.h"

#include <QLinearGradient>

void
GradientPainter::renderGradient(QPainter *p, const QRect &r, const QColor &c,
								bool horizontal, bool menu, int px, int py,
								int pwidth, int pheight)
{
	if (!p || r.isEmpty())
		return;

	if (horizontal) {
		const int height = (pheight != -1) ? pheight : r.height();
		if (height <= 0) {
			p->fillRect(r, c);
			return;
		}

		QLinearGradient grad(r.x(), r.y() - py, r.x(), r.y() - py + height);
		if (menu) {
			grad.setColorAt(0.0, c.lighter(93));
			grad.setColorAt(1.0, ColorUtil::lighten(c, 109));
		} else {
			grad.setColorAt(0.0, ColorUtil::lighten(c, 110));
			grad.setColorAt(0.75, c.lighter(94));
			grad.setColorAt(1.0, ColorUtil::lighten(c, 109));
		}
		p->fillRect(r, grad);
	} else {
		const int width = (pwidth != -1) ? pwidth : r.width();
		if (width <= 0) {
			p->fillRect(r, c);
			return;
		}

		QLinearGradient grad(r.x() - px, r.y(), r.x() - px + width, r.y());
		grad.setColorAt(0.0, ColorUtil::lighten(c, 110));
		grad.setColorAt(0.75, c.lighter(94));
		grad.setColorAt(1.0, ColorUtil::lighten(c, 109));
		p->fillRect(r, grad);
	}
}
