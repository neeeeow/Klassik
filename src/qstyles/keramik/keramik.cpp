/*
   SPDX-FileCopyrightText: 2026-2027 neeeeow <https://github.com/neeeeow>

   SPDX-FileCopyrightText: 2002 Malte Starostik <malte@kde.org>
   SPDX-FileCopyrightText: 2002-2003 Maksim Orlovich <maksim@kde.org>
   SPDX-FileCopyrightText: 2001-2002 Karol Szwed <gallium@kde.org>
   SPDX-FileCopyrightText: 2001-2002 Fredrik Höglund <fredrik@kde.org>
   SPDX-FileCopyrightText: 2001 Martijn Klingens <klingens@kde.org>
   SPDX-FileCopyrightText: 2000 Daniel M. Duley <mosfet@kde.org>
   SPDX-FileCopyrightText: 2000 Dirk Mueller <mueller@kde.org>

   SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "keramik.h"
#include "bitmaps.h"
#include "colorutil.h"
#include "gradients.h"
#include "pixmaploader.h"

#include <climits>

#include <QApplication>
#include <QIcon>
#include <QPaintDevice>
#include <QStyleOption>
#include <QToolBar>
#include <QWidget>

#include <qdrawutil.h>
#define slots Q_SLOTS
#include <private/qcommonstyle_p.h>
#undef slots

#define loader PixmapLoader::the()

// constants used for calculating menu item geometry (from KDE 3 Keramik)
#define MENU_ITEM_FRAME 2
#define MENU_HMARGIN 6
#define MENU_VMARGIN 0
#define MENU_ARROW_HMARGIN 6
#define MENU_RIGHT_BORDER 12

#define SMALL_BUTTON_MAX_W 27
#define SMALL_BUTTON_MAX_H 20
#define TITLE_BAR_H 22

static qreal
getDpr(const QPainter *p)
{
	return (p && p->device()) ? p->device()->devicePixelRatio() : 1.0;
}

static qreal
getDpr(const QWidget *w)
{
	if (w)
		return w->devicePixelRatio();
	return qApp ? qApp->devicePixelRatio() : 1.0;
}

// Logical-pixel axis-aligned drawing helpers that scale solidly across fractional DPRs
static inline void
drawHLine(QPainter *p, int x1, int x2, int y, const QColor &c)
{
	if (x2 >= x1)
		p->fillRect(x1, y, x2 - x1 + 1, 1, c);
}

static inline void
drawVLine(QPainter *p, int x, int y1, int y2, const QColor &c)
{
	if (y2 >= y1)
		p->fillRect(x, y1, 1, y2 - y1 + 1, c);
}

static inline void
drawPixel(QPainter *p, int x, int y, const QColor &c)
{
	p->fillRect(x, y, 1, 1, c);
}

static inline void
drawFrameRect(QPainter *p, int x, int y, int w, int h, const QColor &c)
{
	if (w <= 0 || h <= 0)
		return;
	drawHLine(p, x, x + w - 1, y, c);
	drawHLine(p, x, x + w - 1, y + h - 1, c);
	drawVLine(p, x, y, y + h - 1, c);
	drawVLine(p, x + w - 1, y, y + h - 1, c);
}

static void
drawCoordSegments(QPainter *p, const qint32 *coords, int pointCount,
				  int dx, int dy, const QColor &c)
{
	for (int i = 0; i + 1 < pointCount; i += 2) {
		const int x1 = coords[i * 2] + dx;
		const int y1 = coords[i * 2 + 1] + dy;
		const int x2 = coords[(i + 1) * 2] + dx;
		const int y2 = coords[(i + 1) * 2 + 1] + dy;
		const int left = qMin(x1, x2);
		const int top = qMin(y1, y2);
		p->fillRect(left, top, qAbs(x2 - x1) + 1, qAbs(y2 - y1) + 1, c);
	}
}

static void
drawKeramikArrow(QPainter *p, const QPalette &pal, const QRect &r,
				 QStyle::PrimitiveElement pe, bool down, bool enabled)
{
	const qint32 *coords = nullptr;
	int count = 0;

	switch (pe) {
	case QStyle::PE_IndicatorArrowUp:
		coords = keramik_up_arrow;
		count = int(QCOORDARRLEN(keramik_up_arrow));
		break;
	case QStyle::PE_IndicatorArrowDown:
		coords = keramik_down_arrow;
		count = int(QCOORDARRLEN(keramik_down_arrow));
		break;
	case QStyle::PE_IndicatorArrowLeft:
		coords = keramik_left_arrow;
		count = int(QCOORDARRLEN(keramik_left_arrow));
		break;
	default:
		coords = keramik_right_arrow;
		count = int(QCOORDARRLEN(keramik_right_arrow));
		break;
	}

	if (enabled) {
		const int cx = r.x() + r.width() / 2 - 1;
		const int cy = r.y() + r.height() / 2;
		drawCoordSegments(p, coords, count, cx, cy,
						  down ? pal.button().color() : pal.buttonText().color());
	} else {
		const int cx = r.x() + r.width() / 2;
		const int cy = r.y() + r.height() / 2;
		drawCoordSegments(p, coords, count, cx, cy + 1, pal.light().color());
		drawCoordSegments(p, coords, count, cx - 1, cy, pal.mid().color());
	}
}

static const void *
styleTarget(const QStyleOption *opt, const QWidget *widget)
{
	return widget ? static_cast<const void *>(widget)
				  : static_cast<const void *>(opt->styleObject);
}

static int
progressFillLength(const QStyleOptionProgressBar *pb, int extent)
{
	const qint64 steps = qMax(Q_INT64_C(1), qint64(pb->maximum) - pb->minimum);
	const qint64 progress = qint64(qBound(pb->minimum, pb->progress, qMax(pb->minimum, pb->maximum))) - pb->minimum;
	return int(progress * extent / steps);
}

static bool
isSizeConstrainedCombo(const QStyleOptionComboBox *cb, const QWidget *widget)
{
	if (cb->rect.width() >= 80)
		return false;
	if (widget) {
		const int suggestedWidth = widget->sizeHint().width();
		if (cb->rect.width() - suggestedWidth < -5)
			return true;
	}
	return false;
}

struct ScrollBarLayout
{
	bool threeButton = false;
	int arrow1Len = 0;
	int arrow2Len = 0;
	int sub1Len = 0;
	int sub2Len = 0;
	int addLen = 0;
	int maxlen = 0;
	int sliderlen = 0;
	int sliderstart = 0;
};

static ScrollBarLayout
computeScrollBarLayout(const QStyle *proxy,
					   const QStyleOptionSlider *sb,
					   const QWidget *widget)
{
	ScrollBarLayout l;
	const QRect rect = sb->rect;
	const bool horizontal = (sb->orientation == Qt::Horizontal);
	const int totalLen = horizontal ? rect.width() : rect.height();

	if (proxy->styleHint(QStyle::SH_ScrollBar_Transient, sb, widget)) {
		l.maxlen = totalLen;
	} else {
		l.arrow1Len = horizontal
			? loader.size(keramik_scrollbar_hbar_arrow1).width()
			: loader.size(keramik_scrollbar_vbar_arrow1).height();
		l.arrow2Len = horizontal
			? loader.size(keramik_scrollbar_hbar_arrow2).width()
			: loader.size(keramik_scrollbar_vbar_arrow2).height();

		const int slidermin = qMax(0, proxy->pixelMetric(QStyle::PM_ScrollBarSliderMin, sb, widget));
		if (totalLen >= l.arrow1Len + l.arrow2Len + qMax(1, slidermin)) {
			l.threeButton = true;
			l.sub1Len = l.arrow1Len;
			l.sub2Len = l.arrow2Len / 2;
			l.addLen = l.arrow2Len - l.sub2Len;
			l.maxlen = totalLen - l.arrow1Len - l.arrow2Len;
		} else if (totalLen >= l.arrow1Len * 2) {
			l.sub1Len = l.arrow1Len;
			l.addLen = l.arrow1Len;
			l.maxlen = totalLen - l.sub1Len - l.addLen;
		} else {
			l.sub1Len = totalLen / 2;
			l.addLen = totalLen - l.sub1Len;
		}
	}

	if (l.maxlen > 0) {
		if (sb->maximum > sb->minimum) {
			const qint64 range = qint64(sb->maximum) - sb->minimum;
			const qint64 pageStep = qMax<qint64>(0, sb->pageStep);
			l.sliderlen = int((pageStep * l.maxlen) / qMax<qint64>(1, range + pageStep));

			const int slidermin = qMax(0, proxy->pixelMetric(QStyle::PM_ScrollBarSliderMin, sb, widget));
			if (l.sliderlen < slidermin || range > INT_MAX / 2)
				l.sliderlen = slidermin;
			if (l.sliderlen > l.maxlen)
				l.sliderlen = l.maxlen;
		} else {
			l.sliderlen = l.maxlen;
		}
	}

	l.sliderstart = l.sub1Len + (l.maxlen > l.sliderlen
		? QStyle::sliderPositionFromValue(sb->minimum, sb->maximum, sb->sliderPosition,
										  l.maxlen - l.sliderlen, sb->upsideDown)
		: 0);

	return l;
}

static QRect
scrollBarSlice(const QStyleOptionSlider *sb, int offset, int len)
{
	if (len <= 0)
		return QRect();
	const QRect rect = sb->rect;
	const bool horizontal = (sb->orientation == Qt::Horizontal);
	const QRect r = horizontal
		? QRect(rect.x() + offset, rect.y(), len, rect.height())
		: QRect(rect.x(), rect.y() + offset, rect.width(), len);
	return (sb->direction == Qt::RightToLeft)
		? QStyle::visualRect(sb->direction, rect, r) : r;
}

static void
renderToolbarEntryBackground(QPainter *paint, const QToolBar *parent,
							 const QRect &r, const QPalette &pal, bool horiz)
{
	int toolWidth, toolHeight;
	if (parent) {
		toolWidth = parent->width();
		toolHeight = parent->height();
	} else {
		toolWidth = r.width() + 2;
		toolHeight = r.height() + 2;
	}

	const int xoff = horiz ? 0 : (toolWidth - r.width()) / 2;
	const int yoff = horiz ? (toolHeight - r.height()) / 2 : 0;

	GradientPainter::renderGradient(paint, r, pal.button().color(),
									horiz, false,
									xoff, yoff, toolWidth, toolHeight);
}

QStyle *
KeramikStylePlugin::create(const QString &key)
{
	if (key.compare(QStringLiteral("Keramik"), Qt::CaseInsensitive) == 0)
		return new KeramikStyle();
	return nullptr;
}

KeramikStyle::KeramikStyle()
	: QCommonStyle()
{
	PixmapLoader::ref();
}

KeramikStyle::~KeramikStyle()
{
	PixmapLoader::deref();
}

void
KeramikStyle::polish(QWidget *widget)
{
	if (widget) {
		if (widget->inherits("QAbstractButton") ||
			widget->inherits("QComboBox") ||
			widget->inherits("QAbstractSpinBox"))
			widget->setAttribute(Qt::WA_Hover, true);

		if (widget->inherits("QAbstractSlider")) {
			widget->setMouseTracking(true);
			widget->setAttribute(Qt::WA_Hover, true);
		}
	}

	QCommonStyle::polish(widget);
}

void
KeramikStyle::unpolish(QWidget *widget)
{
	if (widget) {
		if (widget->inherits("QAbstractButton") ||
			widget->inherits("QComboBox") ||
			widget->inherits("QAbstractSpinBox") ||
			widget->inherits("QAbstractSlider"))
			widget->setAttribute(Qt::WA_Hover, false);
	}

	QCommonStyle::unpolish(widget);
}

void
KeramikStyle::polish(QPalette &pal)
{
	loader.clear();
	QCommonStyle::polish(pal);
}

QPixmap
KeramikStyle::standardPixmap(StandardPixmap sp, const QStyleOption *opt,
							 const QWidget *widget) const
{
	const qreal dpr = getDpr(widget);
	switch (sp) {
	case SP_TitleBarMinButton:
		return loader.pixmap(keramik_title_iconify, Qt::black, Qt::black, false, false, dpr);
	case SP_TitleBarMaxButton:
		return loader.pixmap(keramik_title_maximize, Qt::black, Qt::black, false, false, dpr);
	case SP_TitleBarCloseButton:
		if (widget && widget->inherits("QDockWidget"))
			return loader.pixmap(keramik_title_close_tiny, Qt::black, Qt::black, false, false, dpr);
		return loader.pixmap(keramik_title_close, Qt::black, Qt::black, false, false, dpr);
	case SP_DockWidgetCloseButton:
		return loader.pixmap(keramik_title_close_tiny, Qt::black, Qt::black, false, false, dpr);
	case SP_TitleBarNormalButton:
		return loader.pixmap(keramik_title_restore, Qt::black, Qt::black, false, false, dpr);
	default:
		break;
	}

	return QCommonStyle::standardPixmap(sp, opt, widget);
}

QIcon
KeramikStyle::standardIcon(StandardPixmap sp, const QStyleOption *opt,
						   const QWidget *widget) const
{
	switch (sp) {
	case SP_TitleBarMinButton:
		return QIcon(QStringLiteral(":/klassik/keramik/pics/title-iconify.svg"));
	case SP_TitleBarMaxButton:
		return QIcon(QStringLiteral(":/klassik/keramik/pics/title-maximize.svg"));
	case SP_TitleBarCloseButton:
		if (widget && widget->inherits("QDockWidget"))
			return QIcon(QStringLiteral(":/klassik/keramik/pics/title-close-tiny.svg"));
		return QIcon(QStringLiteral(":/klassik/keramik/pics/title-close.svg"));
	case SP_DockWidgetCloseButton:
		return QIcon(QStringLiteral(":/klassik/keramik/pics/title-close-tiny.svg"));
	case SP_TitleBarNormalButton:
		return QIcon(QStringLiteral(":/klassik/keramik/pics/title-restore.svg"));
	default:
		break;
	}

	return QCommonStyle::standardIcon(sp, opt, widget);
}

void
KeramikStyle::drawPrimitive(PrimitiveElement pe, const QStyleOption *opt,
							QPainter *p, const QWidget *widget) const
{
	if (!p || !opt)
		return;

	const bool down     = opt->state & State_Sunken;
	const bool on       = opt->state & State_On;
	const bool disabled = !(opt->state & State_Enabled);

	int x, y, w, h;
	opt->rect.getRect(&x, &y, &w, &h);
	const int x2 = x + w - 1;
	const int y2 = y + h - 1;

	switch (pe) {
	// BUTTONS
	// -------------------------------------------------------------------
	case PE_FrameDefaultButton: {
		// Handled directly inside PE_PanelButtonCommand using keramik_pushbutton_default*
		break;
	}

	case PE_IndicatorButtonDropDown:
	case PE_PanelButtonTool: {
		if (opt->rect.isEmpty())
			break;

		if (m_titleBarMode != TitleBarNone) {
			QRect nr;
			if (m_titleBarMode == TitleBarMaximized) {
				nr = QRect(x, y, w - 1, h);
			} else {
				const int offX = (w - 15) / 2;
				int offY = (h - 15) / 2;
				if (down)
					offY += 1;
				nr = QRect(x + offX, y + offY, 15, 15);
			}

			ScaledPainter(down ? keramik_titlebutton_pressed : keramik_titlebutton,
								   ScaledPainter::Both)
				.draw(p, nr, opt->palette.button().color(), opt->palette.window().color(),
					  disabled, TilePainter::PaintFullBlend);
			break;
		}

		if (on) {
			RectTilePainter(keramik_toolbar_clk)
				.draw(p, opt->rect, opt->palette.button().color(), opt->palette.window().color(),
					  disabled, TilePainter::PaintFullBlend);
			drawHLine(p, x, x2, y, opt->palette.dark().color());
			drawVLine(p, x, y, y2, opt->palette.dark().color());
		} else if (down) {
			RectTilePainter(keramik_toolbar_clk)
				.draw(p, opt->rect, opt->palette.button().color(), opt->palette.window().color(),
					  disabled, TilePainter::PaintFullBlend);
		} else {
			const QColor baseColor = (opt->state & State_MouseOver)
				? ColorUtil::lighten(opt->palette.button().color(), 115)
				: opt->palette.button().color();
			GradientPainter::renderGradient(p, opt->rect, baseColor,
													 opt->state & State_Horizontal, false);

			const QColor borderDark = opt->palette.button().color().lighter(70);
			drawHLine(p, x, x2 - 1, y, borderDark);
			drawVLine(p, x, y, y2 - 1, borderDark);
			drawHLine(p, x + 2, x2 - 1, y2 - 1, borderDark);
			drawVLine(p, x2 - 1, y + 2, y2 - 2, borderDark);

			const QColor borderLight = ColorUtil::lighten(opt->palette.button().color(), 115);
			drawHLine(p, x + 1, x2 - 1, y + 1, borderLight);
			drawVLine(p, x + 1, y + 1, y2, borderLight);
			drawHLine(p, x, x2, y2, borderLight);
			drawVLine(p, x2, y, y2, borderLight);
		}
		break;
	}

	// PUSH BUTTON
	// -------------------------------------------------------------------
	case PE_PanelButtonCommand: {
		if (opt->rect.isEmpty())
			break;

		const QStyleOptionButton *btn = qstyleoption_cast<const QStyleOptionButton *>(opt);
		const bool sunken = on || down;
		const bool isDefault = btn && (btn->features & QStyleOptionButton::DefaultButton);
		const bool flat = (btn && (btn->features & QStyleOptionButton::Flat))
			|| (!(opt->state & (State_Raised | State_Sunken)) && !isDefault);
		const bool hovered = !disabled && (opt->state & State_MouseOver);

		if (isDefault && !flat) {
			int id = sunken ? keramik_pushbutton_default_pressed : keramik_pushbutton_default;
			if (hovered && id == keramik_pushbutton_default)
				id = keramik_pushbutton_default_hov;

			RectTilePainter(id, false)
				.draw(p, opt->rect, opt->palette.button().color(), opt->palette.window().color(),
					  disabled, TilePainter::PaintFullBlend);
			break;
		}

		int name;
		if (w <= SMALL_BUTTON_MAX_W || h <= SMALL_BUTTON_MAX_H || m_forceSmallMode) {
			name = sunken ? keramik_pushbutton_small_pressed : keramik_pushbutton_small;
			m_forceSmallMode = false;
		} else {
			name = sunken ? keramik_pushbutton_pressed : keramik_pushbutton;
		}

		if (hovered && name == keramik_pushbutton)
			name = keramik_pushbutton_hov;

		if (!flat) {
			RectTilePainter(name, false)
				.draw(p, opt->rect, opt->palette.button().color(), opt->palette.window().color(),
					  disabled, TilePainter::PaintFullBlend);
		} else {
			ScaledPainter(name + KeramikTileCC, ScaledPainter::Vertical)
				.draw(p, opt->rect, opt->palette.button().color(), opt->palette.window().color(),
					  disabled, TilePainter::PaintFullBlend);

			drawFrameRect(p, x, y, w, h, opt->palette.button().color().lighter(75));
		}
		break;
	}

	// BEVELS
	// -------------------------------------------------------------------
	case PE_PanelButtonBevel: {
		if (opt->rect.isEmpty())
			break;

		const bool sunken = on || down;

		// Outer frame
		drawFrameRect(p, x, y, w, h, opt->palette.shadow().color());

		// Bevel
		const QColor tl = sunken ? opt->palette.mid().color() : opt->palette.light().color();
		const QColor br = sunken ? opt->palette.light().color() : opt->palette.mid().color();
		drawHLine(p, x + 1, x2 - 1, y + 1, tl);
		drawVLine(p, x + 1, y + 1, y2 - 1, tl);
		drawHLine(p, x + 2, x2 - 1, y2 - 1, br);
		drawVLine(p, x2 - 1, y + 2, y2 - 1, br);

		if (w > 4 && h > 4) {
			if (sunken)
				p->fillRect(x + 2, y + 2, w - 4, h - 4, opt->palette.button());
			else
				GradientPainter::renderGradient(p, QRect(x + 2, y + 2, w - 4, h - 4),
														 opt->palette.button().color(),
														 opt->state & State_Horizontal);
		}
		break;
	}

	// CHECKBOX (indicator)
	// -------------------------------------------------------------------
	case PE_IndicatorCheckBox: {
		if (opt->rect.isEmpty())
			break;

		int id;
		if (opt->state & State_On)
			id = keramik_checkbox_on;
		else if (opt->state & State_Off)
			id = keramik_checkbox_off;
		else
			id = keramik_checkbox_tri;

		ScaledPainter(id)
			.draw(p, opt->rect, opt->palette.button().color(), opt->palette.window().color(),
				  disabled, TilePainter::PaintFullBlend);
		break;
	}

	// RADIOBUTTON (exclusive indicator)
	// -------------------------------------------------------------------
	case PE_IndicatorRadioButton: {
		if (opt->rect.isEmpty())
			break;

		ScaledPainter(on ? keramik_radiobutton_on : keramik_radiobutton_off)
			.draw(p, opt->rect, opt->palette.button().color(), opt->palette.window().color(),
				  disabled, TilePainter::PaintFullBlend);
		break;
	}

	// FOCUS RECT
	// -------------------------------------------------------------------
	case PE_FrameFocusRect: {
		const QStyleOptionFocusRect *fropt = qstyleoption_cast<const QStyleOptionFocusRect *>(opt);
		if (!fropt || fropt->rect.isEmpty())
			break;

		p->save();
		const QRect r = fropt->rect;
		p->setBackgroundMode(Qt::TransparentMode);
		QColor bgCol = fropt->backgroundColor;
		if (!bgCol.isValid())
			bgCol = p->background().color();
		const QColor patternCol((bgCol.red() ^ 0xff) & 0xff,
								(bgCol.green() ^ 0xff) & 0xff,
								(bgCol.blue() ^ 0xff) & 0xff);
		p->setBrush(QBrush(patternCol, Qt::Dense4Pattern));
		p->setBrushOrigin(r.topLeft());
		p->setPen(Qt::NoPen);
		p->drawRect(r.left(), r.top(), r.width(), 1);
		p->drawRect(r.left(), r.bottom(), r.width(), 1);
		p->drawRect(r.left(), r.top(), 1, r.height());
		p->drawRect(r.right(), r.top(), 1, r.height());
		p->restore();
		break;
	}

	// LINE EDIT FRAME / PANEL
	// -------------------------------------------------------------------
	case PE_FrameLineEdit: {
		if (opt->rect.isEmpty())
			break;

		const QStyleOptionFrame *fopt = qstyleoption_cast<const QStyleOptionFrame *>(opt);
		const int lw = fopt ? fopt->lineWidth : proxy()->pixelMetric(PM_DefaultFrameWidth, opt, widget);
		if (lw <= 0)
			break;

		if (lw == 1) {
			drawHLine(p, x, x2, y, opt->palette.dark().color());
			drawVLine(p, x, y, y2, opt->palette.dark().color());

			const QColor lightDark = opt->palette.light().color().darker(110);
			drawVLine(p, x2, y, y2, lightDark);
			drawHLine(p, x, x2, y2, lightDark);
		} else {
			drawHLine(p, x, x2, y, opt->palette.dark().color());
			drawVLine(p, x, y, y2, opt->palette.dark().color());
			drawHLine(p, x + 1, x2, y + 1, opt->palette.mid().color());
			drawVLine(p, x + 1, y + 1, y2, opt->palette.mid().color());
			drawVLine(p, x2, y, y2, opt->palette.light().color());
			drawHLine(p, x, x2, y2, opt->palette.light().color());

			const QColor lightDark = opt->palette.light().color().darker(110);
			drawVLine(p, x2 - 1, y + 1, y2 - 1, lightDark);
			drawHLine(p, x + 1, x2 - 1, y2 - 1, lightDark);
		}
		break;
	}

	case PE_PanelLineEdit: {
		const QStyleOptionFrame *lineedit = qstyleoption_cast<const QStyleOptionFrame *>(opt);
		if (!lineedit)
			break;

		p->fillRect(lineedit->rect, lineedit->palette.base());
		if (lineedit->lineWidth > 0)
			proxy()->drawPrimitive(PE_FrameLineEdit, lineedit, p, widget);
		break;
	}

	// DOCKWINDOW / SPLITTER HANDLES
	// -------------------------------------------------------------------
	case PE_IndicatorDockWidgetResizeHandle: {
		if (opt->rect.isEmpty())
			break;

		drawFrameRect(p, x, y, w, h, opt->palette.dark().color());
		const QColor win = opt->palette.window().color();
		drawPixel(p, x, y, win);
		drawPixel(p, x2, y, win);
		drawPixel(p, x, y2, win);
		drawPixel(p, x2, y2, win);

		drawVLine(p, x + 1, y + 1, y2 - 1, opt->palette.light().color());
		drawHLine(p, x + 1, x2 - 1, y + 1, opt->palette.light().color());
		drawVLine(p, x + 2, y + 2, y2 - 2, opt->palette.midlight().color());
		drawHLine(p, x + 2, x2 - 2, y + 2, opt->palette.midlight().color());
		drawVLine(p, x2 - 1, y + 1, y2 - 1, opt->palette.mid().color());
		drawHLine(p, x + 1, x2 - 1, y2 - 1, opt->palette.mid().color());

		if (w > 5 && h > 5)
			p->fillRect(x + 3, y + 3, w - 5, h - 5, opt->palette.window());
		break;
	}

	// GENERAL PANELS / FRAMES
	// -------------------------------------------------------------------
	case PE_Frame: {
		if (widget && widget->inherits("QComboBoxPrivateContainer")) {
			RectTilePainter(keramik_combobox_list, false, false)
				.draw(p, opt->rect, opt->palette.button().color(), opt->palette.window().color());
			break;
		}
		Q_FALLTHROUGH();
	}
	case PE_FrameMenu:
	case PE_FrameWindow:
	case PE_FrameDockWidget: {
		const QStyleOptionFrame *fopt = qstyleoption_cast<const QStyleOptionFrame *>(opt);
		const int lw = (!fopt || pe == PE_Frame)
			? proxy()->pixelMetric(PM_DefaultFrameWidth, opt, widget)
			: fopt->lineWidth;
		if (lw == 2) {
			if (opt->rect.isEmpty())
				break;

			drawHLine(p, x, x2, y2, down ? opt->palette.light().color() : opt->palette.dark().color());
			drawVLine(p, x2, y, y2, down ? opt->palette.light().color() : opt->palette.dark().color());
			drawHLine(p, x, x2, y, down ? opt->palette.mid().color() : opt->palette.light().color());
			drawVLine(p, x, y, y2, down ? opt->palette.mid().color() : opt->palette.light().color());
			drawHLine(p, x + 1, x2 - 1, y2 - 1, down ? opt->palette.midlight().color() : opt->palette.mid().color());
			drawVLine(p, x2 - 1, y + 1, y2 - 1, down ? opt->palette.midlight().color() : opt->palette.mid().color());
			drawHLine(p, x + 1, x2 - 1, y + 1, down ? opt->palette.dark().color() : opt->palette.midlight().color());
			drawVLine(p, x + 1, y + 1, y2 - 1, down ? opt->palette.dark().color() : opt->palette.midlight().color());
		} else {
			QCommonStyle::drawPrimitive(pe, opt, p, widget);
		}
		break;
	}

	case PE_FrameTabWidget: {
		if (opt->rect.isEmpty())
			break;
		qDrawShadePanel(p, opt->rect, opt->palette, false,
						proxy()->pixelMetric(PM_DefaultFrameWidth, opt, widget));
		break;
	}

	case PE_FrameTabBarBase: {
		const QStyleOptionTabBarBase *tbb = qstyleoption_cast<const QStyleOptionTabBarBase *>(opt);
		if (!tbb || tbb->rect.isEmpty())
			break;

		switch (tbb->shape) {
		case QTabBar::RoundedNorth:
		case QTabBar::TriangularNorth:
			drawHLine(p, tbb->rect.left(), tbb->rect.right(), tbb->rect.top(),
					  tbb->palette.light().color());
			break;
		case QTabBar::RoundedSouth:
		case QTabBar::TriangularSouth:
			drawHLine(p, tbb->rect.left(), tbb->rect.right(), tbb->rect.bottom(),
					  tbb->palette.dark().color());
			break;
		case QTabBar::RoundedWest:
		case QTabBar::TriangularWest:
			drawVLine(p, tbb->rect.left(), tbb->rect.top(), tbb->rect.bottom(),
					  tbb->palette.light().color());
			break;
		case QTabBar::RoundedEast:
		case QTabBar::TriangularEast:
			drawVLine(p, tbb->rect.right(), tbb->rect.top(), tbb->rect.bottom(),
					  tbb->palette.dark().color());
			break;
		}
		break;
	}

	case PE_PanelMenu: {
		if (opt->rect.isEmpty())
			break;
		p->fillRect(opt->rect, opt->palette.window().color().lighter(105));
		break;
	}

	// MENU / TOOLBAR PANEL
	// -------------------------------------------------------------------
	case PE_PanelMenuBar: {
		if (opt->rect.isEmpty())
			break;

		GradientPainter::renderGradient(p, opt->rect, opt->palette.button().color(), true, true);

		const QStyleOptionFrame *fopt = qstyleoption_cast<const QStyleOptionFrame *>(opt);
		const int lw = fopt ? fopt->lineWidth : proxy()->pixelMetric(PM_MenuBarPanelWidth, opt, widget);
		if (lw > 0)
			drawVLine(p, x2, y, y2, opt->palette.mid().color());
		break;
	}

	case PE_PanelToolBar: {
		if (opt->rect.isEmpty())
			break;

		const QStyleOptionToolBar *tbopt = qstyleoption_cast<const QStyleOptionToolBar *>(opt);
		const bool horiz = tbopt ? bool(tbopt->state & State_Horizontal) : (w > h);
		const int lw = tbopt ? tbopt->lineWidth : proxy()->pixelMetric(PM_ToolBarFrameWidth, opt, widget);

		GradientPainter::renderGradient(p, opt->rect, opt->palette.button().color(), horiz, false);

		if (lw > 0) {
			const QColor gradTop = ColorUtil::lighten(opt->palette.button().color(), 110);
			const QColor gradBot = ColorUtil::lighten(opt->palette.button().color(), 109);
			if (horiz) {
				drawHLine(p, x, x2, y, gradTop);
				drawHLine(p, x, x2, y2, gradBot);
				drawVLine(p, x2, y, y2, opt->palette.mid().color());
			} else {
				drawVLine(p, x, y, y2, gradTop);
				drawVLine(p, x2, y, y2, gradBot);
				drawHLine(p, x, x2, y2, opt->palette.mid().color());
			}
		}
		break;
	}

	// TOOLBAR SEPARATOR
	// -------------------------------------------------------------------
	case PE_IndicatorToolBarSeparator: {
		if (opt->rect.isEmpty())
			break;

		const QToolBar *parent = widget ? qobject_cast<const QToolBar *>(widget->parentWidget()) : nullptr;
		const bool horiz = opt->state & State_Horizontal;
		renderToolbarEntryBackground(p, parent, opt->rect, opt->palette, horiz);

		if (!horiz) {
			const int my = y + h / 2;
			drawHLine(p, x + 4, x2 - 4, my - 1, opt->palette.mid().color());
			drawHLine(p, x + 4, x2 - 4, my, opt->palette.light().color());
		} else {
			const int mx = x + w / 2;
			drawVLine(p, mx - 1, y + 4, y2 - 4, opt->palette.mid().color());
			drawVLine(p, mx, y + 4, y2 - 4, opt->palette.light().color());
		}
		break;
	}

	// TOOLBAR HANDLE
	// -------------------------------------------------------------------
	case PE_IndicatorToolBarHandle: {
		if (opt->rect.isEmpty())
			break;

		const QToolBar *parent = widget ? qobject_cast<const QToolBar *>(widget->parentWidget()) : nullptr;
		const bool horiz = opt->state & State_Horizontal;
		renderToolbarEntryBackground(p, parent, opt->rect, opt->palette, horiz);

		if (horiz) {
			const int sx = x + (w - 6) / 2;
			drawVLine(p, sx,     y + 4, y2 - 4, opt->palette.light().color());
			drawVLine(p, sx + 2, y + 4, y2 - 4, opt->palette.light().color());
			drawVLine(p, sx + 4, y + 4, y2 - 4, opt->palette.light().color());

			drawVLine(p, sx + 1, y + 4, y2 - 4, opt->palette.mid().color());
			drawVLine(p, sx + 3, y + 4, y2 - 4, opt->palette.mid().color());
			drawVLine(p, sx + 5, y + 4, y2 - 4, opt->palette.mid().color());
		} else {
			const int sy = y + (h - 6) / 2;
			drawHLine(p, x + 4, x2 - 4, sy,     opt->palette.light().color());
			drawHLine(p, x + 4, x2 - 4, sy + 2, opt->palette.light().color());
			drawHLine(p, x + 4, x2 - 4, sy + 4, opt->palette.light().color());

			drawHLine(p, x + 4, x2 - 4, sy + 1, opt->palette.mid().color());
			drawHLine(p, x + 4, x2 - 4, sy + 3, opt->palette.mid().color());
			drawHLine(p, x + 4, x2 - 4, sy + 5, opt->palette.mid().color());
		}
		break;
	}

	// HEADER ARROW
	// -------------------------------------------------------------------
	case PE_IndicatorHeaderArrow: {
		const QStyleOptionHeader *hdr = qstyleoption_cast<const QStyleOptionHeader *>(opt);
		if (!hdr || hdr->sortIndicator == QStyleOptionHeader::None)
			break;

		QStyleOption arrow(*hdr);
		arrow.state |= State_Enabled;
		proxy()->drawPrimitive(hdr->sortIndicator == QStyleOptionHeader::SortUp
								   ? PE_IndicatorArrowUp : PE_IndicatorArrowDown,
							   &arrow, p, widget);
		break;
	}

	// ARROWS
	// -------------------------------------------------------------------
	case PE_IndicatorArrowUp:
	case PE_IndicatorArrowDown:
	case PE_IndicatorArrowLeft:
	case PE_IndicatorArrowRight: {
		if (opt->rect.isEmpty())
			break;

		const qint32 *coords = nullptr;
		int count = 0;

		switch (pe) {
		case PE_IndicatorArrowUp:
			coords = u_arrow;
			count = int(QCOORDARRLEN(u_arrow));
			break;
		case PE_IndicatorArrowDown:
			coords = d_arrow;
			count = int(QCOORDARRLEN(d_arrow));
			break;
		case PE_IndicatorArrowLeft:
			coords = l_arrow;
			count = int(QCOORDARRLEN(l_arrow));
			break;
		default:
			coords = r_arrow;
			count = int(QCOORDARRLEN(r_arrow));
			break;
		}

		int cx = x + w / 2;
		int cy = y + h / 2;
		if (down) {
			cx += proxy()->pixelMetric(PM_ButtonShiftHorizontal, opt, widget);
			cy += proxy()->pixelMetric(PM_ButtonShiftVertical, opt, widget);
		}

		if (opt->state & State_Enabled) {
			drawCoordSegments(p, coords, count, cx, cy, opt->palette.buttonText().color());
		} else {
			drawCoordSegments(p, coords, count, cx + 1, cy + 1, opt->palette.light().color());
			drawCoordSegments(p, coords, count, cx, cy, opt->palette.mid().color());
		}
		break;
	}

	default: {
		QCommonStyle::drawPrimitive(pe, opt, p, widget);
		break;
	}
	}
}

void
KeramikStyle::drawControl(ControlElement control, const QStyleOption *opt,
						  QPainter *p, const QWidget *widget) const
{
	if (!p || !opt)
		return;

	const bool down     = opt->state & State_Sunken;
	const bool disabled = !(opt->state & State_Enabled);

	int x, y, w, h;
	opt->rect.getRect(&x, &y, &w, &h);

	switch (control) {
	// HEADER SECTION
	// -------------------------------------------------------------------
	case CE_HeaderSection: {
		if (opt->rect.isEmpty())
			break;

		RectTilePainter(down ? keramik_listview_pressed : keramik_listview, false)
			.draw(p, opt->rect, opt->palette.button().color(), opt->palette.window().color());
		break;
	}

	// SCROLLBAR
	// -------------------------------------------------------------------
	case CE_ScrollBarSlider: {
		if (opt->rect.isEmpty())
			break;

		const bool horizontal = opt->state & State_Horizontal;
		const bool active = !disabled && (opt->state & (State_Sunken | State_MouseOver));
		unsigned int count = 3;

		if (horizontal) {
			if (w > (loader.size(keramik_scrollbar_hbar + KeramikSlider1).width() +
					 loader.size(keramik_scrollbar_hbar + KeramikSlider4).width() +
					 loader.size(keramik_scrollbar_hbar + KeramikSlider3).width() + 2))
				count = 5;
		} else {
			if (h > (loader.size(keramik_scrollbar_vbar + KeramikSlider1).height() +
					 loader.size(keramik_scrollbar_vbar + KeramikSlider4).height() +
					 loader.size(keramik_scrollbar_vbar + KeramikSlider3).height() + 2))
				count = 5;
		}

		QColor col = m_customScrollMode
			? opt->palette.button().color()
			: opt->palette.highlight().color();

		if (active)
			col = ColorUtil::lighten(col, 110);

		ScrollBarPainter(KeramikSlider1, int(count), horizontal)
			.draw(p, opt->rect, col, opt->palette.window().color(), false);
		break;
	}

	case CE_ScrollBarSubPage:
	case CE_ScrollBarAddPage: {
		if (opt->rect.isEmpty())
			break;

		const bool horizontal = opt->state & State_Horizontal;
		ScrollBarPainter(KeramikGroove1, 2, horizontal)
			.draw(p, opt->rect, opt->palette.button().color(), opt->palette.window().color(), disabled);
		break;
	}

	case CE_ScrollBarAddLine: {
		if (opt->rect.isEmpty())
			break;

		const bool horizontal = opt->state & State_Horizontal;
		const bool reverse = (opt->direction == Qt::RightToLeft);
		const QColor col = down ? opt->palette.buttonText().color() : opt->palette.button().color();

		if (horizontal) {
			const int doubleW = loader.size(keramik_scrollbar_hbar_arrow2).width();
			if (w >= doubleW) {
				CenteredPainter(keramik_scrollbar_hbar_arrow2)
					.draw(p, opt->rect, col, opt->palette.window().color(), disabled);

				drawVLine(p, x + w / 2 - 1, y + h / 2 - 3, y + h / 2 + 3, opt->palette.buttonText().color());

				drawKeramikArrow(p, opt->palette, QRect(x, y, w / 2, h),
								 PE_IndicatorArrowLeft, down, !disabled);
				drawKeramikArrow(p, opt->palette, QRect(x + w / 2, y, w - w / 2, h),
								 PE_IndicatorArrowRight, down, !disabled);
			} else {
				ScaledPainter(keramik_scrollbar_hbar_arrow1)
					.draw(p, opt->rect, col, opt->palette.window().color(), disabled);
				drawKeramikArrow(p, opt->palette, opt->rect,
								 reverse ? PE_IndicatorArrowLeft : PE_IndicatorArrowRight,
								 down, !disabled);
			}
		} else {
			const int doubleH = loader.size(keramik_scrollbar_vbar_arrow2).height();
			if (h >= doubleH) {
				CenteredPainter(keramik_scrollbar_vbar_arrow2)
					.draw(p, opt->rect, col, opt->palette.window().color(), disabled);

				drawHLine(p, x + w / 2 - 4, x + w / 2 + 2, y + h / 2, opt->palette.buttonText().color());

				drawKeramikArrow(p, opt->palette, QRect(x, y, w, h / 2),
								 PE_IndicatorArrowUp, down, !disabled);
				drawKeramikArrow(p, opt->palette, QRect(x, y + h / 2, w, h - h / 2),
								 PE_IndicatorArrowDown, down, !disabled);
			} else {
				ScaledPainter(keramik_scrollbar_vbar_arrow1)
					.draw(p, opt->rect, col, opt->palette.window().color(), disabled);
				drawKeramikArrow(p, opt->palette, opt->rect,
								 PE_IndicatorArrowDown, down, !disabled);
			}
		}
		break;
	}

	case CE_ScrollBarSubLine: {
		if (opt->rect.isEmpty())
			break;

		const bool horizontal = opt->state & State_Horizontal;
		const bool reverse = (opt->direction == Qt::RightToLeft);
		const QColor col = down ? opt->palette.buttonText().color() : opt->palette.button().color();

		if (horizontal) {
			const int singleW = loader.size(keramik_scrollbar_hbar_arrow1).width();
			if (w >= singleW)
				CenteredPainter(keramik_scrollbar_hbar_arrow1)
					.draw(p, opt->rect, col, opt->palette.window().color(), disabled);
			else
				ScaledPainter(keramik_scrollbar_hbar_arrow1)
					.draw(p, opt->rect, col, opt->palette.window().color(), disabled);
			drawKeramikArrow(p, opt->palette, opt->rect,
							 reverse ? PE_IndicatorArrowRight : PE_IndicatorArrowLeft,
							 down, !disabled);
		} else {
			const int singleH = loader.size(keramik_scrollbar_vbar_arrow1).height();
			if (h >= singleH)
				CenteredPainter(keramik_scrollbar_vbar_arrow1)
					.draw(p, opt->rect, col, opt->palette.window().color(), disabled);
			else
				ScaledPainter(keramik_scrollbar_vbar_arrow1)
					.draw(p, opt->rect, col, opt->palette.window().color(), disabled);
			drawKeramikArrow(p, opt->palette, opt->rect,
							 PE_IndicatorArrowUp, down, !disabled);
		}
		break;
	}

	// TOOLBAR
	// -------------------------------------------------------------------
	case CE_ToolBar: {
		proxy()->drawPrimitive(PE_PanelToolBar, opt, p, widget);
		break;
	}

	// SPLITTER HANDLE
	// -------------------------------------------------------------------
	case CE_Splitter: {
		proxy()->drawPrimitive(PE_IndicatorDockWidgetResizeHandle, opt, p, widget);
		break;
	}

	// PUSHBUTTON BEVEL
	// -------------------------------------------------------------------
	case CE_PushButtonBevel: {
		const QStyleOptionButton *btn = qstyleoption_cast<const QStyleOptionButton *>(opt);
		if (!btn)
			break;

		if (!(btn->features & QStyleOptionButton::Flat)
			|| (btn->state & (State_Sunken | State_On | State_MouseOver))) {
			proxy()->drawPrimitive(PE_PanelButtonCommand, btn, p, widget);
		}
		break;
	}

	// PUSHBUTTON LABEL
	// -------------------------------------------------------------------
	case CE_PushButtonLabel: {
		const QStyleOptionButton *button = qstyleoption_cast<const QStyleOptionButton *>(opt);
		if (!button)
			break;

		const bool active = button->state & (State_On | State_Sunken);
		const bool enabled = button->state & State_Enabled;
		bool cornArrow = false;

		if (active) {
			x += proxy()->pixelMetric(PM_ButtonShiftHorizontal, button, widget);
			y += proxy()->pixelMetric(PM_ButtonShiftVertical, button, widget);
		}

		QPixmap iconPix;
		int iconW = 0, iconH = 0;
		if (!button->icon.isNull()) {
			const QIcon::Mode mode = enabled
				? ((button->state & State_HasFocus) ? QIcon::Active : QIcon::Normal)
				: QIcon::Disabled;
			const QIcon::State state = (button->state & State_On) ? QIcon::On : QIcon::Off;
			QSize iconSize = button->iconSize;
			if (!iconSize.isValid()) {
				const int iconExtent = proxy()->pixelMetric(PM_ButtonIconSize, button, widget);
				iconSize = QSize(iconExtent, iconExtent);
			}
			iconPix = button->icon.pixmap(iconSize, getDpr(p), mode, state);
			iconW = qRound(iconPix.width() / iconPix.devicePixelRatio());
			iconH = qRound(iconPix.height() / iconPix.devicePixelRatio());
		}

		// Does the button have a popup menu?
		if (button->features & QStyleOptionButton::HasMenu) {
			const int dx = proxy()->pixelMetric(PM_MenuButtonIndicator, button, widget);
			if (!iconPix.isNull() && (dx + iconW) >= w) {
				cornArrow = true;
			} else {
				QStyleOption arrowOpt(*button);
				if (active)
					arrowOpt.state |= State_Sunken;
				arrowOpt.rect = visualRect(button->direction, button->rect,
										   QRect(x + w - dx - 8, y + 2, dx, h - 4));
				proxy()->drawPrimitive(PE_IndicatorArrowDown, &arrowOpt, p, widget);
				w -= dx;
			}
		}

		QRect contentArea(x, y, w, h);
		QRect textRect = contentArea;

		// Draw the icon if there is one
		if (!iconPix.isNull()) {
			if (!button->text.isEmpty()) {
				constexpr int TextToIconMargin = 6;
				const int textW = button->fontMetrics.size(Qt::TextShowMnemonic, button->text).width();
				const int length = iconW + TextToIconMargin + textW;
				const int offset = (w - length) / 2;

				QRect iconRect(x + offset, y + (h - iconH) / 2, iconW, iconH);
				iconRect = visualRect(button->direction, contentArea, iconRect);
				proxy()->drawItemPixmap(p, iconRect, Qt::AlignCenter, iconPix);

				textRect = QRect(x + offset + iconW + TextToIconMargin, y,
								 length - iconW - TextToIconMargin, h);
				textRect = visualRect(button->direction, contentArea, textRect);
			} else {
				const QRect iconRect(x + (w - iconW) / 2, y + (h - iconH) / 2, iconW, iconH);
				proxy()->drawItemPixmap(p, iconRect, Qt::AlignCenter, iconPix);
			}

			if (cornArrow) {
				QStyleOption arrowOpt(*button);
				if (active)
					arrowOpt.state |= State_Sunken;
				arrowOpt.rect = visualRect(button->direction, button->rect,
										   QRect(x + w - 6, y + h - 6, 7, 7));
				proxy()->drawPrimitive(PE_IndicatorArrowDown, &arrowOpt, p, widget);
			}
		}

		int tf = Qt::AlignCenter | Qt::TextShowMnemonic;
		if (!proxy()->styleHint(SH_UnderlineShortcut, button, widget))
			tf |= Qt::TextHideMnemonic;

		if (!button->text.isEmpty()) {
			proxy()->drawItemText(p, textRect, tf, button->palette, enabled,
								  button->text, QPalette::ButtonText);
		}
		break;
	}

	// COMBOBOX LABEL
	// -------------------------------------------------------------------
	case CE_ComboBoxLabel: {
		const QStyleOptionComboBox *cb = qstyleoption_cast<const QStyleOptionComboBox *>(opt);
		if (!cb)
			break;

		QRect editRect = proxy()->subControlRect(CC_ComboBox, cb, SC_ComboBoxEditField, widget);
		p->save();
		p->setClipRect(editRect, Qt::IntersectClip);

		if (!cb->currentIcon.isNull()) {
			const QIcon::Mode mode = (cb->state & State_Enabled) ? QIcon::Normal : QIcon::Disabled;
			const QPixmap pixmap = cb->currentIcon.pixmap(cb->iconSize, getDpr(p), mode);
			QRect iconRect(editRect);
			iconRect.setWidth(cb->iconSize.width() + 4);
			iconRect = alignedRect(cb->direction, Qt::AlignLeft | Qt::AlignVCenter,
								   iconRect.size(), editRect);
			if (cb->editable)
				p->fillRect(iconRect, cb->palette.base());
			proxy()->drawItemPixmap(p, iconRect, Qt::AlignCenter, pixmap);

			if (cb->direction == Qt::RightToLeft)
				editRect.translate(-4 - cb->iconSize.width(), 0);
			else
				editRect.translate(cb->iconSize.width() + 4, 0);
		}

		if (!cb->currentText.isEmpty() && !cb->editable) {
			const QPalette::ColorRole textRole = (cb->state & State_HasFocus)
				? QPalette::HighlightedText : QPalette::Text;
			proxy()->drawItemText(p, editRect.adjusted(2, 0, -2, 0),
								  visualAlignment(cb->direction, cb->textAlignment),
								  cb->palette, cb->state & State_Enabled,
								  cb->currentText, textRole);
		}

		p->restore();
		break;
	}

	// TABBAR TAB
	// -------------------------------------------------------------------
	case CE_TabBarTabShape: {
		const QStyleOptionTab *tb = qstyleoption_cast<const QStyleOptionTab *>(opt);
		if (!tb || tb->rect.isEmpty())
			break;

		const QTabBar::Shape tbs = tb->shape;
		const bool selected = tb->state & State_Selected;
		const bool first = (tb->position == QStyleOptionTab::Beginning
							|| tb->position == QStyleOptionTab::OnlyOneTab);
		const bool last = (tb->position == QStyleOptionTab::End
						   || tb->position == QStyleOptionTab::OnlyOneTab);

		auto drawHorizTab = [&](const QRect &r, bool bottom, bool reverse) {
			const bool rightMost = reverse ? first : last;
			if (selected) {
				QRect tabRect = r;
				if (!rightMost)
					tabRect.setWidth(tabRect.width() + 1);
				ActiveTabPainter(bottom)
					.draw(p, tabRect, tb->palette.button().color().lighter(110),
						  tb->palette.window().color(), disabled, TilePainter::PaintFullBlend);
			} else {
				if (bottom) {
					InactiveTabPainter(first, last, true, reverse)
						.draw(p, r.x(), r.y(), r.width(), r.height() - 3,
							  tb->palette.button().color(), tb->palette.window().color(),
							  disabled, TilePainter::PaintFullBlend);
					drawHLine(p, r.x(), r.x() + r.width() - 1, r.y(), tb->palette.dark().color());
				} else {
					InactiveTabPainter(first, last, false, reverse)
						.draw(p, r.x(), r.y() + 3, r.width(), r.height() - 3,
							  tb->palette.button().color(), tb->palette.window().color(),
							  disabled, TilePainter::PaintFullBlend);
					drawHLine(p, r.x(), r.x() + r.width() - 1, r.y() + r.height() - 1,
							  tb->palette.light().color());
				}
			}
		};

		switch (tbs) {
		case QTabBar::RoundedNorth:
		case QTabBar::TriangularNorth:
			drawHorizTab(tb->rect, false, tb->direction == Qt::RightToLeft);
			break;

		case QTabBar::RoundedSouth:
		case QTabBar::TriangularSouth:
			drawHorizTab(tb->rect, true, tb->direction == Qt::RightToLeft);
			break;

		case QTabBar::RoundedWest:
		case QTabBar::TriangularWest:
			p->save();
			p->translate(tb->rect.x(), tb->rect.y() + tb->rect.height());
			p->rotate(-90);
			drawHorizTab(QRect(0, 0, tb->rect.height(), tb->rect.width()), false, true);
			p->restore();
			break;

		case QTabBar::RoundedEast:
		case QTabBar::TriangularEast:
			p->save();
			p->translate(tb->rect.x() + tb->rect.width(), tb->rect.y());
			p->rotate(90);
			drawHorizTab(QRect(0, 0, tb->rect.height(), tb->rect.width()), false, false);
			p->restore();
			break;
		}
		break;
	}

	// MENUBAR BACKGROUND
	// -------------------------------------------------------------------
	case CE_MenuBarEmptyArea: {
		if (opt->rect.isEmpty())
			break;
		GradientPainter::renderGradient(p, opt->rect, opt->palette.button().color(), true, true);
		break;
	}

	// MENUBAR ITEM (sunken panel on mouse over)
	// -------------------------------------------------------------------
	case CE_MenuBarItem: {
		const QStyleOptionMenuItem *menuitem = qstyleoption_cast<const QStyleOptionMenuItem *>(opt);
		if (!menuitem || menuitem->rect.isEmpty())
			break;

		if ((menuitem->state & State_Enabled) && (menuitem->state & State_Selected)) {
			qDrawShadePanel(p, menuitem->rect, menuitem->palette, true,
							1, &menuitem->palette.midlight());
		} else {
			p->save();
			p->setClipRect(menuitem->rect, Qt::IntersectClip);
			const QRect barRect = menuitem->menuRect.isValid() ? menuitem->menuRect : menuitem->rect;
			GradientPainter::renderGradient(p, barRect,
													 menuitem->palette.button().color(), true, true);
			p->restore();
		}

		int tf = Qt::AlignCenter | Qt::TextShowMnemonic | Qt::TextDontClip | Qt::TextSingleLine;
		if (!proxy()->styleHint(SH_UnderlineShortcut, menuitem, widget))
			tf |= Qt::TextHideMnemonic;

		proxy()->drawItemText(p, menuitem->rect, tf, menuitem->palette,
							  menuitem->state & State_Enabled, menuitem->text, QPalette::ButtonText);
		break;
	}

	// MENU ITEM
	// -------------------------------------------------------------------
	case CE_MenuItem: {
		const QStyleOptionMenuItem *menuitem = qstyleoption_cast<const QStyleOptionMenuItem *>(opt);
		if (!menuitem || menuitem->rect.isEmpty())
			break;

		const QRect main = menuitem->rect;
		const QColor bgColor = menuitem->palette.window().color().lighter(105);

		// Separator
		if (menuitem->menuItemType == QStyleOptionMenuItem::Separator) {
			p->fillRect(main, bgColor);
			if (!menuitem->text.isEmpty()) {
				const int my = main.center().y();
				drawHLine(p, main.x() + 5, main.right() - 5, my, menuitem->palette.mid().color());
				drawHLine(p, main.x() + 5, main.right() - 5, my + 1, menuitem->palette.light().color());
				p->save();
				QFont f = menuitem->font;
				f.setBold(true);
				p->setFont(f);
				const QRect textBounds = QFontMetrics(f).boundingRect(menuitem->text);
				QRect labelRect(0, 0, textBounds.width() + 8, main.height());
				labelRect.moveCenter(main.center());
				p->fillRect(labelRect, bgColor);
				proxy()->drawItemText(p, labelRect, Qt::AlignCenter | Qt::TextSingleLine,
									  menuitem->palette, true, menuitem->text, QPalette::Text);
				p->restore();
			} else {
				drawHLine(p, main.x() + 5, main.right() - 5, main.y() + 1, menuitem->palette.mid().color());
				drawHLine(p, main.x() + 5, main.right() - 5, main.y() + 2, menuitem->palette.light().color());
			}
			break;
		}

		const int tab        = menuitem->reservedShortcutWidth;
		const bool enabled   = menuitem->state & State_Enabled;
		const bool checkable = menuitem->menuHasCheckableItems;
		const bool checked   = menuitem->checkType != QStyleOptionMenuItem::NotCheckable
			? menuitem->checked : false;
		const bool active    = menuitem->state & State_Selected;
		const bool reverse   = (menuitem->direction == Qt::RightToLeft);

		int checkcol = menuitem->maxIconWidth;
		if (checkable)
			checkcol = qMax(checkcol, 20);

		// Draw menu item background
		if (active) {
			if (enabled) {
				RowPainter(keramik_menuitem)
					.draw(p, main, menuitem->palette.highlight().color(), menuitem->palette.window().color());
			} else {
				p->fillRect(main, bgColor);
				QStyleOptionFocusRect focus;
				focus.QStyleOption::operator=(*menuitem);
				focus.backgroundColor = bgColor;
				proxy()->drawPrimitive(PE_FrameFocusRect, &focus, p, widget);
			}
		} else {
			p->fillRect(main, bgColor);
		}

		// Compute sub-rectangles
		const int dim = proxy()->pixelMetric(PM_MenuButtonIndicator, menuitem, widget) - MENU_ITEM_FRAME;
		QRect cr(x + 2, y + 2, qMax(checkcol - 1, 0), h - 4);
		QRect sr(x + w - MENU_ARROW_HMARGIN - MENU_ITEM_FRAME - dim, y + h / 2 - dim / 2, dim, dim);
		QRect tr(x + w - tab - MENU_RIGHT_BORDER - MENU_HMARGIN - MENU_ITEM_FRAME,
				 y + MENU_VMARGIN, tab, h - 2 * MENU_VMARGIN);
		const int xm = MENU_ITEM_FRAME + checkcol + MENU_HMARGIN;
		const int textRight = (tab > 0) ? (tr.left() - MENU_HMARGIN) : (sr.left() - MENU_HMARGIN);
		QRect ir(x + xm, y + MENU_VMARGIN, qMax(0, textRight - (x + xm)), h - 2 * MENU_VMARGIN);

		if (reverse) {
			cr = visualRect(menuitem->direction, main, cr);
			sr = visualRect(menuitem->direction, main, sr);
			tr = visualRect(menuitem->direction, main, tr);
			ir = visualRect(menuitem->direction, main, ir);
		}

		// Icon or check mark
		if (!menuitem->icon.isNull()) {
			if (checked)
				qDrawShadePanel(p, cr, menuitem->palette, true, 1, &menuitem->palette.midlight());

			const QIcon::Mode mode = enabled ? (active ? QIcon::Active : QIcon::Normal) : QIcon::Disabled;
			const QIcon::State state = checked ? QIcon::On : QIcon::Off;
			const int iconExtent = proxy()->pixelMetric(PM_SmallIconSize, menuitem, widget);
			const QPixmap pixmap = menuitem->icon.pixmap(QSize(iconExtent, iconExtent), getDpr(p), mode, state);
			QRect pmr(QPoint(0, 0), pixmap.size() / pixmap.devicePixelRatio());
			pmr.moveCenter(cr.center());
			p->drawPixmap(pmr.topLeft(), pixmap);
		} else if (checked) {
			qDrawShadePanel(p, cr, menuitem->palette, true, 1, &menuitem->palette.midlight());

			QStyleOption check(*menuitem);
			check.state &= ~State_On;
			check.rect = cr;
			proxy()->drawPrimitive(PE_IndicatorMenuCheckMark, &check, p, widget);
		}

		// Draw menu item text and shortcut
		const QStringView s(menuitem->text);
		if (!s.isEmpty()) {
			const qsizetype t = s.indexOf(u'\t');
			int tf = Qt::AlignVCenter | Qt::TextShowMnemonic | Qt::TextDontClip | Qt::TextSingleLine;
			if (!proxy()->styleHint(SH_UnderlineShortcut, menuitem, widget))
				tf |= Qt::TextHideMnemonic;

			const QPalette::ColorRole textRole = enabled
				? (active ? QPalette::HighlightedText : QPalette::Text)
				: QPalette::Mid;
			const int alignFlag = tf | visualAlignment(menuitem->direction, Qt::AlignLeft);

			p->save();
			p->setFont(menuitem->font);

			if (t >= 0) {
				const QString accelText = s.mid(t + 1).toString();
				proxy()->drawItemText(p, tr, alignFlag, menuitem->palette, enabled, accelText, textRole);
			}

			const QString mainText = (t >= 0 ? s.left(t) : s).toString();
			proxy()->drawItemText(p, ir, alignFlag, menuitem->palette, enabled, mainText, textRole);
			p->restore();
		}

		// Submenu indicator arrow
		if (menuitem->menuItemType == QStyleOptionMenuItem::SubMenu) {
			QStyleOption arrow(*menuitem);
			arrow.rect = sr;
			arrow.state &= ~State_Sunken;
			if (active) {
				arrow.state |= State_Enabled;
				arrow.palette.setBrush(QPalette::ButtonText,
									   enabled ? menuitem->palette.highlightedText() : menuitem->palette.mid());
			}
			proxy()->drawPrimitive(reverse ? PE_IndicatorArrowLeft : PE_IndicatorArrowRight,
								   &arrow, p, widget);
		}
		break;
	}

	case CE_MenuScroller: {
		if (opt->rect.isEmpty())
			break;
		p->fillRect(opt->rect, opt->palette.window().color().lighter(105));

		QStyleOption btn(*opt);
		btn.state = State_Enabled | State_Raised | State_Horizontal;
		proxy()->drawPrimitive(PE_PanelButtonTool, &btn, p, widget);

		QStyleOption arrow(*opt);
		arrow.state = State_Enabled;
		proxy()->drawPrimitive((opt->state & State_DownArrow) ? PE_IndicatorArrowDown : PE_IndicatorArrowUp,
							   &arrow, p, widget);
		break;
	}

	case CE_MenuEmptyArea: {
		if (opt->rect.isEmpty())
			break;
		p->fillRect(opt->rect, opt->palette.window().color().lighter(105));
		break;
	}

	// PROGRESS BAR
	// -------------------------------------------------------------------
	case CE_ProgressBarGroove: {
		QStyleOptionFrame frame;
		frame.QStyleOption::operator=(*opt);
		frame.state |= State_Sunken;
		frame.lineWidth = proxy()->pixelMetric(PM_DefaultFrameWidth, opt, widget);
		proxy()->drawPrimitive(PE_Frame, &frame, p, widget);
		break;
	}

	case CE_ProgressBarContents: {
		const QStyleOptionProgressBar *pb = qstyleoption_cast<const QStyleOptionProgressBar *>(opt);
		if (!pb || !pb->rect.isValid())
			break;

#if QT_CONFIG(animation)
		const auto *d = static_cast<const QCommonStylePrivate *>(d_ptr.data());
#endif

		const QRect cr = pb->rect;
		const bool horizontal = pb->state & State_Horizontal;
		const bool reverse = horizontal
			? ((pb->direction == Qt::RightToLeft) ^ pb->invertedAppearance)
			: !pb->invertedAppearance;
		const int extent = horizontal ? cr.width() : cr.height();
		const bool busy = (pb->minimum == 0 && pb->maximum == 0);

		p->save();
		QRect drawRect = cr;
		bool drawReverse = reverse;
		if (!horizontal) {
			// Map bottom-to-top vertical bar into left-to-right horizontal coordinates
			p->translate(cr.x(), cr.y() + cr.height());
			p->rotate(-90);
			drawRect = QRect(0, 0, cr.height(), cr.width());
			drawReverse = pb->invertedAppearance;
		}

		// Busy (indeterminate) indicator
		if (busy) {
			const int barLen = qBound(1, extent / 10, 20);
			const int remWidth = qMax(extent - barLen, 1);
			int pstep = 0;
			if (extent > barLen) {
				pstep = qMax(0, pb->progress) % (2 * remWidth);
				if (pstep > remWidth)
					pstep = 2 * remWidth - pstep;
#if QT_CONFIG(animation)
				if (d) {
					if (auto *anim = qobject_cast<QProgressStyleAnimation *>(d->animation(pb->styleObject))) {
						if (anim->speed() != d->animationFps) {
							anim->setSpeed(d->animationFps);
							anim->setFrameRate(QStyleAnimation::ThirtyFps);
						}
						pstep = anim->progressStep(remWidth);
					} else if (pb->styleObject) {
						d->startAnimation(new QProgressStyleAnimation(d->animationFps, pb->styleObject));
					}
				}
#endif
			}

			const int offset = drawReverse ? (extent - barLen - pstep) : pstep;
			const QRect progressRect(drawRect.x() + offset, drawRect.y(), barLen, drawRect.height());
			RowPainter(keramik_progressbar)
				.draw(p, progressRect, pb->palette.highlight().color(), pb->palette.window().color());
			p->restore();
			break;
		}

		// Determinate progress bar (animateProgressBar is always enabled)
		const int barLen = progressFillLength(pb, extent);
		if (barLen <= 0) {
#if QT_CONFIG(animation)
			if (d)
				d->stopAnimation(pb->styleObject);
#endif
			p->restore();
			break;
		}

		int progAnimShift = 0;
#if QT_CONFIG(animation)
		if (d) {
			if ((pb->state & State_Enabled) && pb->progress > pb->minimum && pb->progress < pb->maximum) {
				if (auto *anim = qobject_cast<QProgressStyleAnimation *>(d->animation(pb->styleObject))) {
					if (anim->speed() != 20) {
						anim->setSpeed(20);
						anim->setFrameRate(QStyleAnimation::TwentyFps);
					}
					progAnimShift = anim->animationStep() % 28;
				} else if (pb->styleObject) {
					auto *anim = new QProgressStyleAnimation(20, pb->styleObject);
					anim->setFrameRate(QStyleAnimation::TwentyFps);
					d->startAnimation(anim);
				}
			} else {
				d->stopAnimation(pb->styleObject);
			}
		}
#endif

		QRect progressRect = drawReverse
			? QRect(drawRect.x() + drawRect.width() - barLen, drawRect.y(), barLen, drawRect.height())
			: QRect(drawRect.x(), drawRect.y(), barLen, drawRect.height());

		if (drawReverse) {
			const QSize endDim = loader.size(keramik_progressbar + KeramikTileCL);
			if (endDim.width() < progressRect.width()) {
				const qreal dpr = getDpr(p);
				const QPixmap endline = loader.scaleRaw(keramik_progressbar + KeramikTileCL,
														endDim.width(), progressRect.height(), dpr,
														pb->palette.highlight().color(),
														pb->palette.window().color());
				if (!endline.isNull())
					p->drawPixmap(QRectF(progressRect.x(), progressRect.y(), endDim.width(), progressRect.height()),
								  endline, QRectF(endline.rect()));

				const QRect stripeClip(progressRect.x() + endDim.width(), progressRect.y(),
									   progressRect.width() - endDim.width(), progressRect.height());
				p->setClipRect(stripeClip, Qt::IntersectClip);

				const QPixmap stripe = loader.scaleRaw(keramik_progressbar + KeramikTileCC,
													   28, stripeClip.height(), dpr,
													   pb->palette.highlight().color(),
													   pb->palette.window().color());
				if (!stripe.isNull()) {
					const QRectF srcRect(stripe.rect());
					for (int tx = stripeClip.x() - progAnimShift; tx < stripeClip.x() + stripeClip.width(); tx += 28)
						p->drawPixmap(QRectF(tx, stripeClip.y(), 28, stripeClip.height()), stripe, srcRect);
				}
				p->restore();
				break;
			}
		} else {
			p->setClipRect(progressRect, Qt::IntersectClip);
			progressRect.setLeft(progressRect.x() - 28 + progAnimShift);
		}

		ProgressBarPainter(keramik_progressbar, drawReverse)
			.draw(p, progressRect, pb->palette.highlight().color(), pb->palette.window().color());
		p->restore();
		break;
	}

	case CE_ProgressBarLabel: {
		const QStyleOptionProgressBar *pb = qstyleoption_cast<const QStyleOptionProgressBar *>(opt);
		if (!pb || pb->text.isEmpty() || !pb->rect.isValid())
			break;

		const QRect cr = pb->rect;
		const QColor textColor = pb->palette.text().color();
		const QColor highlightedTextColor = (pb->state & State_Enabled)
			? pb->palette.highlightedText().color()
			: textColor;
		const QTextOption textOpt(Qt::AlignAbsolute | Qt::AlignHCenter | Qt::AlignVCenter);

		p->save();
		QFont font = p->font();
		font.setBold(true);
		p->setFont(font);

		if (pb->minimum == 0 && pb->maximum == 0) {
			p->setPen(textColor);
			p->drawText(cr, pb->text, textOpt);
			p->restore();
			break;
		}

		const bool horizontal = pb->state & State_Horizontal;
		const bool reverse = horizontal
			? ((pb->direction == Qt::RightToLeft) ^ pb->invertedAppearance)
			: !pb->invertedAppearance;
		const int extent = horizontal ? cr.width() : cr.height();
		const int filledLen = progressFillLength(pb, extent);

		auto slice = [&](int offset, int len) {
			return horizontal ? QRect(cr.x() + offset, cr.y(), len, cr.height())
							  : QRect(cr.x(), cr.y() + offset, cr.width(), len);
		};
		auto drawClipped = [&](const QRect &crect, const QColor &color) {
			if (crect.isEmpty())
				return;
			p->save();
			p->setClipRect(crect, Qt::IntersectClip);
			p->setPen(color);
			p->drawText(cr, pb->text, textOpt);
			p->restore();
		};

		drawClipped(slice(reverse ? extent - filledLen : 0, filledLen), highlightedTextColor);
		drawClipped(slice(reverse ? 0 : filledLen, extent - filledLen), textColor);

		p->restore();
		break;
	}

	default: {
		QCommonStyle::drawControl(control, opt, p, widget);
		break;
	}
	}
}

QRect
KeramikStyle::subElementRect(SubElement element, const QStyleOption *opt,
							 const QWidget *widget) const
{
	QRect r;
	if (!opt)
		return r;

	switch (element) {
	case SE_PushButtonFocusRect: {
		const QStyleOptionButton *btn = qstyleoption_cast<const QStyleOptionButton *>(opt);
		if (!btn)
			return QCommonStyle::subElementRect(element, opt, widget);

		const QRect wrect = btn->rect;
		if (btn->features & (QStyleOptionButton::DefaultButton | QStyleOptionButton::AutoDefaultButton))
			r.setRect(wrect.x() + 6, wrect.y() + 5, qMax(0, wrect.width() - 12), qMax(0, wrect.height() - 10));
		else
			r.setRect(wrect.x() + 3, wrect.y() + 5, qMax(0, wrect.width() - 8), qMax(0, wrect.height() - 10));
		r = visualRect(btn->direction, wrect, r);
		break;
	}

	case SE_ComboBoxFocusRect: {
		if (const QStyleOptionComboBox *cb = qstyleoption_cast<const QStyleOptionComboBox *>(opt))
			r = proxy()->subControlRect(CC_ComboBox, cb, SC_ComboBoxEditField, widget);
		else
			r = QCommonStyle::subElementRect(element, opt, widget);
		break;
	}

	case SE_CheckBoxFocusRect: {
		const QStyleOptionButton *cb = qstyleoption_cast<const QStyleOptionButton *>(opt);
		if (cb && cb->text.isEmpty() && cb->icon.isNull()) {
			const QRect bounding = cb->rect;
			const QSize checkDim = loader.size(keramik_checkbox_on);
			r.setRect(bounding.x() + 1,
					  bounding.y() + 1 + (bounding.height() - checkDim.height()) / 2,
					  checkDim.width() - 3,
					  checkDim.height() - 4);
			r = visualRect(cb->direction, bounding, r);
		} else {
			r = QCommonStyle::subElementRect(element, opt, widget);
		}
		break;
	}

	case SE_ProgressBarGroove: {
		r = opt->rect;
		break;
	}

	case SE_ProgressBarLabel:
	case SE_ProgressBarContents: {
		r = opt->rect.adjusted(2, 2, -2, -2);
		break;
	}

	default: {
		r = QCommonStyle::subElementRect(element, opt, widget);
		break;
	}
	}

	return r;
}

void
KeramikStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *opt,
								 QPainter *p, const QWidget *widget) const
{
	if (!p || !opt)
		return;

	const bool disabled = !(opt->state & State_Enabled);

	switch (control) {
	// COMBOBOX
	// -------------------------------------------------------------------
	case CC_ComboBox: {
		const QStyleOptionComboBox *cb = qstyleoption_cast<const QStyleOptionComboBox *>(opt);
		if (!cb || cb->rect.isEmpty())
			break;

		const bool compact = isSizeConstrainedCombo(cb, widget);
		const int rippleW = loader.size(keramik_ripple).width();
		const int arrow = compact ? 11 : (11 + rippleW);

		QRect br = cb->rect;
		if (br.width() >= 28 && br.height() > 20 && !compact)
			br.adjust(0, -2, 0, 0);

		if (compact) {
			m_forceSmallMode = true;
			br.setHeight(br.height() - 2);
		}

		if (cb->frame && (cb->subControls & SC_ComboBoxFrame)) {
			QStyleOptionButton btn;
			btn.QStyleOption::operator=(*cb);
			btn.rect = br;
			btn.features = QStyleOptionButton::None;
			if (!(btn.state & (State_Sunken | State_On)))
				btn.state |= State_Raised;

			p->save();
			p->setClipRect(cb->rect, Qt::IntersectClip);
			proxy()->drawPrimitive(PE_PanelButtonCommand, &btn, p, widget);
			p->restore();
		}
		m_forceSmallMode = false;

		if (cb->subControls & SC_ComboBoxArrow) {
			const int x = cb->rect.x();
			const int y = cb->rect.y();
			const int w = cb->rect.width();
			const int h = cb->rect.height();

			if (!compact) {
				const int ax = x + w - arrow - 14;
				const QRect rr = visualRect(cb->direction, cb->rect,
											QRect(ax, y + 4, rippleW, qMax(0, h - 8)));
				const QRect ar = visualRect(cb->direction, cb->rect,
											QRect(ax + rippleW + 4, y, 11, h));

				drawCoordSegments(p, keramik_combo_arrow, int(QCOORDARRLEN(keramik_combo_arrow)),
								  ar.x() + ar.width() / 2, ar.y() + ar.height() / 2,
								  cb->palette.buttonText().color());

				if (rr.isValid()) {
					ScaledPainter(keramik_ripple)
						.draw(p, rr, cb->palette.button().color(), Qt::black,
							  disabled, TilePainter::PaintFullBlend);
				}
			} else {
				const int ax = x + w - arrow - 7;
				const QRect ar = visualRect(cb->direction, cb->rect, QRect(ax, y, 11, h));

				drawCoordSegments(p, keramik_combo_arrow, int(QCOORDARRLEN(keramik_combo_arrow)),
								  ar.x() + ar.width() / 2, ar.y() + ar.height() / 2,
								  cb->palette.buttonText().color());
			}
		}

		if (cb->subControls & SC_ComboBoxEditField) {
			if (cb->editable) {
				QRect er = proxy()->subControlRect(CC_ComboBox, cb, SC_ComboBoxEditField, widget);
				er.adjust(-2, -2, 2, 2);
				p->fillRect(er, cb->palette.base());

				QStyleOptionFrame frame;
				frame.QStyleOption::operator=(*cb);
				frame.rect = er;
				frame.lineWidth = 1;
				proxy()->drawPrimitive(PE_FrameLineEdit, &frame, p, widget);

				RectTilePainter(keramik_frame_shadow, false, false, 2, 2)
					.draw(p, er, cb->palette.button().color(), Qt::black,
						  false, TilePainter::PaintFullBlend);
			} else if (cb->state & State_HasFocus) {
				QRect re = proxy()->subElementRect(SE_ComboBoxFocusRect, cb, widget);
				if (compact)
					re.adjust(3, 3, 0, -3);
				p->fillRect(re, cb->palette.highlight());

				QStyleOptionFocusRect focus;
				focus.QStyleOption::operator=(*cb);
				focus.rect = re;
				focus.backgroundColor = cb->palette.highlight().color();
				focus.state |= State_FocusAtBorder;
				proxy()->drawPrimitive(PE_FrameFocusRect, &focus, p, widget);
			}
		}
		break;
	}

	// SPINBOX
	// -------------------------------------------------------------------
	case CC_SpinBox: {
		const QStyleOptionSpinBox *sb = qstyleoption_cast<const QStyleOptionSpinBox *>(opt);
		if (!sb || sb->rect.isEmpty())
			break;

		if (sb->frame && (sb->subControls & SC_SpinBoxFrame)) {
			QStyleOptionFrame lineedit;
			lineedit.QStyleOption::operator=(*sb);
			lineedit.rect = proxy()->subControlRect(CC_SpinBox, sb, SC_SpinBoxFrame, widget);
			lineedit.lineWidth = proxy()->pixelMetric(PM_SpinBoxFrameWidth, sb, widget);
			proxy()->drawPrimitive(PE_PanelLineEdit, &lineedit, p, widget);
		}

		if (sb->buttonSymbols != QAbstractSpinBox::NoButtons
			&& (sb->subControls & (SC_SpinBoxUp | SC_SpinBoxDown))) {
			const QRect upRect = proxy()->subControlRect(CC_SpinBox, sb, SC_SpinBoxUp, widget);
			const QRect downRect = proxy()->subControlRect(CC_SpinBox, sb, SC_SpinBoxDown, widget);
			const QRect br = upRect | downRect;
			if (!br.isEmpty()) {
				SpinBoxPainter()
					.draw(p, br, sb->palette.button().color(), sb->palette.window().color(), disabled);

				const bool sunken = sb->state & State_Sunken;
				const bool upPressed = sunken && (sb->activeSubControls & SC_SpinBoxUp);
				const bool downPressed = sunken && (sb->activeSubControls & SC_SpinBoxDown);
				const bool upEnabled = !disabled && (sb->stepEnabled & QAbstractSpinBox::StepUpEnabled);
				const bool downEnabled = !disabled && (sb->stepEnabled & QAbstractSpinBox::StepDownEnabled);

				if (sb->buttonSymbols == QAbstractSpinBox::PlusMinus) {
					QStyleOption upOpt(*sb);
					upOpt.rect = upRect.adjusted(2, 1, -2, -1);
					if (!upEnabled)
						upOpt.state &= ~State_Enabled;
					proxy()->drawPrimitive(PE_IndicatorSpinPlus, &upOpt, p, widget);

					QStyleOption downOpt(*sb);
					downOpt.rect = downRect.adjusted(2, 1, -2, -1);
					if (!downEnabled)
						downOpt.state &= ~State_Enabled;
					proxy()->drawPrimitive(PE_IndicatorSpinMinus, &downOpt, p, widget);
				} else {
					if (upPressed && upEnabled) {
						CenteredPainter(keramik_spinbox_pressed_arrow_up)
							.draw(p, br.x(), br.y() + 3, br.width(), br.height() / 2,
								  sb->palette.button().color(), sb->palette.window().color(),
								  false, TilePainter::PaintFullBlend);
					} else {
						CenteredPainter(keramik_spinbox_arrow_up)
							.draw(p, br.x(), br.y() + 3, br.width(), br.height() / 2,
								  sb->palette.button().color(), sb->palette.window().color(),
								  !upEnabled, TilePainter::PaintFullBlend);
					}

					if (downPressed && downEnabled) {
						CenteredPainter(keramik_spinbox_pressed_arrow_down)
							.draw(p, br.x(), br.y() + br.height() / 2, br.width(), br.height() / 2 - 8,
								  sb->palette.button().color(), sb->palette.window().color(),
								  false, TilePainter::PaintFullBlend);
					} else {
						CenteredPainter(keramik_spinbox_arrow_down)
							.draw(p, br.x(), br.y() + br.height() / 2, br.width(), br.height() / 2 - 8,
								  sb->palette.button().color(), sb->palette.window().color(),
								  !downEnabled, TilePainter::PaintFullBlend);
					}
				}
			}
		}
		break;
	}

	// 3 BUTTON SCROLLBAR
	// -------------------------------------------------------------------
	case CC_ScrollBar: {
		const QStyleOptionSlider *sb = qstyleoption_cast<const QStyleOptionSlider *>(opt);
		if (!sb || sb->rect.isEmpty())
			break;

		if (widget && widget->parentWidget()
			&& widget->parentWidget()->palette().button().color() != sb->palette.button().color()) {
			m_customScrollMode = true;
		}

		const bool horizontal = (sb->orientation == Qt::Horizontal);
		const bool maxedOut = (sb->minimum == sb->maximum);
		QStyleOptionSlider copy(*sb);
		if (maxedOut)
			copy.state &= ~State_Enabled;

		const ScrollBarLayout l = computeScrollBarLayout(proxy(), &copy, widget);
		const int totalLen = horizontal ? copy.rect.width() : copy.rect.height();

		const QRect subline1 = scrollBarSlice(&copy, 0, l.sub1Len);
		const QRect subline2 = l.threeButton ? scrollBarSlice(&copy, totalLen - l.arrow2Len, l.sub2Len) : QRect();
		const QRect addline  = scrollBarSlice(&copy, totalLen - l.addLen, l.addLen);
		const QRect arrow2   = l.threeButton ? (subline2 | addline) : addline;
		const QRect groove   = scrollBarSlice(&copy, l.sub1Len, l.maxlen);
		const QRect slider   = scrollBarSlice(&copy, l.sliderstart, l.sliderlen);
		const QRect subpage  = scrollBarSlice(&copy, l.sub1Len, l.sliderstart - l.sub1Len);
		const QRect addpage  = scrollBarSlice(&copy, l.sliderstart + l.sliderlen,
											  l.sub1Len + l.maxlen - (l.sliderstart + l.sliderlen));

		const void *target = styleTarget(&copy, widget);
		const bool subLine2Active = l.threeButton && target && (target == m_activeSubLineTarget) && m_subLine2Active;
		const bool sunken = copy.state & State_Sunken;

		// Top/left single arrow button
		if ((copy.subControls & SC_ScrollBarSubLine) && subline1.isValid()) {
			QStyleOptionSlider subOpt(copy);
			subOpt.rect = subline1;
			if (!(copy.activeSubControls & SC_ScrollBarSubLine) || subLine2Active)
				subOpt.state &= ~(State_Sunken | State_MouseOver);
			proxy()->drawControl(CE_ScrollBarSubLine, &subOpt, p, widget);
		}

		// Groove
		if (groove.isValid() && (copy.subControls & (SC_ScrollBarSubPage | SC_ScrollBarAddPage | SC_ScrollBarSlider))) {
			p->save();
			QRegion clip;
			if ((copy.subControls & SC_ScrollBarSubPage) && subpage.isValid())
				clip |= subpage;
			if ((copy.subControls & SC_ScrollBarAddPage) && addpage.isValid())
				clip |= addpage;
			if (slider.isValid()) {
				clip |= slider;
				clip ^= slider;
			}
			if (!clip.isEmpty()) {
				p->setClipRegion(clip, Qt::IntersectClip);
				ScrollBarPainter(KeramikGroove1, 2, horizontal)
					.draw(p, groove, copy.palette.button().color(), copy.palette.window().color(),
						  !(copy.state & State_Enabled));
			}
			p->restore();
		}

		// Slider
		if ((copy.subControls & SC_ScrollBarSlider) && slider.isValid()) {
			QStyleOptionSlider sliderOpt(copy);
			sliderOpt.rect = slider;
			if (!(copy.activeSubControls & SC_ScrollBarSlider))
				sliderOpt.state &= ~(State_Sunken | State_MouseOver);
			proxy()->drawControl(CE_ScrollBarSlider, &sliderOpt, p, widget);

			if (copy.state & State_HasFocus) {
				QStyleOptionFocusRect fropt;
				fropt.QStyleOption::operator=(sliderOpt);
				fropt.rect.setRect(slider.x() + 2, slider.y() + 2,
								   slider.width() - 5, slider.height() - 5);
				proxy()->drawPrimitive(PE_FrameFocusRect, &fropt, p, widget);
			}
		}

		// Bottom/right double arrow button (or single arrow button when too small)
		if ((copy.subControls & (SC_ScrollBarSubLine | SC_ScrollBarAddLine)) && arrow2.isValid()) {
			QStyleOptionSlider addOpt(copy);
			addOpt.rect = arrow2;
			addOpt.state &= ~(State_Sunken | State_MouseOver);
			proxy()->drawControl(CE_ScrollBarAddLine, &addOpt, p, widget);

			if (l.threeButton && sunken && (copy.activeSubControls & SC_ScrollBarSubLine) && subLine2Active) {
				p->save();
				p->setClipRect(subline2, Qt::IntersectClip);
				addOpt.state |= State_Sunken;
				proxy()->drawControl(CE_ScrollBarAddLine, &addOpt, p, widget);
				p->restore();
			} else if (sunken && (copy.activeSubControls & SC_ScrollBarAddLine)) {
				p->save();
				p->setClipRect(addline, Qt::IntersectClip);
				addOpt.state |= State_Sunken;
				proxy()->drawControl(CE_ScrollBarAddLine, &addOpt, p, widget);
				p->restore();
			}
		}

		m_customScrollMode = false;
		break;
	}

	// SLIDER
	// -------------------------------------------------------------------
	case CC_Slider: {
		const QStyleOptionSlider *slider = qstyleoption_cast<const QStyleOptionSlider *>(opt);
		if (!slider)
			break;

		const bool horizontal = (slider->orientation == Qt::Horizontal);
		const QRect groove = proxy()->subControlRect(CC_Slider, slider, SC_SliderGroove, widget);
		const QRect handle = proxy()->subControlRect(CC_Slider, slider, SC_SliderHandle, widget);

		// Groove
		if ((slider->subControls & SC_SliderGroove) && groove.isValid()) {
			if (horizontal) {
				RectTilePainter(keramik_slider_hgroove, false)
					.draw(p, groove, slider->palette.button().color(), slider->palette.window().color(),
						  disabled, TilePainter::PaintFullBlend);
			} else {
				RectTilePainter(keramik_slider_vgroove, true, false)
					.draw(p, groove, slider->palette.button().color(), slider->palette.window().color(),
						  disabled, TilePainter::PaintFullBlend);
			}

			if (slider->state & State_HasFocus) {
				QStyleOptionFocusRect focus;
				focus.QStyleOption::operator=(*slider);
				focus.rect = groove;
				focus.backgroundColor = slider->palette.window().color();
				proxy()->drawPrimitive(PE_FrameFocusRect, &focus, p, widget);
			}
		}

		// Tickmarks
		if ((slider->subControls & SC_SliderTickmarks) && slider->tickPosition != QSlider::NoTicks) {
			QStyleOptionSlider copy(*slider);
			copy.subControls = SC_SliderTickmarks;
			QCommonStyle::drawComplexControl(CC_Slider, &copy, p, widget);
		}

		// Handle
		if ((slider->subControls & SC_SliderHandle) && handle.isValid()) {
			QColor hl = slider->palette.highlight().color();
			const bool active = !disabled
				&& (slider->activeSubControls & SC_SliderHandle)
				&& (slider->state & (State_Sunken | State_MouseOver));
			if (active)
				hl = ColorUtil::lighten(hl, 110);

			ScaledPainter(horizontal ? keramik_slider : keramik_vslider)
				.draw(p, handle, disabled ? slider->palette.button().color() : hl,
					  Qt::black, disabled, TilePainter::PaintFullBlend);
		}
		break;
	}

	// TOOLBUTTON
	// -------------------------------------------------------------------
	case CC_ToolButton: {
		const QStyleOptionToolButton *toolbutton = qstyleoption_cast<const QStyleOptionToolButton *>(opt);
		if (!toolbutton)
			break;

		const QToolBar *toolbar = widget ? qobject_cast<const QToolBar *>(widget->parentWidget()) : nullptr;
		const bool onToolbar = (toolbar != nullptr);

		const QRect button = proxy()->subControlRect(control, toolbutton, SC_ToolButton, widget);
		const QRect menuarea = proxy()->subControlRect(control, toolbutton, SC_ToolButtonMenu, widget);

		State bflags = toolbutton->state & ~State_Sunken;
		if (bflags & State_AutoRaise) {
			if (!(bflags & State_MouseOver) || !(bflags & State_Enabled))
				bflags &= ~State_Raised;
		}
		State mflags = bflags;
		if (toolbutton->state & State_Sunken) {
			if (toolbutton->activeSubControls & SC_ToolButton)
				bflags |= State_Sunken;
			mflags |= State_Sunken;
		}

		// Set horizontal flag to match toolbar orientation (or always horizontal for standalone toolbuttons)
		const bool horizGrad = !onToolbar || (toolbar->orientation() == Qt::Horizontal);
		bflags.setFlag(State_Horizontal, horizGrad);
		mflags.setFlag(State_Horizontal, horizGrad);

		QStyleOption tool = *toolbutton;
		if ((toolbutton->subControls & SC_ToolButton) && button.isValid()) {
			if (bflags & (State_Sunken | State_On | State_Raised)) {
				tool.rect = button;
				tool.state = bflags;
				proxy()->drawPrimitive(PE_PanelButtonTool, &tool, p, widget);
			}
		}

		if (toolbutton->state & State_HasFocus) {
			QStyleOptionFocusRect fr;
			fr.QStyleOption::operator=(*toolbutton);
			fr.rect = button.adjusted(3, 3, -3, -3);
			proxy()->drawPrimitive(PE_FrameFocusRect, &fr, p, widget);
		}

		QStyleOptionToolButton label = *toolbutton;
		label.state = bflags;
		const int fw = proxy()->pixelMetric(PM_DefaultFrameWidth, toolbutton, widget);
		label.rect = button.adjusted(fw, fw, -fw, -fw);
		proxy()->drawControl(CE_ToolButtonLabel, &label, p, widget);

		if ((toolbutton->subControls & SC_ToolButtonMenu) && menuarea.isValid()) {
			tool.rect = menuarea;
			tool.state = mflags;
			if (mflags & (State_Sunken | State_On | State_Raised))
				proxy()->drawPrimitive(PE_IndicatorButtonDropDown, &tool, p, widget);
			proxy()->drawPrimitive(PE_IndicatorArrowDown, &tool, p, widget);
		} else if (toolbutton->features & QStyleOptionToolButton::HasMenu) {
			const int mbi = proxy()->pixelMetric(PM_MenuButtonIndicator, toolbutton, widget);
			const QRect ir = toolbutton->rect;
			QStyleOptionToolButton newBtn = *toolbutton;
			newBtn.rect = QRect(ir.right() + 5 - mbi, ir.y() + ir.height() - mbi + 4, mbi - 6, mbi - 6);
			newBtn.rect = visualRect(toolbutton->direction, button, newBtn.rect);
			proxy()->drawPrimitive(PE_IndicatorArrowDown, &newBtn, p, widget);
		}
		break;
	}

	// TITLEBAR / MDI CONTROLS
	// -------------------------------------------------------------------
	case CC_TitleBar: {
		m_titleBarMode = TitleBarRegular;
		QCommonStyle::drawComplexControl(control, opt, p, widget);
		m_titleBarMode = TitleBarNone;
		break;
	}

	case CC_MdiControls: {
		m_titleBarMode = TitleBarMaximized;
		QCommonStyle::drawComplexControl(control, opt, p, widget);
		m_titleBarMode = TitleBarNone;
		break;
	}

	default: {
		QCommonStyle::drawComplexControl(control, opt, p, widget);
		break;
	}
	}
}

QRect
KeramikStyle::subControlRect(ComplexControl control, const QStyleOptionComplex *opt,
							 SubControl sc, const QWidget *widget) const
{
	QRect ret;
	if (!opt)
		return ret;

	switch (control) {
	// COMBOBOX
	// -------------------------------------------------------------------
	case CC_ComboBox: {
		const QStyleOptionComboBox *cb = qstyleoption_cast<const QStyleOptionComboBox *>(opt);
		if (!cb)
			break;

		const bool compact = isSizeConstrainedCombo(cb, widget);
		const int arrow = compact ? 11 : (11 + loader.size(keramik_ripple).width());
		const int x = cb->rect.x();
		const int y = cb->rect.y();
		const int w = cb->rect.width();
		const int h = cb->rect.height();

		switch (sc) {
		case SC_ComboBoxFrame:
			ret = cb->rect;
			break;

		case SC_ComboBoxArrow:
			if (compact)
				ret.setRect(x + w - arrow - 7, y, arrow + 6, h);
			else
				ret.setRect(x + w - arrow - 14, y, arrow + 13, h);
			ret = visualRect(cb->direction, cb->rect, ret);
			break;

		case SC_ComboBoxEditField:
			if (compact)
				ret.setRect(x + 2, y + 4, qMax(0, w - arrow - 2 - 7), qMax(0, h - 8));
			else if (w < 36 || h < 22)
				ret.setRect(x + 4, y + 3, qMax(0, w - arrow - 20), qMax(0, h - 6));
			else if (cb->editable)
				ret.setRect(x + 8, y + 4, qMax(0, w - arrow - 26), qMax(0, h - 11));
			else
				ret.setRect(x + 6, y + 4, qMax(0, w - arrow - 22), qMax(0, h - 9));
			ret = visualRect(cb->direction, cb->rect, ret);
			break;

		case SC_ComboBoxListBoxPopup:
			ret = cb->rect;
			break;

		default:
			break;
		}
		break;
	}

	// SPINBOX
	// -------------------------------------------------------------------
	case CC_SpinBox: {
		const QStyleOptionSpinBox *sb = qstyleoption_cast<const QStyleOptionSpinBox *>(opt);
		if (!sb || sb->rect.isEmpty())
			break;

		const int fw = sb->frame ? proxy()->pixelMetric(PM_SpinBoxFrameWidth, sb, widget) : 0;
		const int innerH = qMax(0, sb->rect.height() - 2 * fw);
		const int upH = qMax(8, innerH / 2);
		const int downH = qMax(0, innerH - upH);
		const int btnW = qMax(15, qMin(upH * 8 / 5, sb->rect.width() / 4));
		const int x = sb->rect.x() + sb->rect.width() - fw - btnW;
		const int y = sb->rect.y() + fw;

		switch (sc) {
		case SC_SpinBoxUp:
			if (sb->buttonSymbols == QAbstractSpinBox::NoButtons)
				return QRect();
			ret.setRect(x, y, btnW, upH);
			break;

		case SC_SpinBoxDown:
			if (sb->buttonSymbols == QAbstractSpinBox::NoButtons)
				return QRect();
			ret.setRect(x, y + upH, btnW, downH);
			break;

		case SC_SpinBoxEditField:
			if (sb->buttonSymbols == QAbstractSpinBox::NoButtons)
				ret.setRect(sb->rect.x() + fw, y, qMax(0, sb->rect.width() - 2 * fw), innerH);
			else
				ret.setRect(sb->rect.x() + fw, y, qMax(0, x - (sb->rect.x() + fw)), innerH);
			break;

		case SC_SpinBoxFrame:
			ret = sb->rect;
			break;

		default:
			break;
		}
		ret = visualRect(sb->direction, sb->rect, ret);
		break;
	}

	// SCROLLBAR
	// -------------------------------------------------------------------
	case CC_ScrollBar: {
		const QStyleOptionSlider *sb = qstyleoption_cast<const QStyleOptionSlider *>(opt);
		if (!sb || !sb->rect.isValid())
			break;

		const ScrollBarLayout l = computeScrollBarLayout(proxy(), sb, widget);
		const bool horizontal = (sb->orientation == Qt::Horizontal);
		const int totalLen = horizontal ? sb->rect.width() : sb->rect.height();

		switch (sc) {
		case SC_ScrollBarSubLine: {
			const void *target = styleTarget(sb, widget);
			if (l.threeButton && target && target == m_activeSubLineTarget && m_subLine2Active)
				ret = scrollBarSlice(sb, totalLen - l.arrow2Len, l.sub2Len);
			else
				ret = scrollBarSlice(sb, 0, l.sub1Len);
			break;
		}

		case SC_ScrollBarAddLine:
			ret = scrollBarSlice(sb, totalLen - l.addLen, l.addLen);
			break;

		case SC_ScrollBarSubPage:
			ret = scrollBarSlice(sb, l.sub1Len, l.sliderstart - l.sub1Len);
			break;

		case SC_ScrollBarAddPage:
			ret = scrollBarSlice(sb, l.sliderstart + l.sliderlen,
								 l.sub1Len + l.maxlen - (l.sliderstart + l.sliderlen));
			break;

		case SC_ScrollBarGroove:
			ret = scrollBarSlice(sb, l.sub1Len, l.maxlen);
			break;

		case SC_ScrollBarSlider:
			ret = scrollBarSlice(sb, l.sliderstart, l.sliderlen);
			break;

		default:
			break;
		}
		break;
	}

	// SLIDER
	// -------------------------------------------------------------------
	case CC_Slider: {
		const QStyleOptionSlider *sl = qstyleoption_cast<const QStyleOptionSlider *>(opt);
		if (!sl || sl->rect.isEmpty())
			break;

		const bool horizontal = (sl->orientation == Qt::Horizontal);
		const QSlider::TickPosition ticks = sl->tickPosition;
		const int x = sl->rect.x();
		const int y = sl->rect.y();
		const int w = sl->rect.width();
		const int h = sl->rect.height();

		int handleSize = proxy()->pixelMetric(PM_SliderThickness, sl, widget);
		int size = proxy()->pixelMetric(PM_SliderControlThickness, sl, widget);
		const int len = proxy()->pixelMetric(PM_SliderLength, sl, widget);

		handleSize = qMin(handleSize, horizontal ? h : w);
		size = qMin(size, handleSize);

		const int pos = sliderPositionFromValue(sl->minimum, sl->maximum, sl->sliderPosition,
												qMax(0, (horizontal ? w : h) - len),
												sl->upsideDown);

		switch (sc) {
		case SC_SliderGroove:
			if (horizontal) {
				if (ticks == QSlider::TicksBothSides)
					ret.setRect(x, y + (h - size) / 2, w, size);
				else if (ticks == QSlider::TicksAbove)
					ret.setRect(x, y + h - size - (handleSize - size) / 2, w, size);
				else
					ret.setRect(x, y + (handleSize - size) / 2, w, size);
			} else {
				if (ticks == QSlider::TicksBothSides)
					ret.setRect(x + (w - size) / 2, y, size, h);
				else if (ticks == QSlider::TicksAbove)
					ret.setRect(x + w - size - (handleSize - size) / 2, y, size, h);
				else
					ret.setRect(x + (handleSize - size) / 2, y, size, h);
			}
			break;

		case SC_SliderHandle:
			if (horizontal) {
				if (ticks == QSlider::TicksBothSides)
					ret.setRect(x + pos, y + (h - handleSize) / 2, len, handleSize);
				else if (ticks == QSlider::TicksAbove)
					ret.setRect(x + pos, y + h - handleSize, len, handleSize);
				else
					ret.setRect(x + pos, y, len, handleSize);
			} else {
				if (ticks == QSlider::TicksBothSides)
					ret.setRect(x + (w - handleSize) / 2, y + pos, handleSize, len);
				else if (ticks == QSlider::TicksAbove)
					ret.setRect(x + w - handleSize, y + pos, handleSize, len);
				else
					ret.setRect(x, y + pos, handleSize, len);
			}
			break;

		default:
			break;
		}
		ret = visualRect(sl->direction, sl->rect, ret);
		break;
	}

	default: {
		ret = QCommonStyle::subControlRect(control, opt, sc, widget);
		break;
	}
	}

	return ret;
}

QStyle::SubControl
KeramikStyle::hitTestComplexControl(ComplexControl control, const QStyleOptionComplex *opt,
									const QPoint &pos, const QWidget *widget) const
{
	if (control != CC_ScrollBar)
		return QCommonStyle::hitTestComplexControl(control, opt, pos, widget);

	const QStyleOptionSlider *sb = qstyleoption_cast<const QStyleOptionSlider *>(opt);
	if (!sb || !sb->rect.contains(pos))
		return SC_None;

	const ScrollBarLayout l = computeScrollBarLayout(proxy(), sb, widget);
	const void *target = styleTarget(sb, widget);

	if (l.threeButton) {
		const int totalLen = (sb->orientation == Qt::Horizontal) ? sb->rect.width() : sb->rect.height();
		const QRect subline2 = scrollBarSlice(sb, totalLen - l.arrow2Len, l.sub2Len);
		if (subline2.contains(pos)) {
			if (target) {
				m_activeSubLineTarget = target;
				m_subLine2Active = true;
			}
			return SC_ScrollBarSubLine;
		}
	}

	const bool savedActive = m_subLine2Active;
	if (target && target == m_activeSubLineTarget)
		m_subLine2Active = false;
	const SubControl ret = QCommonStyle::hitTestComplexControl(control, opt, pos, widget);
	if (ret != SC_ScrollBarSubLine && target && target == m_activeSubLineTarget)
		m_subLine2Active = savedActive;
	return ret;
}

int
KeramikStyle::pixelMetric(PixelMetric metric, const QStyleOption *opt,
						  const QWidget *widget) const
{
	int ret = 0;

	switch (metric) {
	// BUTTONS
	// -------------------------------------------------------------------
	case PM_ButtonMargin:
		ret = 4;
		break;

	case PM_ButtonDefaultIndicator:
		ret = 0;
		break;

	case PM_ButtonShiftHorizontal:
		ret = 0;
		break;

	case PM_ButtonShiftVertical:
		ret = 1;
		break;

	case PM_MenuButtonIndicator:
		ret = 13;
		break;

	// SLIDER
	// -------------------------------------------------------------------
	case PM_SliderLength: {
		ret = 12;
		if (const QStyleOptionSlider *sl = qstyleoption_cast<const QStyleOptionSlider *>(opt)) {
			const int space = (sl->orientation == Qt::Horizontal)
				? sl->rect.width() : sl->rect.height();
			if (space > 0 && space < ret)
				ret = space;
		}
		break;
	}

	case PM_SliderControlThickness: {
		ret = loader.size(keramik_slider).height() - 4;
		if (const QStyleOptionSlider *sl = qstyleoption_cast<const QStyleOptionSlider *>(opt)) {
			const int space = (sl->orientation == Qt::Horizontal)
				? sl->rect.height() : sl->rect.width();
			if (space > 0 && space < ret)
				ret = space;
		}
		break;
	}

	case PM_SliderThickness:
		ret = loader.size(keramik_slider).height();
		break;

	case PM_SliderTickmarkOffset: {
		const QStyleOptionSlider *sl = qstyleoption_cast<const QStyleOptionSlider *>(opt);
		if (!sl) {
			ret = QCommonStyle::pixelMetric(metric, opt, widget);
			break;
		}
		const bool horizontal = (sl->orientation == Qt::Horizontal);
		const int space = horizontal ? sl->rect.height() : sl->rect.width();
		int handleSize = proxy()->pixelMetric(PM_SliderThickness, sl, widget);
		int size = proxy()->pixelMetric(PM_SliderControlThickness, sl, widget);
		if (space > 0)
			handleSize = qMin(handleSize, space);
		size = qMin(size, handleSize);

		if (sl->tickPosition == QSlider::TicksBothSides)
			ret = qMax(0, (space - size) / 2);
		else if (sl->tickPosition == QSlider::TicksAbove)
			ret = qMax(0, space - size - (handleSize - size) / 2);
		else
			ret = (handleSize - size) / 2;
		break;
	}

	// CHECKBOXES / RADIO BUTTONS
	// -------------------------------------------------------------------
	case PM_ExclusiveIndicatorWidth:
		ret = loader.size(keramik_radiobutton_on).width();
		break;

	case PM_ExclusiveIndicatorHeight:
		ret = loader.size(keramik_radiobutton_on).height();
		break;

	case PM_IndicatorWidth:
		ret = loader.size(keramik_checkbox_on).width();
		break;

	case PM_IndicatorHeight:
		ret = loader.size(keramik_checkbox_on).height();
		break;

	// SCROLLBAR
	// -------------------------------------------------------------------
	case PM_ScrollBarExtent:
		ret = loader.size(keramik_scrollbar_vbar + KeramikGroove1).width();
		break;

	case PM_ScrollBarSliderMin:
		ret = loader.size(keramik_scrollbar_vbar + KeramikSlider1).height()
			+ loader.size(keramik_scrollbar_vbar + KeramikSlider3).height();
		break;

	// TABS
	// -------------------------------------------------------------------
	case PM_TabBarTabHSpace:
		ret = 24;
		break;

	case PM_TabBarTabVSpace:
		ret = 12;
		break;

	case PM_TabBarTabOverlap:
		ret = 0;
		break;

	case PM_TabBarTabShiftVertical: {
		if (const QStyleOptionTab *tb = qstyleoption_cast<const QStyleOptionTab *>(opt)) {
			if (tb->shape == QTabBar::RoundedSouth || tb->shape == QTabBar::TriangularSouth) {
				ret = 0;
				break;
			}
		}
		ret = 2;
		break;
	}

	// SPLITTER / FRAMES
	// -------------------------------------------------------------------
	case PM_DockWidgetSeparatorExtent:
	case PM_SplitterWidth:
		ret = 6;
		break;

	case PM_SpinBoxFrameWidth:
		ret = 1;
		break;

	case PM_DefaultFrameWidth:
		if (widget && widget->inherits("QComboBoxPrivateContainer"))
			ret = 4;
		else
			ret = 1;
		break;

	case PM_MenuBarPanelWidth:
	case PM_DockWidgetFrameWidth:
	case PM_ToolBarFrameWidth:
		ret = 1;
		break;

	// GENERAL
	// -------------------------------------------------------------------
	case PM_TitleBarHeight:
		ret = TITLE_BAR_H;
		break;

	case PM_MaximumDragDistance:
		ret = -1;
		break;

	case PM_MenuBarItemSpacing:
		ret = 5;
		break;

	case PM_ToolBarItemSpacing:
		ret = 0;
		break;

	case PM_MenuScrollerHeight:
		ret = proxy()->pixelMetric(PM_ScrollBarExtent, opt, widget);
		break;

	default:
		ret = QCommonStyle::pixelMetric(metric, opt, widget);
		break;
	}

	return ret;
}

QSize
KeramikStyle::sizeFromContents(ContentsType contents, const QStyleOption *opt,
							   const QSize &contentsSize,
							   const QWidget *widget) const
{
	QSize size(contentsSize);
	if (!opt)
		return size;

	switch (contents) {
	// PUSHBUTTON SIZE
	// -------------------------------------------------------------------
	case CT_PushButton: {
		const QStyleOptionButton *btn = qstyleoption_cast<const QStyleOptionButton *>(opt);
		if (!btn)
			break;

		const int bm = proxy()->pixelMetric(PM_ButtonMargin, btn, widget);
		const int w = contentsSize.width() + 2 * bm;
		const int h = contentsSize.height() + 2 * bm;
		if (btn->text.isEmpty() && contentsSize.width() < 32) {
			size = QSize(w, h);
			break;
		}
		size = QSize(w + 30, h + 5);
		break;
	}

	// TOOLBUTTON SIZE
	// -------------------------------------------------------------------
	case CT_ToolButton: {
		const bool onToolbar = widget && widget->parentWidget() && widget->parentWidget()->inherits("QToolBar");
		if (!onToolbar)
			size = QSize(contentsSize.width() + 12, contentsSize.height() + 10);
		else
			size = QCommonStyle::sizeFromContents(contents, opt, contentsSize, widget);
		break;
	}

	// COMBOBOX SIZE
	// -------------------------------------------------------------------
	case CT_ComboBox: {
		const QStyleOptionComboBox *cb = qstyleoption_cast<const QStyleOptionComboBox *>(opt);
		if (!cb)
			break;

		const int arrow = 11 + loader.size(keramik_ripple).width();
		size = QSize(contentsSize.width() + arrow + (cb->editable ? 26 : 22),
					 contentsSize.height() + 10);
		break;
	}

	// MENU ITEM / MENUBAR ITEM SIZE
	// -------------------------------------------------------------------
	case CT_MenuItem: {
		const QStyleOptionMenuItem *menuitem = qstyleoption_cast<const QStyleOptionMenuItem *>(opt);
		if (!menuitem)
			break;

		if (menuitem->menuItemType == QStyleOptionMenuItem::Separator) {
			if (menuitem->text.isEmpty())
				size = QSize(30, 3);
			else
				size = QSize(contentsSize.width() + 16, menuitem->fontMetrics.height() + 4);
			break;
		}

		int w = contentsSize.width();
		int h = contentsSize.height();

		h = qMax(h, 16 + 2 * MENU_ITEM_FRAME + 2 * MENU_VMARGIN);
		h = qMax(h, menuitem->fontMetrics.height() + 2 * MENU_VMARGIN + 2 * MENU_ITEM_FRAME);
		if (!menuitem->icon.isNull()) {
			const int iconExtent = proxy()->pixelMetric(PM_SmallIconSize, menuitem, widget);
			h = qMax(h, menuitem->icon.actualSize(QSize(iconExtent, iconExtent)).height()
						+ 2 * MENU_ITEM_FRAME + 2 * MENU_VMARGIN);
		}

		if (menuitem->text.contains(u'\t'))
			w += MENU_HMARGIN + MENU_ITEM_FRAME * 2 + 7;
		else if (menuitem->menuItemType == QStyleOptionMenuItem::SubMenu)
			w += 2 * MENU_ARROW_HMARGIN;

		const int maxpmw = menuitem->maxIconWidth;
		const bool checkable = menuitem->menuHasCheckableItems;
		if (maxpmw)
			w += maxpmw + 6;
		if (checkable && maxpmw < 20)
			w += 20 - maxpmw;
		if (checkable || maxpmw > 0)
			w += 12;

		w += MENU_RIGHT_BORDER;

		size = QSize(w, h);
		break;
	}

	case CT_MenuBarItem: {
		const QStyleOptionMenuItem *menuitem = qstyleoption_cast<const QStyleOptionMenuItem *>(opt);
		if (!menuitem)
			break;

		int h = qMax(16, menuitem->fontMetrics.height());
		if (!menuitem->icon.isNull()) {
			const int iconExtent = proxy()->pixelMetric(PM_SmallIconSize, menuitem, widget);
			h = qMax(h, menuitem->icon.actualSize(QSize(iconExtent, iconExtent)).height());
		}
		h += 2 * MENU_ITEM_FRAME + 2 * MENU_VMARGIN;

		const int w = contentsSize.width() + 2 * MENU_ITEM_FRAME + 2 * 3;
		size = QSize(w, h);
		break;
	}

	// SCROLLBAR SIZE
	// -------------------------------------------------------------------
	case CT_ScrollBar: {
		const QStyleOptionSlider *sb = qstyleoption_cast<const QStyleOptionSlider *>(opt);
		if (!sb)
			break;

		if (!proxy()->styleHint(SH_ScrollBar_Transient, sb, widget)) {
			const int sbextent = proxy()->pixelMetric(PM_ScrollBarExtent, sb, widget);
			if (sb->orientation == Qt::Horizontal)
				size.rwidth() += sbextent;
			else
				size.rheight() += sbextent;
		}
		break;
	}

	// SLIDER SIZE
	// -------------------------------------------------------------------
	case CT_Slider: {
		const QStyleOptionSlider *slider = qstyleoption_cast<const QStyleOptionSlider *>(opt);
		if (!slider)
			break;

		const int thickness = proxy()->pixelMetric(PM_SliderThickness, slider, widget);
		const bool horizontal = (slider->orientation == Qt::Horizontal);
		size = QCommonStyle::sizeFromContents(contents, slider, contentsSize, widget).expandedTo(
			QSize(horizontal ? 0 : thickness, horizontal ? thickness : 0));
		break;
	}

	default: {
		size = QCommonStyle::sizeFromContents(contents, opt, contentsSize, widget);
		break;
	}
	}

	return size;
}

int
KeramikStyle::styleHint(StyleHint sh, const QStyleOption *opt,
						const QWidget *widget,
						QStyleHintReturn *hret) const
{
	int ret;

	switch (sh) {
	case SH_EtchDisabledText:
	case SH_ScrollBar_MiddleClickAbsolutePosition:
	case SH_Slider_SnapToValue:
	case SH_PrintDialog_RightAlignButtons:
	case SH_FontDialog_SelectAssociatedText:
	case SH_Menu_MouseTracking:
	case SH_Menu_SloppySubMenus:
	case SH_Menu_Scrollable:
	case SH_MenuBar_AltKeyNavigation:
#if QT_VERSION >= QT_VERSION_CHECK(6, 11, 0)
	case SH_ComboBox_ListMouseTracking_Current:
#else
	case SH_ComboBox_ListMouseTracking:
#endif
	case SH_MenuBar_MouseTracking: {
		ret = true;
		break;
	}

	case SH_Menu_AllowActiveAndDisabled:
	case SH_ItemView_ChangeHighlightOnFocus:
	case SH_Slider_SloppyKeyEvents:
	case SH_MainWindow_SpaceBelowMenuBar: {
		ret = false;
		break;
	}

	case SH_Menu_SubMenuPopupDelay: {
		ret = 100;
		break;
	}

	default: {
		ret = QCommonStyle::styleHint(sh, opt, widget, hret);
		break;
	}
	}

	return ret;
}
