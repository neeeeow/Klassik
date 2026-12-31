/*
   SPDX-FileCopyrightText: 2026-2027 neeeeow <https://github.com/neeeeow>

   SPDX-FileCopyrightText: 2002 Malte Starostik <malte@kde.org>
   SPDX-FileCopyrightText: 2002-2003 Maksim Orlovich <maksim@kde.org>

   SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

#include <QCache>
#include <QColor>
#include <QHash>
#include <QImage>
#include <QPainter>
#include <QPixmap>
#include <QRect>
#include <QSharedPointer>
#include <QSize>
#include <QVector>

enum KeramikTileType
{
	KeramikTileTL = 0,
	KeramikTileTC = 1,
	KeramikTileTR = 2,
	KeramikTileCL = 3,
	KeramikTileCC = 4,
	KeramikTileCR = 5,
	KeramikTileRL = 6,
	KeramikTileRC = 7,
	KeramikTileRR = 8,
	KeramikTileSeparator = 16,
	KeramikSlider1 = 32,
	KeramikSlider2 = 48,
	KeramikSlider3 = 64,
	KeramikSlider4 = 80,
	KeramikGroove1 = 96,
	KeramikGroove2 = 112
};

enum KeramikWidget
{
	keramik_checkbox_off                 = 0  * 256,
	keramik_checkbox_on                  = 1  * 256,
	keramik_checkbox_tri                 = 2  * 256,
	keramik_combobox_list                = 3  * 256,
	keramik_frame_shadow                 = 4  * 256,
	keramik_listview                     = 5  * 256,
	keramik_listview_pressed             = 6  * 256,
	keramik_menuitem                     = 7  * 256,
	keramik_progressbar                  = 8  * 256,
	keramik_pushbutton                   = 9  * 256,
	keramik_pushbutton_default           = 10 * 256,
	keramik_pushbutton_default_hov       = 11 * 256,
	keramik_pushbutton_default_pressed   = 12 * 256,
	keramik_pushbutton_hov               = 13 * 256,
	keramik_pushbutton_pressed           = 14 * 256,
	keramik_pushbutton_small             = 15 * 256,
	keramik_pushbutton_small_pressed     = 16 * 256,
	keramik_radiobutton_off              = 17 * 256,
	keramik_radiobutton_on               = 18 * 256,
	keramik_ripple                       = 19 * 256,
	keramik_scrollbar_hbar               = 20 * 256,
	keramik_scrollbar_hbar_arrow1        = 21 * 256,
	keramik_scrollbar_hbar_arrow2        = 22 * 256,
	keramik_scrollbar_vbar               = 23 * 256,
	keramik_scrollbar_vbar_arrow1        = 24 * 256,
	keramik_scrollbar_vbar_arrow2        = 25 * 256,
	keramik_slider                       = 26 * 256,
	keramik_slider_hgroove               = 27 * 256,
	keramik_slider_vgroove               = 28 * 256,
	keramik_spinbox                      = 29 * 256,
	keramik_spinbox_arrow_down           = 30 * 256,
	keramik_spinbox_arrow_up             = 31 * 256,
	keramik_spinbox_pressed_arrow_down   = 32 * 256,
	keramik_spinbox_pressed_arrow_up     = 33 * 256,
	keramik_spinbox_pressed_down         = 34 * 256,
	keramik_spinbox_pressed_up           = 35 * 256,
	keramik_tab_bottom_active            = 36 * 256,
	keramik_tab_bottom_inactive          = 37 * 256,
	keramik_tab_top_active               = 38 * 256,
	keramik_tab_top_inactive             = 39 * 256,
	keramik_title_close                  = 40 * 256,
	keramik_title_close_tiny             = 41 * 256,
	keramik_title_iconify                = 42 * 256,
	keramik_title_maximize               = 43 * 256,
	keramik_title_restore                = 44 * 256,
	keramik_titlebutton                  = 45 * 256,
	keramik_titlebutton_pressed          = 46 * 256,
	keramik_toolbar_clk                  = 47 * 256,
	keramik_vslider                      = 48 * 256,
	keramik_last
};

constexpr int operator+(KeramikWidget w, KeramikTileType t) noexcept
{
	return int(w) + int(t);
}

class PixmapLoader
{
public:
	PixmapLoader();

	QPixmap pixmap(int name, const QColor &color, const QColor &bg,
				   bool disabled = false, bool blend = true, qreal dpr = 1.0);

	// Returns a physical-resolution QPixmap rendered at (qRound(width * dpr), qRound(height * dpr))
	// with devicePixelRatio == 1.0 (use drawPixmap(QRectF(logicalRect), pix, QRectF(pix.rect()))).
	QPixmap scaleRaw(int name, int width, int height, qreal dpr,
					 const QColor &color, const QColor &bg,
					 bool disabled = false, bool blend = true);

	QSize size(int id);

	void clear();

	static PixmapLoader &the();
	static void ref();
	static void deref();

private:
	struct TemplateKey
	{
		int id;
		int physWidth;
		int physHeight;

		bool operator==(const TemplateKey &other) const
		{
			return id == other.id
				&& physWidth == other.physWidth
				&& physHeight == other.physHeight;
		}
	};

	friend size_t qHash(const TemplateKey &k, size_t seed = 0) noexcept
	{
		return qHashMulti(seed, k.id, k.physWidth, k.physHeight);
	}

	struct TemplateData
	{
		int width = 0;
		int height = 0;
		bool haveAlpha = false;
		QVector<uchar> data;
	};

	struct PixmapKey
	{
		int id;
		int physWidth;
		int physHeight;
		QRgb colorCode;
		QRgb bgCode;
		bool disabled;
		bool blended;

		bool operator==(const PixmapKey &other) const
		{
			return id == other.id
				&& physWidth == other.physWidth
				&& physHeight == other.physHeight
				&& colorCode == other.colorCode
				&& bgCode == other.bgCode
				&& disabled == other.disabled
				&& blended == other.blended;
		}
	};

	friend size_t qHash(const PixmapKey &k, size_t seed = 0) noexcept
	{
		return qHashMulti(seed, k.id, k.physWidth, k.physHeight,
						  k.colorCode, k.bgCode, k.disabled, k.blended);
	}

	QSharedPointer<const TemplateData> getTemplate(int id, int physWidth, int physHeight);
	QImage colorize(const TemplateData &tmpl, const QColor &color, const QColor &back, bool blend) const;
	QImage colorizeDisabled(const TemplateData &tmpl, const QColor &color, const QColor &back, bool blend) const;

	QHash<int, QSize> m_sizeCache;
	QCache<TemplateKey, QSharedPointer<const TemplateData>> m_templateCache;
	QCache<PixmapKey, QPixmap> m_pixmapCache;
	uchar m_clamp[540];

	static PixmapLoader *s_instance;
	static int s_refCount;
};

class TilePainter
{
public:
	explicit TilePainter(int name) : m_columns(1), m_rows(1), m_name(name) {}
	virtual ~TilePainter() = default;

	enum PaintMode
	{
		PaintNormal,
		PaintFullBlend
	};

	void draw(QPainter *p, int x, int y, int width, int height,
			  const QColor &color, const QColor &bg,
			  bool disabled = false, PaintMode mode = PaintNormal);

	void draw(QPainter *p, const QRect &rect,
			  const QColor &color, const QColor &bg,
			  bool disabled = false, PaintMode mode = PaintNormal)
	{
		draw(p, rect.x(), rect.y(), rect.width(), rect.height(), color, bg, disabled, mode);
	}

protected:
	enum TileMode { Fixed, Scaled, Tiled };

	unsigned int columns() const { return m_columns; }
	unsigned int rows() const { return m_rows; }

	virtual int tileName(unsigned int, unsigned int) const { return 0; }

	TileMode columnMode(unsigned int col) const { return colMde[col]; }
	TileMode rowMode(unsigned int row) const { return rowMde[row]; }

	TileMode colMde[5] = { Fixed, Fixed, Fixed, Fixed, Fixed };
	TileMode rowMde[5] = { Fixed, Fixed, Fixed, Fixed, Fixed };
	unsigned int m_columns;
	unsigned int m_rows;

private:
	int absTileName(unsigned int column, unsigned int row) const
	{
		return m_name + tileName(column, row);
	}

	int m_name;
};

class ScaledPainter : public TilePainter
{
public:
	enum Direction { Horizontal = 1, Vertical = 2, Both = Horizontal | Vertical };

	explicit ScaledPainter(int name, Direction direction = Both)
		: TilePainter(name)
	{
		colMde[0] = (direction & Horizontal) ? Scaled : Tiled;
		rowMde[0] = (direction & Vertical) ? Scaled : Tiled;
	}
};

class CenteredPainter : public TilePainter
{
public:
	explicit CenteredPainter(int name) : TilePainter(name)
	{
		colMde[0] = colMde[1] = colMde[2] = colMde[3] = Fixed;
		rowMde[0] = rowMde[1] = rowMde[2] = rowMde[3] = Fixed;
	}
};

class RectTilePainter : public TilePainter
{
public:
	explicit RectTilePainter(int name,
							 bool scaleH = true, bool scaleV = true,
							 unsigned int columns = 3, unsigned int rows = 3);

protected:
	int tileName(unsigned int column, unsigned int row) const override;

private:
	bool m_scaleH;
	bool m_scaleV;
};

class RowPainter : public TilePainter
{
public:
	explicit RowPainter(int name) : TilePainter(name)
	{
		colMde[0] = colMde[2] = Fixed;
		colMde[1] = Tiled;
		rowMde[0] = Scaled;
		m_columns = 3;
	}

protected:
	int tileName(unsigned int column, unsigned int) const override
	{
		return int(column) + 3; // cl, cc, cr
	}
};

class ProgressBarPainter : public TilePainter
{
public:
	ProgressBarPainter(int name, bool reverse) : TilePainter(name), m_reverse(reverse)
	{
		if (reverse) {
			colMde[0] = Fixed;
			colMde[1] = Tiled;
		} else {
			colMde[0] = Tiled;
			colMde[1] = Fixed;
		}
		rowMde[0] = Scaled;
		m_columns = 2;
	}

protected:
	int tileName(unsigned int column, unsigned int) const override
	{
		if (m_reverse)
			return int(column) + 3; // cl, cc
		return int(column) + 4; // cc, cr
	}

private:
	bool m_reverse;
};

class ActiveTabPainter : public RectTilePainter
{
public:
	explicit ActiveTabPainter(bool bottom);

protected:
	int tileName(unsigned int column, unsigned int row) const override;

private:
	bool m_bottom;
};

class InactiveTabPainter : public RectTilePainter
{
public:
	InactiveTabPainter(bool first, bool last, bool bottom, bool reverse);

protected:
	int tileName(unsigned int column, unsigned int row) const override;

private:
	bool m_leftMost;
	bool m_bottom;
};

class ScrollBarPainter : public TilePainter
{
public:
	ScrollBarPainter(int type, int count, bool horizontal);

	static int name(bool horizontal);

protected:
	int tileName(unsigned int column, unsigned int row) const override;

private:
	int m_type;
	int m_count;
	bool m_horizontal;
};

class SpinBoxPainter : public TilePainter
{
public:
	SpinBoxPainter() : TilePainter(keramik_spinbox)
	{
		colMde[0] = colMde[2] = Fixed;
		colMde[1] = Scaled;
		rowMde[0] = rowMde[1] = rowMde[2] = Scaled;
		m_columns = 3;
	}

protected:
	int tileName(unsigned int column, unsigned int) const override;
};
