/*
   SPDX-FileCopyrightText: 2026-2027 neeeeow <https://github.com/neeeeow>

   SPDX-FileCopyrightText: 2002 Malte Starostik <malte@kde.org>
   SPDX-FileCopyrightText: 2002 Maksim Orlovich <mo002j@mail.rochester.edu>

   SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

#include <QtGlobal>

// Arrow bitmaps (NB: QCOORD is deprecated, use a qint32 here)
static const qint32 u_arrow[] = {-1,-3, 0,-3, -2,-2, 1,-2, -3,-1, 2,-1, -4,0, 3,0, -4,1, 3,1};
static const qint32 d_arrow[] = {-4,-2, 3,-2, -4,-1, 3,-1, -3,0, 2,0, -2,1, 1,1, -1,2, 0,2};
static const qint32 l_arrow[] = {-3,-1, -3,0, -2,-2, -2,1, -1,-3, -1,2, 0,-4, 0,3, 1,-4, 1,3};
static const qint32 r_arrow[] = {-2,-4, -2,3, -1,-4, -1,3, 0,-3, 0,2, 1,-2, 1,1, 2,-1, 2,0};

static const qint32 keramik_combo_arrow[] = {
	-4, -5,  4, -5,
	-2, -2,  2, -2,
	-2, -1,  2, -1,
	-2,  0,  2,  0,
	-4,  1,  4,  1,
	-3,  2,  3,  2,
	-2,  3,  2,  3,
	-1,  4,  1,  4,
	 0,  5,  0,  5
};

static const qint32 keramik_up_arrow[] = {
	 0, -4,  0, -4,
	-1, -3,  1, -3,
	-2, -2,  2, -2,
	-3, -1,  3, -1,
	-4,  0,  4,  0,
	-2,  1,  2,  1,
	-2,  2,  2,  2,
	-2,  3,  2,  3,
	-2,  4,  2,  4
};

static const qint32 keramik_down_arrow[] = {
	 0,  4,  0,  4,
	-1,  3,  1,  3,
	-2,  2,  2,  2,
	-3,  1,  3,  1,
	-4,  0,  4,  0,
	-2, -1,  2, -1,
	-2, -2,  2, -2,
	-2, -3,  2, -3,
	-2, -4,  2, -4
};

static const qint32 keramik_right_arrow[] = {
	 4,  0,  4,  0,
	 3, -1,  3,  1,
	 2, -2,  2,  2,
	 1, -3,  1,  3,
	 0, -4,  0,  4,
	-1, -2, -1,  2,
	-2, -2, -2,  2,
	-3, -2, -3,  2,
	-4, -2, -4,  2
};

static const qint32 keramik_left_arrow[] = {
	-4,  0, -4,  0,
	-3, -1, -3,  1,
	-2, -2, -2,  2,
	-1, -3, -1,  3,
	 0, -4,  0,  4,
	 1, -2,  1,  2,
	 2, -2,  2,  2,
	 3, -2,  3,  2,
	 4, -2,  4,  2
};

#define QCOORDARRLEN(x) (sizeof(x) / (sizeof(qint32) * 2))
