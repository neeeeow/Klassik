/*
   SPDX-FileCopyrightText: 2026-2027 neeeeow <https://github.com/neeeeow>

   SPDX-FileCopyrightText: 2002 Malte Starostik <malte@kde.org>
   SPDX-FileCopyrightText: 2002-2003 Maksim Orlovich <maksim@kde.org>

   SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "pixmaploader.h"

#include <cmath>

#include <QFile>
#include <QImageReader>
#include <QPaintDevice>
#include <QtMath>

enum class TileKind
{
	Single,
	Grid,
	SpinBox,
	ScrollBar
};

struct WidgetResourceInfo
{
	int baseId;
	const char *baseName;
	TileKind kind;
	bool contrastHSV;
	bool shadows;
	float gamma;
};

static constexpr WidgetResourceInfo kWidgetTable[] = {
	{ keramik_checkbox_off,               "checkbox-off",               TileKind::Single,    false, true,  1.0f },
	{ keramik_checkbox_on,                "checkbox-on",                TileKind::Single,    false, true,  1.0f },
	{ keramik_checkbox_tri,               "checkbox-tri",               TileKind::Single,    false, true,  1.0f },
	{ keramik_combobox_list,              "combobox-list",              TileKind::Grid,      false, true,  1.0f },
	{ keramik_frame_shadow,               "frame-shadow",               TileKind::Grid,      false, true,  1.0f },
	{ keramik_listview,                   "listview",                   TileKind::Grid,      false, true,  1.0f },
	{ keramik_listview_pressed,           "listview-pressed",           TileKind::Grid,      false, true,  1.0f },
	{ keramik_menuitem,                   "menuitem",                   TileKind::Grid,      false, true,  1.0f / 0.6f },
	{ keramik_progressbar,                "progressbar",                TileKind::Grid,      false, true,  1.0f },
	{ keramik_pushbutton,                 "pushbutton",                 TileKind::Grid,      true,  true,  1.0f },
	{ keramik_pushbutton_default,         "pushbutton-default",         TileKind::Grid,      true,  true,  1.0f },
	{ keramik_pushbutton_default_hov,     "pushbutton-default-hov",     TileKind::Grid,      true,  true,  1.0f },
	{ keramik_pushbutton_default_pressed, "pushbutton-default-pressed", TileKind::Grid,      true,  true,  1.0f },
	{ keramik_pushbutton_hov,             "pushbutton-hov",             TileKind::Grid,      true,  true,  1.0f },
	{ keramik_pushbutton_pressed,         "pushbutton-pressed",         TileKind::Grid,      true,  true,  1.0f },
	{ keramik_pushbutton_small,           "pushbutton-small",           TileKind::Grid,      true,  true,  1.0f },
	{ keramik_pushbutton_small_pressed,   "pushbutton-small-pressed",   TileKind::Grid,      true,  true,  1.0f },
	{ keramik_radiobutton_off,            "radiobutton-off",            TileKind::Single,    true,  true,  1.0f },
	{ keramik_radiobutton_on,             "radiobutton-on",             TileKind::Single,    true,  true,  1.0f },
	{ keramik_ripple,                     "ripple",                     TileKind::Single,    false, true,  1.0f },
	{ keramik_scrollbar_hbar,             "scrollbar-hbar",             TileKind::ScrollBar, false, true,  1.0f },
	{ keramik_scrollbar_hbar_arrow1,      "scrollbar-hbar-arrow1",      TileKind::Single,    false, true,  1.0f },
	{ keramik_scrollbar_hbar_arrow2,      "scrollbar-hbar-arrow2",      TileKind::Single,    false, true,  1.0f },
	{ keramik_scrollbar_vbar,             "scrollbar-vbar",             TileKind::ScrollBar, false, true,  1.0f },
	{ keramik_scrollbar_vbar_arrow1,      "scrollbar-vbar-arrow1",      TileKind::Single,    false, true,  1.0f },
	{ keramik_scrollbar_vbar_arrow2,      "scrollbar-vbar-arrow2",      TileKind::Single,    false, true,  1.0f },
	{ keramik_slider,                     "slider",                     TileKind::Single,    false, true,  1.0f },
	{ keramik_slider_hgroove,             "slider-hgroove",             TileKind::Grid,      false, true,  1.0f },
	{ keramik_slider_vgroove,             "slider-vgroove",             TileKind::Grid,      false, true,  1.0f },
	{ keramik_spinbox,                    "spinbox",                    TileKind::SpinBox,   false, true,  1.0f },
	{ keramik_spinbox_arrow_down,         "spinbox-arrow-down",         TileKind::Single,    false, true,  1.0f },
	{ keramik_spinbox_arrow_up,           "spinbox-arrow-up",           TileKind::Single,    false, true,  1.0f },
	{ keramik_spinbox_pressed_arrow_down, "spinbox-pressed-arrow-down", TileKind::Single,    false, true,  1.0f },
	{ keramik_spinbox_pressed_arrow_up,   "spinbox-pressed-arrow-up",   TileKind::Single,    false, true,  1.0f },
	{ keramik_spinbox_pressed_down,       "spinbox-pressed-down",       TileKind::Single,    false, true,  1.0f },
	{ keramik_spinbox_pressed_up,         "spinbox-pressed-up",         TileKind::Single,    false, true,  1.0f },
	{ keramik_tab_bottom_active,          "tab-bottom-active",          TileKind::Grid,      false, true,  1.0f },
	{ keramik_tab_bottom_inactive,        "tab-bottom-inactive",        TileKind::Grid,      false, true,  1.0f },
	{ keramik_tab_top_active,             "tab-top-active",             TileKind::Grid,      false, true,  1.0f },
	{ keramik_tab_top_inactive,           "tab-top-inactive",           TileKind::Grid,      false, true,  1.0f },
	{ keramik_title_close,                "title-close",                TileKind::Single,    false, true,  1.0f },
	{ keramik_title_close_tiny,           "title-close-tiny",           TileKind::Single,    false, true,  1.0f },
	{ keramik_title_iconify,              "title-iconify",              TileKind::Single,    false, true,  1.0f },
	{ keramik_title_maximize,             "title-maximize",             TileKind::Single,    false, true,  1.0f },
	{ keramik_title_restore,              "title-restore",              TileKind::Single,    false, true,  1.0f },
	{ keramik_titlebutton,                "titlebutton",                TileKind::Single,    true,  true,  1.0f },
	{ keramik_titlebutton_pressed,        "titlebutton-pressed",        TileKind::Single,    true,  true,  1.0f },
	{ keramik_toolbar_clk,                "toolbar-clk",                TileKind::Grid,      false, false, 1.0f / 1.25f },
	{ keramik_vslider,                    "vslider",                    TileKind::Single,    false, true,  1.0f }
};

struct ResolvedResource
{
	QString path;
	bool contrastHSV = false;
	bool shadows = true;
	float gamma = 1.0f;
};

static bool
resolveResource(int id, ResolvedResource &out)
{
	const int base = id & ~0xff;
	const int offset = id & 0xff;
	const int idx = base >> 8;
	if (idx < 0 || idx >= int(std::size(kWidgetTable)))
		return false;

	const WidgetResourceInfo &info = kWidgetTable[idx];
	const char *suffix = nullptr;
	bool shadows = info.shadows;
	float gamma = info.gamma;

	switch (info.kind) {
	case TileKind::Single:
		if (offset != 0)
			return false;
		suffix = "";
		break;

	case TileKind::Grid:
		switch (offset) {
		case KeramikTileTL:        suffix = "-tl"; break;
		case KeramikTileTC:        suffix = "-tc"; break;
		case KeramikTileTR:        suffix = "-tr"; break;
		case KeramikTileCL:        suffix = "-cl"; break;
		case KeramikTileCC:        suffix = "-cc"; break;
		case KeramikTileCR:        suffix = "-cr"; break;
		case KeramikTileRL:        suffix = "-bl"; break;
		case KeramikTileRC:        suffix = "-bc"; break;
		case KeramikTileRR:        suffix = "-br"; break;
		case KeramikTileSeparator: suffix = "-separator"; break;
		default:
			return false;
		}
		break;

	case TileKind::SpinBox:
		switch (offset) {
		case 1: suffix = "-1"; break;
		case 2: suffix = "-2"; break;
		case 3: suffix = "-3"; break;
		default:
			return false;
		}
		break;

	case TileKind::ScrollBar:
		switch (offset) {
		case KeramikSlider1: suffix = "-slider1"; gamma = 1.0f / 0.7f; break;
		case KeramikSlider2: suffix = "-slider2"; gamma = 1.0f / 0.7f; break;
		case KeramikSlider3: suffix = "-slider3"; gamma = 1.0f / 0.7f; break;
		case KeramikSlider4: suffix = "-slider4"; gamma = 1.0f / 0.7f; break;
		case KeramikGroove1: suffix = "-groove1"; shadows = false; break;
		case KeramikGroove2: suffix = "-groove2"; shadows = false; break;
		default:
			return false;
		}
		break;
	}

	out.path = QStringLiteral(":/klassik/keramik/pics/%1%2.svg")
		.arg(QLatin1StringView(info.baseName), QLatin1StringView(suffix));
	out.contrastHSV = info.contrastHSV;
	out.shadows = shadows;
	out.gamma = gamma;
	return true;
}

// Port of KImageEffect::contrastHSV(img, true) from KDE 3 kdefx
static void
contrastHSV(QImage &img)
{
	constexpr double scale = 0.5000000000000001;
	const int w = img.width();
	const int h = img.height();

	for (int y = 0; y < h; ++y) {
		QRgb *line = reinterpret_cast<QRgb *>(img.scanLine(y));
		for (int x = 0; x < w; ++x) {
			const QRgb pixel = line[x];
			QColor c = QColor::fromRgb(pixel);
			int hue, sat, val;
			c.getHsv(&hue, &sat, &val);
			double brightness = val / 255.0;
			const double theta = (brightness - 0.5) * M_PI;
			brightness += scale * ((scale * (std::sin(theta) + 1.0)) - brightness);
			brightness = qBound(0.0, brightness, 1.0);
			val = int(brightness * 255);
			c.setHsv(hue, sat, val);
			line[x] = qRgba(c.red(), c.green(), c.blue(), qAlpha(pixel));
		}
	}
}

static qreal
effectiveDpr(const QPainter *p)
{
	qreal dpr = (p && p->device()) ? p->device()->devicePixelRatio() : 1.0;
	if (p) {
		const QTransform &wt = p->worldTransform();
		if (wt.type() >= QTransform::TxScale) {
			const qreal sx = std::hypot(wt.m11(), wt.m12());
			const qreal sy = std::hypot(wt.m21(), wt.m22());
			const qreal s = qMax(sx, sy);
			if (s > 0.0)
				dpr *= s;
		}
	}
	return qMax(qreal(1.0), dpr);
}

PixmapLoader *PixmapLoader::s_instance = nullptr;
int PixmapLoader::s_refCount = 0;

PixmapLoader::PixmapLoader()
	: m_templateCache(4 * 1024 * 1024)
	, m_pixmapCache(8 * 1024 * 1024)
{
	for (int c = 0; c < 256; ++c)
		m_clamp[c] = static_cast<uchar>(c);
	for (int c = 256; c < 540; ++c)
		m_clamp[c] = 255;
}

PixmapLoader &
PixmapLoader::the()
{
	if (!s_instance)
		s_instance = new PixmapLoader;
	return *s_instance;
}

void
PixmapLoader::ref()
{
	++s_refCount;
}

void
PixmapLoader::deref()
{
	if (--s_refCount <= 0) {
		s_refCount = 0;
		delete s_instance;
		s_instance = nullptr;
	}
}

void
PixmapLoader::clear()
{
	m_pixmapCache.clear();
}

QSize
PixmapLoader::size(int id)
{
	const auto it = m_sizeCache.constFind(id);
	if (it != m_sizeCache.constEnd())
		return *it;

	ResolvedResource res;
	if (!resolveResource(id, res) || !QFile::exists(res.path)) {
		m_sizeCache.insert(id, QSize(0, 0));
		return QSize(0, 0);
	}

	QImageReader reader(res.path);
	QSize sz = reader.size();
	if (!sz.isValid())
		sz = QSize(0, 0);
	m_sizeCache.insert(id, sz);
	return sz;
}

QSharedPointer<const PixmapLoader::TemplateData>
PixmapLoader::getTemplate(int id, int physWidth, int physHeight)
{
	const TemplateKey key{ id, physWidth, physHeight };
	if (const auto *cached = m_templateCache.object(key))
		return *cached;

	ResolvedResource res;
	if (!resolveResource(id, res) || !QFile::exists(res.path))
		return {};

	QImageReader reader(res.path);
	reader.setScaledSize(QSize(physWidth, physHeight));
	QImage img = reader.read();
	if (img.isNull())
		return {};

	if (img.format() != QImage::Format_ARGB32)
		img.convertTo(QImage::Format_ARGB32);

	if (res.contrastHSV)
		contrastHSV(img);

	const int w = img.width();
	const int h = img.height();

	bool reallySolid = true;
	for (int y = 0; y < h && reallySolid; ++y) {
		const QRgb *line = reinterpret_cast<const QRgb *>(img.constScanLine(y));
		for (int x = 0; x < w; ++x) {
			if (qAlpha(line[x]) != 255) {
				reallySolid = false;
				break;
			}
		}
	}

	auto tmpl = QSharedPointer<TemplateData>::create();
	tmpl->width = w;
	tmpl->height = h;
	tmpl->haveAlpha = !reallySolid;
	const int stride = tmpl->haveAlpha ? 3 : 2;
	tmpl->data.resize(w * h * stride);

	uchar *dst = tmpl->data.data();
	for (int y = 0; y < h; ++y) {
		const QRgb *line = reinterpret_cast<const QRgb *>(img.constScanLine(y));
		for (int x = 0; x < w; ++x) {
			const QRgb basePix = line[x];
			const QColor clr(basePix);
			int hue, sat, val;
			clr.getHsv(&hue, &sat, &val);
			val = qGray(basePix);

			int targetColorAlpha = 0;
			int greyAdd = 0;

			if (sat > 0 || val > 128) {
				// Non-shadow
				float fv = val / 255.0f;
				if (res.gamma != 1.0f)
					fv = std::pow(fv, res.gamma);
				val = int(255.5f * fv);

				if (sat < 17) { // A bit of a highlight..
					const float effectPortion = (16 - sat) / 15.0f;
					greyAdd = int(val / 4.0f * effectPortion * 1.2f);
					targetColorAlpha = val - greyAdd;
				} else {
					targetColorAlpha = val;
					greyAdd = 0;
				}
			} else {
				if (res.shadows) {
					targetColorAlpha = 0;
					greyAdd = val;
				} else {
					targetColorAlpha = val;
					greyAdd = 0;
				}
			}

			*dst++ = static_cast<uchar>(qBound(0, targetColorAlpha, 255));
			*dst++ = static_cast<uchar>(qBound(0, greyAdd, 255));
			if (tmpl->haveAlpha)
				*dst++ = static_cast<uchar>(qAlpha(basePix));
		}
	}

	const int cost = qMax(1, int(tmpl->data.size()));
	QSharedPointer<const TemplateData> result = tmpl;
	m_templateCache.insert(key, new QSharedPointer<const TemplateData>(result), cost);
	return result;
}

QImage
PixmapLoader::colorizeDisabled(const TemplateData &tmpl, const QColor &color, const QColor &back, bool blend) const
{
	const QImage::Format fmt = (tmpl.haveAlpha && !blend) ? QImage::Format_ARGB32 : QImage::Format_RGB32;
	QImage img(tmpl.width, tmpl.height, fmt);

	const quint32 i = qGray(color.rgb());
	const quint32 r = (3 * color.red() + i) >> 2;
	const quint32 g = (3 * color.green() + i) >> 2;
	const quint32 b = (3 * color.blue() + i) >> 2;
	const quint32 br = back.red(), bg = back.green(), bb = back.blue();

	const uchar *src = tmpl.data.constData();
	const int w = tmpl.width;
	const int h = tmpl.height;

	if (tmpl.haveAlpha) {
		if (blend) {
			for (int y = 0; y < h; ++y) {
				QRgb *write = reinterpret_cast<QRgb *>(img.scanLine(y));
				for (int x = 0; x < w; ++x) {
					const quint32 scale = *src++;
					const quint32 add = ((*src++) * i + 127) >> 8;
					const quint32 alpha = *src++;
					const quint32 destAlpha = 256 - alpha;

					const quint32 rr = m_clamp[((r * scale + 127) >> 8) + add];
					const quint32 rg = m_clamp[((g * scale + 127) >> 8) + add];
					const quint32 rb = m_clamp[((b * scale + 127) >> 8) + add];

					write[x] = qRgb(((rr * alpha + 127) >> 8) + ((br * destAlpha + 127) >> 8),
									((rg * alpha + 127) >> 8) + ((bg * destAlpha + 127) >> 8),
									((rb * alpha + 127) >> 8) + ((bb * destAlpha + 127) >> 8));
				}
			}
		} else {
			for (int y = 0; y < h; ++y) {
				QRgb *write = reinterpret_cast<QRgb *>(img.scanLine(y));
				for (int x = 0; x < w; ++x) {
					const quint32 scale = *src++;
					const quint32 add = ((*src++) * i + 127) >> 8;
					const quint32 alpha = *src++;

					const quint32 rr = m_clamp[((r * scale + 127) >> 8) + add];
					const quint32 rg = m_clamp[((g * scale + 127) >> 8) + add];
					const quint32 rb = m_clamp[((b * scale + 127) >> 8) + add];

					write[x] = qRgba(rr, rg, rb, alpha);
				}
			}
		}
	} else {
		for (int y = 0; y < h; ++y) {
			QRgb *write = reinterpret_cast<QRgb *>(img.scanLine(y));
			for (int x = 0; x < w; ++x) {
				const quint32 scale = *src++;
				const quint32 add = ((*src++) * i + 127) >> 8;

				const quint32 rr = m_clamp[((r * scale + 127) >> 8) + add];
				const quint32 rg = m_clamp[((g * scale + 127) >> 8) + add];
				const quint32 rb = m_clamp[((b * scale + 127) >> 8) + add];

				write[x] = qRgb(rr, rg, rb);
			}
		}
	}

	return img;
}

QImage
PixmapLoader::colorize(const TemplateData &tmpl, const QColor &color, const QColor &back, bool blend) const
{
	const QImage::Format fmt = (tmpl.haveAlpha && !blend) ? QImage::Format_ARGB32 : QImage::Format_RGB32;
	QImage img(tmpl.width, tmpl.height, fmt);

	const quint32 r = color.red() + 2;
	const quint32 g = color.green() + 2;
	const quint32 b = color.blue() + 2;
	const quint32 br = back.red(), bg = back.green(), bb = back.blue();

	const uchar *src = tmpl.data.constData();
	const int w = tmpl.width;
	const int h = tmpl.height;

	if (tmpl.haveAlpha) {
		if (blend) {
			for (int y = 0; y < h; ++y) {
				QRgb *write = reinterpret_cast<QRgb *>(img.scanLine(y));
				for (int x = 0; x < w; ++x) {
					const quint32 scale = *src++;
					quint32 add = *src++;
					const quint32 alpha = *src++;
					const quint32 destAlpha = 256 - alpha;

					if (scale != 0)
						add = add * 5 / 4;

					const quint32 rr = m_clamp[((r * scale + 127) >> 8) + add];
					const quint32 rg = m_clamp[((g * scale + 127) >> 8) + add];
					const quint32 rb = m_clamp[((b * scale + 127) >> 8) + add];

					write[x] = qRgb(((rr * alpha + 127) >> 8) + ((br * destAlpha + 127) >> 8),
									((rg * alpha + 127) >> 8) + ((bg * destAlpha + 127) >> 8),
									((rb * alpha + 127) >> 8) + ((bb * destAlpha + 127) >> 8));
				}
			}
		} else {
			for (int y = 0; y < h; ++y) {
				QRgb *write = reinterpret_cast<QRgb *>(img.scanLine(y));
				for (int x = 0; x < w; ++x) {
					const quint32 scale = *src++;
					quint32 add = *src++;
					const quint32 alpha = *src++;

					if (scale != 0)
						add = add * 5 / 4;

					const quint32 rr = m_clamp[((r * scale + 127) >> 8) + add];
					const quint32 rg = m_clamp[((g * scale + 127) >> 8) + add];
					const quint32 rb = m_clamp[((b * scale + 127) >> 8) + add];

					write[x] = qRgba(rr, rg, rb, alpha);
				}
			}
		}
	} else {
		for (int y = 0; y < h; ++y) {
			QRgb *write = reinterpret_cast<QRgb *>(img.scanLine(y));
			for (int x = 0; x < w; ++x) {
				const quint32 scale = *src++;
				quint32 add = *src++;

				if (scale != 0)
					add = add * 5 / 4;

				const quint32 rr = m_clamp[((r * scale + 127) >> 8) + add];
				const quint32 rg = m_clamp[((g * scale + 127) >> 8) + add];
				const quint32 rb = m_clamp[((b * scale + 127) >> 8) + add];

				write[x] = qRgb(rr, rg, rb);
			}
		}
	}

	return img;
}

QPixmap
PixmapLoader::pixmap(int name, const QColor &color, const QColor &bg,
					 bool disabled, bool blend, qreal dpr)
{
	QPixmap pm = scaleRaw(name, 0, 0, dpr, color, bg, disabled, blend);
	if (!pm.isNull())
		pm.setDevicePixelRatio(dpr);
	return pm;
}

QPixmap
PixmapLoader::scaleRaw(int name, int width, int height, qreal dpr,
					   const QColor &color, const QColor &bg,
					   bool disabled, bool blend)
{
	const QSize baseSz = size(name);
	if (baseSz.isEmpty())
		return QPixmap();

	const int logicalW = (width > 0) ? width : baseSz.width();
	const int logicalH = (height > 0) ? height : baseSz.height();
	const int physW = qMax(1, qRound(logicalW * dpr));
	const int physH = qMax(1, qRound(logicalH * dpr));

	const PixmapKey key{ name, physW, physH, color.rgb(), bg.rgb(), disabled, blend };
	if (const QPixmap *cached = m_pixmapCache.object(key))
		return *cached;

	const QSharedPointer<const TemplateData> tmpl = getTemplate(name, physW, physH);
	if (!tmpl)
		return QPixmap();

	const QImage img = disabled
		? colorizeDisabled(*tmpl, color, bg, blend)
		: colorize(*tmpl, color, bg, blend);

	QPixmap result = QPixmap::fromImage(img);
	const int cost = qMax(1, result.width() * result.height() * 4);
	m_pixmapCache.insert(key, new QPixmap(result), cost);
	return result;
}

void
TilePainter::draw(QPainter *p, int x, int y, int width, int height,
				  const QColor &color, const QColor &bg,
				  bool disabled, PaintMode mode)
{
	if (!p)
		return;

	const bool swBlend = (mode != PaintFullBlend);
	const qreal dpr = effectiveDpr(p);

	unsigned int scaledColumns = 0, scaledRows = 0, lastScaledColumn = 0, lastScaledRow = 0;
	int scaleWidth = width, scaleHeight = height;

	for (unsigned int col = 0; col < columns(); ++col) {
		if (columnMode(col) != Fixed) {
			++scaledColumns;
			lastScaledColumn = col;
		} else {
			scaleWidth -= PixmapLoader::the().size(absTileName(col, 0)).width();
		}
	}

	for (unsigned int row = 0; row < rows(); ++row) {
		if (rowMode(row) != Fixed) {
			++scaledRows;
			lastScaledRow = row;
		} else {
			scaleHeight -= PixmapLoader::the().size(absTileName(0, row)).height();
		}
	}

	if (scaleWidth < 0)
		scaleWidth = 0;
	if (scaleHeight < 0)
		scaleHeight = 0;

	int ypos = y;
	if (scaleHeight && !scaledRows)
		ypos += scaleHeight / 2;

	for (unsigned int row = 0; row < rows(); ++row) {
		int xpos = x;
		if (scaleWidth && !scaledColumns)
			xpos += scaleWidth / 2;

		int h = (rowMode(row) == Fixed) ? 0 : scaleHeight / int(scaledRows);
		if (scaledRows && row == lastScaledRow)
			h += scaleHeight - (scaleHeight / int(scaledRows)) * int(scaledRows);

		const int realH = h ? h : PixmapLoader::the().size(absTileName(0, row)).height();
		if (rowMode(row) != Fixed && h == 0)
			continue;

		const bool tileY = (rowMode(row) == Tiled);

		for (unsigned int col = 0; col < columns(); ++col) {
			int w = (columnMode(col) == Fixed) ? 0 : scaleWidth / int(scaledColumns);
			const int tileId = absTileName(col, row);
			const QSize baseSz = PixmapLoader::the().size(tileId);
			const int tileW = baseSz.width();

			if (scaledColumns && col == lastScaledColumn)
				w += scaleWidth - (scaleWidth / int(scaledColumns)) * int(scaledColumns);

			const int realW = w ? w : tileW;
			if (columnMode(col) != Fixed && w == 0)
				continue;

			const bool tileX = (columnMode(col) == Tiled);

			if (tileW > 0 && realW > 0 && realH > 0) {
				const int reqW = tileX ? baseSz.width() : realW;
				const int reqH = tileY ? baseSz.height() : realH;
				const QPixmap pix = PixmapLoader::the().scaleRaw(tileId, reqW, reqH, dpr,
																 color, bg, disabled, swBlend);
				if (!pix.isNull()) {
					const QRectF srcRect(pix.rect());
					if (!tileX && !tileY) {
						p->drawPixmap(QRectF(xpos, ypos, realW, realH), pix, srcRect);
					} else if (tileX && !tileY) {
						p->save();
						p->setClipRect(QRectF(xpos, ypos, realW, realH), Qt::IntersectClip);
						const int stepX = qMax(1, baseSz.width());
						for (int tx = xpos; tx < xpos + realW; tx += stepX)
							p->drawPixmap(QRectF(tx, ypos, stepX, realH), pix, srcRect);
						p->restore();
					} else if (!tileX && tileY) {
						p->save();
						p->setClipRect(QRectF(xpos, ypos, realW, realH), Qt::IntersectClip);
						const int stepY = qMax(1, baseSz.height());
						for (int ty = ypos; ty < ypos + realH; ty += stepY)
							p->drawPixmap(QRectF(xpos, ty, realW, stepY), pix, srcRect);
						p->restore();
					} else {
						p->save();
						p->setClipRect(QRectF(xpos, ypos, realW, realH), Qt::IntersectClip);
						const int stepX = qMax(1, baseSz.width());
						const int stepY = qMax(1, baseSz.height());
						for (int ty = ypos; ty < ypos + realH; ty += stepY) {
							for (int tx = xpos; tx < xpos + realW; tx += stepX)
								p->drawPixmap(QRectF(tx, ty, stepX, stepY), pix, srcRect);
						}
						p->restore();
					}
				}
			}

			xpos += realW;
		}

		ypos += realH;
	}
}

RectTilePainter::RectTilePainter(int name,
								 bool scaleH, bool scaleV,
								 unsigned int columns, unsigned int rows)
	: TilePainter(name)
	, m_scaleH(scaleH)
	, m_scaleV(scaleV)
{
	m_columns = columns;
	m_rows = rows;

	const TileMode mh = m_scaleH ? Scaled : Tiled;
	const TileMode mv = m_scaleV ? Scaled : Tiled;
	for (int c = 0; c < 4; ++c) {
		colMde[c] = (c != 1) ? Fixed : mh;
		rowMde[c] = (c != 1) ? Fixed : mv;
	}
}

int
RectTilePainter::tileName(unsigned int column, unsigned int row) const
{
	return int(row * 3 + column);
}

ActiveTabPainter::ActiveTabPainter(bool bottom)
	: RectTilePainter(bottom ? keramik_tab_bottom_active : keramik_tab_top_active, false)
	, m_bottom(bottom)
{
	m_rows = 2;
	if (m_bottom) {
		rowMde[0] = rowMde[2] = rowMde[3] = Scaled;
		rowMde[1] = Fixed;
	} else {
		rowMde[0] = rowMde[2] = rowMde[3] = Fixed;
		rowMde[1] = Scaled;
	}
}

int
ActiveTabPainter::tileName(unsigned int column, unsigned int row) const
{
	if (m_bottom)
		return RectTilePainter::tileName(column, row + 1);
	return RectTilePainter::tileName(column, row);
}

InactiveTabPainter::InactiveTabPainter(bool first, bool last, bool bottom, bool reverse)
	: RectTilePainter(bottom ? keramik_tab_bottom_inactive : keramik_tab_top_inactive, false)
	, m_leftMost(reverse ? last : first)
	, m_bottom(bottom)
{
	m_rows = 2;
	if (m_bottom) {
		rowMde[0] = Scaled;
		rowMde[1] = Fixed;
	} else {
		rowMde[0] = Fixed;
		rowMde[1] = Scaled;
	}

	const bool rightMost = reverse ? first : last;
	m_columns = rightMost ? 3 : 2;
}

int
InactiveTabPainter::tileName(unsigned int column, unsigned int row) const
{
	if (column == 0 && !m_leftMost)
		return KeramikTileSeparator;
	if (m_bottom)
		return RectTilePainter::tileName(column, row + 1);
	return RectTilePainter::tileName(column, row);
}

ScrollBarPainter::ScrollBarPainter(int type, int count, bool horizontal)
	: TilePainter(name(horizontal))
	, m_type(type)
	, m_count(count)
	, m_horizontal(horizontal)
{
	for (int c = 0; c < 5; ++c) {
		colMde[c] = (!m_horizontal || !(c % 2)) ? Fixed : Tiled;
		rowMde[c] = (m_horizontal || !(c % 2)) ? Fixed : Tiled;
	}

	m_columns = m_horizontal ? unsigned(m_count) : 1;
	m_rows = m_horizontal ? 1 : unsigned(m_count);
}

int
ScrollBarPainter::name(bool horizontal)
{
	return horizontal ? keramik_scrollbar_hbar : keramik_scrollbar_vbar;
}

int
ScrollBarPainter::tileName(unsigned int column, unsigned int row) const
{
	unsigned int num = (column ? column : row) + 1;
	if (m_count == 5) {
		if (num == 3)
			num = 4;
		else if (num == 4)
			num = 2;
		else if (num == 5)
			num = 3;
	}

	return m_type + int(num - 1) * 16;
}

int
SpinBoxPainter::tileName(unsigned int column, unsigned int) const
{
	return int(column) + 1;
}
