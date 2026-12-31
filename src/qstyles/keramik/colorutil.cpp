/*
   SPDX-FileCopyrightText: 2026-2027 neeeeow <https://github.com/neeeeow>

   SPDX-FileCopyrightText: 2002 Malte Starostik <malte@kde.org>
   SPDX-FileCopyrightText: 2002 Maksim Orlovich <mo002j@mail.rochester.edu>

   SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "colorutil.h"

QColor
ColorUtil::lighten(const QColor &in, int factor)
{
	if (factor > 100) {
		int h, s, v;
		in.getHsv(&h, &s, &v);

		float mShare = v / 230.0f;
		if (mShare > 1.0f)
			mShare = 1.0f;

		mShare *= mShare;

		const int diff = factor - 100;
		const int hd = int(mShare * diff);
		const int delta = int((diff - hd) * 7.55f);

		const QColor wrk = in.lighter(100 + hd);

		const int r = qMin(255, wrk.red() + delta);
		const int g = qMin(255, wrk.green() + delta);
		const int b = qMin(255, wrk.blue() + delta);

		return QColor(r, g, b);
	}

	return in;
}
