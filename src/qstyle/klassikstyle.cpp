/*
   SPDX-FileCopyrightText: 2026-2027 neeeeow <https://github.com/neeeeow>
 
   SPDX-FileCopyrightText: 2001-2002 Karol Szwed <gallium@kde.org>
   SPDX-FileCopyrightText: 2001-2002 Fredrik Höglund <fredrik@kde.org>
   SPDX-FileCopyrightText: 2001 Martijn Klingens <klingens@kde.org>
   SPDX-FileCopyrightText: 2000 Daniel M. Duley <mosfet@kde.org>
   SPDX-FileCopyrightText: 2000 Dirk Mueller <mueller@kde.org>
  
   SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "klassikstyle.h"
#include "bitmaps.h"

#include <QStyleOption>

#include <qdrawutil.h>
#define slots Q_SLOTS
#include <private/qcommonstyle_p.h>
#undef slots

// constants used for calculating menu item geometry
#define MENU_HMARGIN 3
#define MENU_VMARGIN 1 // compared to KDE 3's highcolor, we add some padding here
#define MENU_ITEM_FRAME 1
#define MENU_ACCEL_SPACING 12
#define MENU_ARROW_HMARGIN 6

static qreal
getDpr(const QPainter *p) {		
	return p->device() ? p->device()->devicePixelRatio() : 1.0;
}

static QRect
scalePainter(QPainter *p, const QRect &rect)
{
	/* Scales a given QPainter and QRect (over which the QPainter draws),
	   returning the scaled QRect painting area */
	const qreal dpr = getDpr(p);
	if (qFuzzyCompare(dpr, qreal(1.0)))
		return rect;

	const QTransform dt = p->deviceTransform();
	if (dt.type() > QTransform::TxScale || !dt.isInvertible()
		|| dt.m11() <= 0 || dt.m22() <= 0
		|| (qFuzzyCompare(dt.m11(), qreal(1.0)) && qFuzzyCompare(dt.m22(), qreal(1.0))))
		// if the device has rotate, shear, or projection transformations, then we don't do anything.
		// we also skip non-invertable and unscaled transforms.
		return rect;

	// Invert the device transform
	p->setWorldTransform(dt.inverted(), true);

	// Scale the QRect
	const QRectF mapped = dt.mapRect(QRectF(rect));
	const int x1 = qRound(mapped.left());
	const int y1 = qRound(mapped.top());
	const int x2 = qRound(mapped.right());
	const int y2 = qRound(mapped.bottom());
	return QRect(x1, y1, x2 - x1, y2 - y1);
}

static void
kDrawBeButton(QPainter *p, const QRect &r, const QPalette &pal,
							bool sunken, const QBrush *fill)
{
	if (!p || r.isEmpty())
		return;
	
	p->save();	
	int x,y,w,h;
	scalePainter(p, r).getRect(&x, &y, &w, &h);

	const int x2 = x+w-1;
	const int y2 = y+h-1;
    p->setPen(pal.dark().color());
    p->drawLine(x+1, y, x2-1, y);
    p->drawLine(x, y+1, x, y2-1);
    p->drawLine(x+1, y2, x2-1, y2);
    p->drawLine(x2, y+1, x2, y2-1);

    if(!sunken){
        p->setPen(pal.light().color());
        p->drawLine(x+2, y+2, x2-1, y+2);
        p->drawLine(x+2, y+3, x2-2, y+3);
        p->drawLine(x+2, y+4, x+2, y2-1);
        p->drawLine(x+3, y+4, x+3, y2-2);
    }
    else{
        p->setPen(pal.mid().color());
        p->drawLine(x+2, y+2, x2-1, y+2);
        p->drawLine(x+2, y+3, x2-2, y+3);
        p->drawLine(x+2, y+4, x+2, y2-1);
        p->drawLine(x+3, y+4, x+3, y2-2);
    }


    p->setPen(sunken? pal.light().color() : pal.mid().color());
    p->drawLine(x2-1, y+2, x2-1, y2-1);
    p->drawLine(x+2, y2-1, x2-1, y2-1);

    p->setPen(pal.mid().color());
    p->drawLine(x+1, y+1, x2-1, y+1);
    p->drawLine(x+1, y+2, x+1, y2-1);
    p->drawLine(x2-2, y+3, x2-2, y2-2);

    if(fill) {
        p->fillRect(x+4, y+4, w-6, h-6, *fill);
	}
	p->restore();
}

static void
colorBitmaps(QPainter *p, const QPalette &palette, int x, int y, int w,
			 int h, bool isXBitmaps, const uchar *lightColor,
			 const uchar *midColor, const uchar *midlightColor,
			 const uchar *darkColor, const uchar *blackColor,
			 const uchar *whiteColor)
{

	const uchar *data[]={lightColor, midColor, midlightColor, darkColor,
		blackColor, whiteColor};
	
	const QColor colors[]={palette.light().color(), palette.mid().color(), palette.midlight().color(),
		palette.dark().color(), Qt::black, Qt::white};

	int i;
	QBitmap b;
	for(i=0; i < 6; ++i){
		if(data[i]){
			b = QBitmap::fromData(QSize(w,h), data[i],
								  isXBitmaps ? QImage::Format_MonoLSB
								  : QImage::Format_Mono);
			b.setMask(b);
			p->setPen(colors[i]);
			p->drawPixmap(x, y, b);
		}
	}
}

KlassikStyle::KlassikStyle(StyleType type)
	: QCommonStyle(), m_styleType(type) {}

void
KlassikStyle::polish(QWidget *widget)
{
	if (widget && widget->inherits("QAbstractButton"))
		widget->setAttribute(Qt::WA_Hover, true);
	
	QCommonStyle::polish(widget);
}

void
KlassikStyle::unpolish(QWidget *widget)
{
	if (widget && widget->inherits("QAbstractButton"))
		widget->setAttribute(Qt::WA_Hover, false);
	
	QCommonStyle::unpolish(widget);
}

void
KlassikStyle::renderGradient(QPainter *p, const QRect &r, const QColor &color,
							 bool horizontal) const
{
	if (!p || r.isEmpty())
		return;
	
	if (m_styleType == HighColor) {
		const QColor ca = color.lighter(110);
		const QColor cb = color.darker(110);

		QLinearGradient gradient(0, 0, horizontal ? 1 : 0, horizontal ? 0 : 1);
		gradient.setCoordinateMode(QGradient::ObjectBoundingMode);
		gradient.setColorAt(0, ca);
		gradient.setColorAt(1, cb);

		p->fillRect(r, gradient);
	} else
		p->fillRect(r, color);
}

void
KlassikStyle::drawPrimitive(PrimitiveElement pe, const QStyleOption *opt,
							QPainter *p, const QWidget *widget) const
{
	if (!p || !opt)
		return;

	const bool down = opt->state & State_Sunken;
	const bool on   = opt->state & State_On;
	
	switch (pe) {
	// BUTTONS
	// -------------------------------------------------------------------
	case PE_FrameDefaultButton: {
		if (opt->rect.isEmpty() || m_styleType == StyleType::HighColor)
			break;
		
		p->save();
		int x1, y1, x2, y2;
		scalePainter(p, opt->rect).getCoords( &x1, &y1, &x2, &y2 );
				
		// Button default indicator
		p->setPen( opt->palette.shadow().color() );
		p->drawLine( x1+1, y1, x2-1, y1 );
		p->drawLine( x1, y1+1, x1, y2-1 );
		p->drawLine( x1+1, y2, x2-1, y2 );
		p->drawLine( x2, y1+1, x2, y2-1 );

		p->restore();
		break;
	}

	case PE_IndicatorButtonDropDown:
	case PE_PanelButtonTool: {
		if (opt->rect.isEmpty())
			break;
		p->save();
		
		const bool sunken = on || down;
		int  x,y,w,h;
		scalePainter(p, opt->rect).getRect(&x, &y, &w, &h);
		const int x2 = x+w-1;
		const int y2 = y+h-1;

		// Outer frame (round style)
		p->setPen(opt->palette.shadow().color());
		p->drawLine(x+1,y,x2-1,y);
		p->drawLine(x,y+1,x,y2-1);
		p->drawLine(x+1,y2,x2-1,y2);
		p->drawLine(x2,y+1,x2,y2-1);

		// Bevel
		p->setPen(sunken ? opt->palette.mid().color() : opt->palette.light().color());
		p->drawLine(x+1, y+1, x2-1, y+1);
		p->drawLine(x+1, y+1, x+1, y2-1);
		p->setPen(sunken ? opt->palette.light().color() : opt->palette.mid().color());
		p->drawLine(x+2, y2-1, x2-1, y2-1);
		p->drawLine(x2-1, y+2, x2-1, y2-1);

		p->fillRect(x+2, y+2, w-4, h-4, opt->palette.button());
		
		p->restore();
		break;
	}

	// PUSH BUTTON
	// -------------------------------------------------------------------
	case PE_PanelButtonCommand: {
		if (opt->rect.isEmpty())
			break;
		const bool sunken = on || down;
		const bool flat = !(opt->state & (State_Raised | State_Sunken));

		if (sunken)
			kDrawBeButton(p, opt->rect, opt->palette, true, &opt->palette.mid());
		else if (opt->state & State_MouseOver && !flat) {
			QBrush brush(opt->palette.button().color().lighter(110));
			kDrawBeButton(p, opt->rect, opt->palette, false, &brush);
		} else if (flat) {
			p->save();
			const QRect r = scalePainter(p, opt->rect);
			int x, y, w, h;
			r.getRect(&x, &y, &w, &h);
			const int x2 = x + w - 1;
			const int y2 = y + h - 1;

			if (opt->state & State_MouseOver)
				p->fillRect(r, opt->palette.button().color().lighter(110));
			else
				renderGradient(p, r, opt->palette.button().color(), false);

			p->setPen(opt->palette.button().color().lighter(75));
			p->drawLine(x, y, x2, y);
			p->drawLine(x, y, x, y2);
			p->drawLine(x, y2, x2, y2);
			p->drawLine(x2, y, x2, y2);

			p->restore();
		} else if (m_styleType == HighColor) {
			p->save();			
			int  x, y, w, h;
			scalePainter(p, opt->rect).getRect(&x, &y, &w, &h);
			const int x2 = x+w-1;
			const int y2 = y+h-1;
			
			p->setPen(opt->palette.shadow().color());
			p->drawLine(x+1, y, x2-1, y);
			p->drawLine(x+1, y2, x2-1, y2);
			p->drawLine(x, y+1, x, y2-1);
			p->drawLine(x2, y+1, x2, y2-1);

			p->setPen(opt->palette.light().color());
			p->drawLine(x+2, y+2, x2-1, y+2);
			p->drawLine(x+2, y+3, x2-2, y+3);
			p->drawLine(x+2, y+4, x+2, y2-1);
			p->drawLine(x+3, y+4, x+3, y2-2);

			p->setPen(opt->palette.mid().color());
			p->drawLine(x2-1, y+2, x2-1, y2-1);
			p->drawLine(x+2, y2-1, x2-1, y2-1);

			p->drawLine(x+1, y+1, x2-1, y+1);
			p->drawLine(x+1, y+2, x+1, y2-1);
			p->drawLine(x2-2, y+3, x2-2, y2-2);

			renderGradient(p, QRect(x+4, y+4, w-6, h-6),
						   opt->palette.button().color(), false);
			p->restore();

		} else
			kDrawBeButton(p, opt->rect, opt->palette, false, &opt->palette.button());
		
		break;
	}

	// BEVELS
	// -------------------------------------------------------------------
	case PE_PanelButtonBevel: {
		if (opt->rect.isEmpty())
			break;
		p->save();			

		int x,y,w,h;		
		const QRect r = scalePainter(p, opt->rect);
		r.getRect(&x, &y, &w, &h);
		const bool sunken = on || down;
		const int x2 = x+w-1;
		const int y2 = y+h-1;

		// Outer frame
		p->setPen(opt->palette.shadow().color());
		p->setBrush(Qt::NoBrush);
		p->drawRect(r.adjusted(0,0,-1,-1));

		// Bevel
		p->setPen(sunken ? opt->palette.mid().color() : opt->palette.light().color());
		p->drawLine(x+1, y+1, x2-1, y+1);
		p->drawLine(x+1, y+1, x+1, y2-1);
		p->setPen(sunken ? opt->palette.light().color() : opt->palette.mid().color());
		p->drawLine(x+2, y2-1, x2-1, y2-1);
		p->drawLine(x2-1, y+2, x2-1, y2-1);

		if (w > 4 && h > 4) {			
			if (sunken)
				p->fillRect(x+2, y+2, w-4, h-4, opt->palette.button().color());
			else
				renderGradient( p, QRect(x+2, y+2, w-4, h-4),
								opt->palette.button().color(), opt->state & State_Horizontal );
		}

		p->restore();
		break;
	}	   
		
	// CHECKBOX (indicator)
	// -------------------------------------------------------------------
	case PE_IndicatorCheckBox: {
		if (opt->rect.isEmpty())
			break;
		const bool enabled  = opt->state & State_Enabled;
		const bool nochange = opt->state & State_NoChange;
			
	    QBitmap xBmp = QBitmap::fromData(QSize(7, 7), x_bits, QImage::Format_MonoLSB);
		xBmp.setMask(xBmp);

		p->save();
		int x,y,w,h;
		scalePainter(p, opt->rect).getRect(&x, &y, &w, &h);
		const int x2 = x+w-1;
		const int y2 = y+h-1;

		p->setPen(opt->palette.mid().color());
		p->drawLine(x, y, x2, y);
		p->drawLine(x, y, x, y2);

		p->setPen(opt->palette.light().color());
		p->drawLine(x2, y+1, x2, y2);
		p->drawLine(x+1, y2, x2, y2);

		p->setPen(opt->palette.shadow().color());
		p->drawLine(x+1, y+1, x2-1, y+1);
		p->drawLine(x+1, y+1, x+1, y2-1);

		p->setPen(opt->palette.midlight().color());
		p->drawLine(x2-1, y+2, x2-1, y2-1);
		p->drawLine(x+2, y2-1, x2-1, y2-1);

		if ( enabled )
			p->fillRect(x+2, y+2, w-4, h-4, 
						down ? opt->palette.button().color(): opt->palette.base());
		else
			p->fillRect(x+2, y+2, w-4, h-4, opt->palette.window());

		if (!(opt->state & State_Off)) {
			if (on) {
				p->setPen(nochange ? opt->palette.dark().color() : opt->palette.text().color());
				const int xoffset = w/2 - 3;
				const int yoffset = h/2 - 3;
				p->drawPixmap(x+xoffset, y+yoffset, xBmp);
			}
			else {
				p->setPen(opt->palette.shadow().color());
				p->setBrush(Qt::NoBrush);
				p->drawRect(x+2, y+2, w-5, h-5);
				const int my = y + h / 2;
				p->setPen(nochange ? opt->palette.text().color() : opt->palette.dark().color());
				p->drawLine(x+3, my-2, x+w-4, my-2);
				p->drawLine(x+3, my, x+w-4, my);
				p->drawLine(x+3, my+2, x+w-4, my+2);
			}
		}

		p->restore();
		break;
	}
		
	// RADIOBUTTON (exclusive indicator)
	// -------------------------------------------------------------------
	case PE_IndicatorRadioButton: {
		if (opt->rect.isEmpty())
			break;

		QBitmap centerBmp = QBitmap::fromData(QSize(13, 13), radiooff_center_bits, QImage::Format_MonoLSB);
		centerBmp.setMask( centerBmp );
		
		QPixmap radio(13,13);
		radio.fill(Qt::transparent);
		QPainter radioPainter(&radio);
		colorBitmaps(&radioPainter, opt->palette, 0, 0, radio.width(), radio.height(), true, radiooff_light_bits, radiooff_gray_bits,
					 nullptr, radiooff_dgray_bits, nullptr, nullptr);

		// The center fill of the indicator (grayed out when disabled)
		if ( opt->state & State_Enabled )
			radioPainter.setPen( down ? opt->palette.button().color() : opt->palette.base().color() );
		else
			radioPainter.setPen( opt->palette.window().color() );
		radioPainter.drawPixmap( 0, 0, centerBmp );

		// Indicator "dot"
		if ( on ) {
			const QColor color = opt->state & State_NoChange ?
				opt->palette.dark().color() : opt->palette.text().color();
				
			radioPainter.setPen(color);
			radioPainter.drawLine(5, 4, 7, 4);
			radioPainter.drawLine(4, 5, 4, 7);
			radioPainter.drawLine(5, 8, 7, 8);
			radioPainter.drawLine(8, 5, 8, 7);
			radioPainter.fillRect(5, 5, 3, 3, color);
		}
		radioPainter.end();

		// Apply the radio button mask
		QBitmap mask = QBitmap::fromData(QSize(13, 13), radiomask_bits, QImage::Format_MonoLSB);
		radio.setMask(mask);

		p->save();
		const QRect r = scalePainter(p, opt->rect);
		const int xoffset = r.width() / 2 - radio.width() / 2;
		const int yoffset = r.height() / 2 - radio.height() / 2;	
		p->drawPixmap(r.x() + xoffset, r.y() + yoffset, radio);
		p->restore();
		
		break;
	}

	// DOCKWINDOW HANDLES
	// -------------------------------------------------------------------
	case PE_IndicatorDockWidgetResizeHandle: {
		if (opt->rect.isEmpty())
			break;
		
		p->save();
		int x,y,w,h;
		scalePainter(p, opt->rect).getRect(&x, &y, &w, &h);
		const int x2 = x+w-1;
		const int y2 = y+h-1;		

		p->setPen(opt->palette.dark().color());
		p->setBrush(Qt::NoBrush);
		p->drawRect(x, y, w-1, h-1);
		p->setPen(opt->palette.window().color());
		p->drawPoint(x, y);
		p->drawPoint(x2, y);
		p->drawPoint(x, y2);
		p->drawPoint(x2, y2);
		p->setPen(opt->palette.light().color());
		p->drawLine(x+1, y+1, x+1, y2-1);
		p->drawLine(x+1, y+1, x2-1, y+1);
		p->setPen(opt->palette.midlight().color());
		p->drawLine(x+2, y+2, x+2, y2-2);
		p->drawLine(x+2, y+2, x2-2, y+2);
		p->setPen(opt->palette.mid().color());
		p->drawLine(x2-1, y+1, x2-1, y2-1);
		p->drawLine(x+1, y2-1, x2-1, y2-1);

		p->fillRect(x+3, y+3, w-5, h-5, opt->palette.window());
		p->restore();
		break;
	}

	// FOCUS RECT
	// -------------------------------------------------------------------
	case PE_FrameFocusRect: {
		const QStyleOptionFocusRect *fropt = qstyleoption_cast<const QStyleOptionFocusRect *>(opt);
		if (!fropt || fropt->rect.isEmpty())
			break;
		p->save();
		const QRect r = scalePainter(p, fropt->rect);
			
		p->setBackgroundMode(Qt::TransparentMode);
		QColor bg_col = fropt->backgroundColor;
		if (!bg_col.isValid())
			bg_col = p->background().color();
		// Create an "XOR" color.
		const QColor patternCol((bg_col.red() ^ 0xff) & 0xff,
								(bg_col.green() ^ 0xff) & 0xff,
								(bg_col.blue() ^ 0xff) & 0xff);
		p->setBrush(QBrush(patternCol, Qt::Dense4Pattern));
		p->setBrushOrigin(r.topLeft());
		p->setPen(Qt::NoPen);
		p->drawRect(r.left(), r.top(), r.width(), 1);    // Top
		p->drawRect(r.left(), r.bottom(), r.width(), 1); // Bottom
		p->drawRect(r.left(), r.top(), 1, r.height());   // Left
		p->drawRect(r.right(), r.top(), 1, r.height());  // Right
		p->restore();
		break;
	}

	// GENERAL PANELS / FRAMES
	// -------------------------------------------------------------------
	case PE_Frame:
	case PE_FrameMenu:
	case PE_FrameWindow:
	case PE_FrameDockWidget:
	case PE_FrameLineEdit: {
        const QStyleOptionFrame *fopt = qstyleoption_cast<const QStyleOptionFrame *>(opt);
        const int lw = (!fopt || pe == PE_Frame)
            ? proxy()->pixelMetric(PM_DefaultFrameWidth, opt, widget)
            : fopt->lineWidth;
		if (lw == 2) {
			if (opt->rect.isEmpty())
				break;
			
			p->save();
			int x,y,w,h;
			scalePainter(p, opt->rect).getRect(&x, &y, &w, &h);
			const int x2 = x+w-1;
			const int y2 = y+h-1;
			
			p->setPen(down ? opt->palette.light().color() : opt->palette.dark().color());
			p->drawLine(x, y2, x2, y2);
			p->drawLine(x2, y, x2, y2);
			p->setPen(down ? opt->palette.mid().color() : opt->palette.light().color());
			p->drawLine(x, y, x2, y);
			p->drawLine(x, y, x, y2);
			p->setPen(down ? opt->palette.midlight().color() : opt->palette.mid().color());
			p->drawLine(x+1, y2-1, x2-1, y2-1);
			p->drawLine(x2-1, y+1, x2-1, y2-1);
			p->setPen(down ? opt->palette.dark().color() : opt->palette.midlight().color());
			p->drawLine(x+1, y+1, x2-1, y+1);
			p->drawLine(x+1, y+1, x+1, y2-1);
			p->restore();
		} else
		    QCommonStyle::drawPrimitive(pe, opt, p, widget);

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

	case PE_PanelMenu: {
		if (opt->rect.isEmpty())
			break;
		p->fillRect(opt->rect, opt->palette.button());
		break;
	}

	// MENU / TOOLBAR PANEL
    // -------------------------------------------------------------------
	case PE_PanelMenuBar:
	case PE_PanelToolBar: {
		if (opt->rect.isEmpty())
			break;
		p->save();
		int x,y,w,h;
		scalePainter(p, opt->rect).getRect(&x, &y, &w, &h);
		const int x2 = x+w-1;
		const int y2 = y+h-1;

		p->setPen(opt->palette.light().color());
		p->drawLine(x, y, x2-1, y);
		p->drawLine(x, y, x, y2-1);
		p->setPen(opt->palette.dark().color());
		p->drawLine(x, y2, x2, y2);
		p->drawLine(x2, y, x2, y2);

		// ### Qt should specify Style_Horizontal where appropriate
		renderGradient( p, QRect(x+1, y+1, w-2, h-2),
						opt->palette.button().color(), 
						(w < h) && (pe != PE_PanelMenuBar) );
		p->restore();
		
		break;
	}

	// TOOLBAR SEPARATOR
	// -------------------------------------------------------------------
	case PE_IndicatorToolBarSeparator: {
		if (opt->rect.isEmpty())
			break;
		renderGradient( p, opt->rect, opt->palette.button().color(),
						!(opt->state & State_Horizontal));

		p->save();
		int x, y, w, h;
		scalePainter(p, opt->rect).getRect(&x, &y, &w, &h);

		if ( !(opt->state & State_Horizontal) ) {
			const int my = y + h / 2;
			p->setPen(opt->palette.mid().color());
			p->drawLine(x + 4, my, x + w - 5, my);
			p->setPen(opt->palette.light().color());
			p->drawLine(x + 4, my + 1, x + w - 5, my + 1);
		} else {
			const int mx = x + w / 2;
			p->setPen(opt->palette.mid().color());
			p->drawLine(mx, y + 4, mx, y + h - 5);
			p->setPen(opt->palette.light().color());
			p->drawLine(mx + 1, y + 4, mx + 1, y + h - 5);
		}
		p->restore();
		break;
	}

	// TOOLBAR HANDLE
	// -------------------------------------------------------------------
	case PE_IndicatorToolBarHandle: {
		if (opt->rect.isEmpty())
			break;
		renderGradient( p, opt->rect, opt->palette.button().color(),
						!(opt->state & State_Horizontal));
		p->save();
		int x,y,w,h;
		scalePainter(p, opt->rect).getRect(&x, &y, &w, &h);
		const int x2 = x+w-1;
		const int y2 = y+h-1;

		if (opt->state & State_Horizontal) {
			const int sx = x + (w - 6) / 2;
			p->setPen(opt->palette.light().color());
			p->drawLine(sx, y+4, sx, y2-4);
			p->drawLine(sx+2, y+4, sx+2, y2-4);
			p->drawLine(sx+4, y+4, sx+4, y2-4);

			p->setPen(opt->palette.mid().color());
			p->drawLine(sx+1, y+4, sx+1, y2-4);
			p->drawLine(sx+3, y+4, sx+3, y2-4);
			p->drawLine(sx+5, y+4, sx+5, y2-4);
		} else {
			const int sy = y + (h - 6) / 2;
			p->setPen(opt->palette.light().color());
			p->drawLine(x+4, sy, x2-4, sy);
			p->drawLine(x+4, sy+2, x2-4, sy+2);
			p->drawLine(x+4, sy+4, x2-4, sy+4);

			p->setPen(opt->palette.mid().color());
			p->drawLine(x+4, sy+1, x2-4, sy+1);
			p->drawLine(x+4, sy+3, x2-4, sy+3);
			p->drawLine(x+4, sy+5, x2-4, sy+5);
		}
		p->restore();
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
		QPolygon a;

		if ( m_styleType != B3 ) {
			// HighColor & Default arrows
			switch(pe) {
			case PE_IndicatorArrowUp:
				a.setPoints(QCOORDARRLEN(u_arrow), u_arrow);
				break;

			case PE_IndicatorArrowDown:
				a.setPoints(QCOORDARRLEN(d_arrow), d_arrow);
				break;

			case PE_IndicatorArrowLeft:
				a.setPoints(QCOORDARRLEN(l_arrow), l_arrow);
				break;

			default:
				a.setPoints(QCOORDARRLEN(r_arrow), r_arrow);
				break;
			}
		} else {
			// B3 arrows
			switch(pe) {
			case PE_IndicatorArrowUp:
				a.setPoints(QCOORDARRLEN(B3::u_arrow), B3::u_arrow);
				break;

			case PE_IndicatorArrowDown:
				a.setPoints(QCOORDARRLEN(B3::d_arrow), B3::d_arrow);
				break;

			case PE_IndicatorArrowLeft:
				a.setPoints(QCOORDARRLEN(B3::l_arrow), B3::l_arrow);
				break;

			default:
				a.setPoints(QCOORDARRLEN(B3::r_arrow), B3::r_arrow);
				break;
			}
		}

		p->save();
		const QRect r = scalePainter(p, opt->rect);
		if ( down )
			p->translate( proxy()->pixelMetric( PM_ButtonShiftHorizontal, opt, widget ),
						  proxy()->pixelMetric( PM_ButtonShiftVertical, opt, widget ) );

		if ( opt->state & State_Enabled ) {
			a.translate( r.x() + r.width() / 2, r.y() + r.height() / 2 );
			p->setPen( opt->palette.buttonText().color() );
			p->drawLines( a );
		} else {
			a.translate( r.x() + r.width() / 2 + 1, r.y() + r.height() / 2 + 1 );
			p->setPen( opt->palette.light().color() );
			p->drawLines( a );
			a.translate( -1, -1 );
			p->setPen( opt->palette.mid().color() );
			p->drawLines( a );
		}
		p->restore();		
		break;
	}

	// PROGRESS CHUNK
	// -------------------------------------------------------------------
	case PE_IndicatorProgressChunk: {
		if (opt->rect.isEmpty())
			break;
		const bool horizontal = opt->state & State_Horizontal;
		if (m_styleType == HighColor) {
			QLinearGradient gradient(0, 0, horizontal ? 1 : 0, horizontal ? 0 : 1);
			gradient.setCoordinateMode(QGradient::ObjectBoundingMode);
			gradient.setColorAt(0, opt->palette.highlight().color().darker(150));
			gradient.setColorAt(1, opt->palette.highlight().color().lighter(150));
			p->fillRect(opt->rect, gradient);
		} else
			p->fillRect(opt->rect, opt->palette.highlight());
		break;
	}
		
	default: {
		QCommonStyle::drawPrimitive(pe, opt, p, widget);
		break;
	}
	}	
}

void
KlassikStyle::drawControl(ControlElement control, const QStyleOption *opt,
						  QPainter *p, const QWidget *widget) const
{
	if (!p || !opt)
		return;

	const bool down = opt->state & State_Sunken;
	const bool on   = opt->state & State_On;

	switch (control) {

	// HEADER SECTION
	// -------------------------------------------------------------------
	case CE_HeaderSection: {
		const QStyleOptionHeader *hdr = qstyleoption_cast<const QStyleOptionHeader *>(opt);
		if (!hdr || hdr->rect.isEmpty())
			break;
		const bool horizontal = hdr->orientation == Qt::Horizontal;

		p->save();
		int x,y,w,h;
		scalePainter(p, hdr->rect).getRect(&x, &y, &w, &h);
		const bool sunken = on || down;
		const int x2 = x+w-1;
		const int y2 = y+h-1;

		// Bevel
		p->setPen(sunken ? hdr->palette.mid().color() : hdr->palette.light().color());
		p->drawLine(x, y, x2-1, y);
		p->drawLine(x, y, x, y2-1);
		p->setPen(sunken ? hdr->palette.light().color() : hdr->palette.mid().color());
		p->drawLine(x+1, y2-1, x2-1, y2-1);
		p->drawLine(x2-1, y+1, x2-1, y2-1);
		p->setPen(hdr->palette.shadow().color());
		p->drawLine(x, y2, x2, y2);
		p->drawLine(x2, y, x2, y2);
		
		if (sunken)
			p->fillRect(x+1, y+1, w-3, h-3, hdr->palette.button());
		else
			renderGradient( p, QRect(x+1, y+1, w-3, h-3),
							hdr->palette.button().color(), !horizontal );

		p->restore();
		break;
	}
		
	// SCROLLBAR
	// -------------------------------------------------------------------
	case CE_ScrollBarSlider: {
		if (opt->rect.isEmpty())
			break;
		QStyle::State flags = opt->state;
		flags ^= State_Horizontal;

		// Draw a button bevel
		QStyleOptionButton btn;
		btn.palette = opt->palette;
		btn.rect = opt->rect;
	    btn.state = (flags | State_Enabled | State_Raised) & ~State_Sunken;
		proxy()->drawPrimitive(PE_PanelButtonBevel, &btn, p, widget);

		p->save();
		const QRect r = scalePainter(p, opt->rect);

		if ( m_styleType != B3 ) {
			// HighColor & Default scrollbar
			if (flags & State_Horizontal) {
				if (r.height() >= 15) {
					const int x = r.x()+3;
					const int y = r.y() + (r.height()-7)/2;
					const int x2 = r.right()-3;
					p->setPen(opt->palette.light().color());
					p->drawLine(x, y, x2, y);
					p->drawLine(x, y+3, x2, y+3);
					p->drawLine(x, y+6, x2, y+6);

					p->setPen(opt->palette.mid().color());
					p->drawLine(x, y+1, x2, y+1);
					p->drawLine(x, y+4, x2, y+4);
					p->drawLine(x, y+7, x2, y+7);
				}
			} else {
				if (r.width() >= 15) {
					const int y = r.y()+3;
					const int x = r.x() + (r.width()-7)/2;
					const int y2 = r.bottom()-3;
					p->setPen(opt->palette.light().color());
					p->drawLine(x, y, x, y2);
					p->drawLine(x+3, y, x+3, y2);
					p->drawLine(x+6, y, x+6, y2);

					p->setPen(opt->palette.mid().color());
					p->drawLine(x+1, y, x+1, y2);
					p->drawLine(x+4, y, x+4, y2);
					p->drawLine(x+7, y, x+7, y2);
				}
			}
		} else {
			// B3 scrollbar
			if (flags & State_Horizontal) {
				int buttons = 0;
					
				if (r.height() >= 36) buttons = 3;
				else if (r.height() >=24) buttons = 2;
				else if (r.height() >=16) buttons = 1;
					
				int x = r.x() + (r.width()-7) / 2;
				int y = r.y() + (r.height() - (buttons * 5) -
								 (buttons-1)) / 2;
				const int x2 = x + 7;
					
				for ( int i=0; i<buttons; i++, y+=6 )
				{
					p->setPen( opt->palette.mid().color() );
					p->drawLine( x+1, y, x2-1, y );
					p->drawLine( x, y+1, x, y+3 );
					p->setPen( opt->palette.light().color() );
					p->drawLine( x+1, y+1, x2-1, y+1 );
					p->drawLine( x+1, y+1, x+1, y+3 );
					p->setPen( opt->palette.dark().color() );
					p->drawLine( x+1, y+4, x2-1, y+4 );
					p->drawLine( x2, y+1, x2, y+3 );
				}
			} else {
				int buttons = 0;
					
				if (r.width() >= 36) buttons = 3;
				else if (r.width() >=24) buttons = 2;
				else if (r.width() >=16) buttons = 1;
					
				int x = r.x() + (r.width() - (buttons * 5) -
								 (buttons-1)) / 2;
				int y = r.y() + (r.height()-7) / 2;
				const int y2 = y + 7;
					
				for ( int i=0; i<buttons; i++, x+=6 )
				{
					p->setPen( opt->palette.mid().color() );
					p->drawLine( x+1, y, x+3, y );
					p->drawLine( x, y+1, x, y2-1 );
					p->setPen( opt->palette.light().color() );
					p->drawLine( x+1, y+1, x+3, y+1 );
					p->drawLine( x+1, y+1, x+1, y2-1 );
					p->setPen( opt->palette.dark().color() );
					p->drawLine( x+1, y2, x+3, y2 );
					p->drawLine( x+4, y+1, x+4, y2-1 );
				}
			}
		}

		p->restore();
		break;
	}

	case CE_ScrollBarAddPage:
	case CE_ScrollBarSubPage: {
		if (opt->rect.isEmpty())
			break;
		p->save();
		int x, y, w, h;
		scalePainter(p, opt->rect).getRect(&x, &y, &w, &h);
		const int x2 = x+w-1;
		const int y2 = y+h-1;

		if ( m_styleType != B3 ) {
			// HighColor & Default scrollbar				
			p->setPen(opt->palette.shadow().color());
				
			if (opt->state & State_Horizontal) {
				p->drawLine(x, y, x2, y);
				p->drawLine(x, y2, x2, y2);
				renderGradient(p, QRect(x, y+1, w, h-2),
							   opt->palette.mid().color(), false);
			} else {
				p->drawLine(x, y, x, y2);
				p->drawLine(x2, y, x2, y2);
				renderGradient(p, QRect(x+1, y, w-2, h),
							   opt->palette.mid().color(), true);
			}	
		} else {
			// B3 scrollbar				
			p->setPen( opt->palette.mid().color() );
				
			if (opt->state & State_Horizontal) {
				p->drawLine(x, y, x2, y);
				p->drawLine(x, y2, x2, y2);
				p->fillRect( QRect(x, y+1, w, h-2), 
							 down ? opt->palette.button().color() : opt->palette.midlight() );
			} else {
				p->drawLine(x, y, x, y2);
				p->drawLine(x2, y, x2, y2);
				p->fillRect( QRect(x+1, y, w-2, h), 
							 down ? opt->palette.button().color() : opt->palette.midlight() );
			}
		}
		p->restore();
		break;
	}

	case CE_ScrollBarAddLine:
	case CE_ScrollBarSubLine: {
		if (opt->rect.isEmpty())
			break;
		// Draw the button background
		QStyleOptionButton btn;
		btn.palette = opt->palette;
		btn.rect = opt->rect;
	    btn.state = (opt->state & State_Enabled) | ((opt->state & State_Sunken) ? State_Sunken : State_Raised);
		proxy()->drawPrimitive(PE_PanelButtonBevel, &btn, p, widget);

		// Draw the arrow
		QStyleOption arrow;
		arrow.palette = opt->palette;
		arrow.rect = opt->rect;
		arrow.state = opt->state;
		
		// Determine arrow PE to use
		const bool reverse = (opt->direction == Qt::RightToLeft);
		PrimitiveElement pe;
		if (opt->state & State_Horizontal) {
			if (control == CE_ScrollBarAddLine)
				pe = reverse ? PE_IndicatorArrowLeft : PE_IndicatorArrowRight;
			else
				pe = reverse ? PE_IndicatorArrowRight : PE_IndicatorArrowLeft;
		} else {
			if (control == CE_ScrollBarAddLine)
				pe = PE_IndicatorArrowDown;
			else
				pe = PE_IndicatorArrowUp;
		}

		proxy()->drawPrimitive(pe, &arrow, p, widget);		
		break;
	}

	// SPLITTER HANDLE
	// -------------------------------------------------------------------
	case CE_Splitter: {
		proxy()->drawPrimitive(PE_IndicatorDockWidgetResizeHandle, opt, p, widget);		
		break;
	}

	// PUSHBUTTON LABEL
	// -------------------------------------------------------------------
	case CE_PushButtonLabel: {
		const QStyleOptionButton *button = qstyleoption_cast<const QStyleOptionButton *>(opt);
		if (!button)
			break;

		const bool active = button->state & (State_On | State_Sunken);
		QRect textRect = button->rect;

		// Shift button contents if pushed.
		if ( active )
			textRect.translate(proxy()->pixelMetric(PM_ButtonShiftHorizontal, button, widget),
							   proxy()->pixelMetric(PM_ButtonShiftVertical, button, widget));

		// Does the button have a popup menu?
		if (button->features & QStyleOptionButton::HasMenu) {
			const int indicatorSize = proxy()->pixelMetric(PM_MenuButtonIndicator, button, widget);
			if (button->direction == Qt::LeftToRight)
				textRect.adjust(0, 0, -indicatorSize, 0);
			else
				textRect.adjust(indicatorSize, 0, 0, 0);
		}

		// Draw the icon if there is one
		if (!button->icon.isNull()) {
			const QIcon::Mode mode = button->state & State_Enabled ?
				((button->state & State_HasFocus) ? QIcon::Active : QIcon::Normal)
				: QIcon::Disabled;
			const QIcon::State state = (button->state & State_On) ? QIcon:: On : QIcon::Off;

			QSize iconSize = button->iconSize;
			if (!iconSize.isValid()) {
				const int iconExtent = proxy()->pixelMetric(PM_ButtonIconSize, button, widget);
				iconSize = QSize(iconExtent, iconExtent);
			}

			const QPixmap pixmap = button->icon.pixmap(iconSize, getDpr(p), mode, state);
			const int pixmapWidth = pixmap.width() / pixmap.devicePixelRatio();
			const int pixmapHeight = pixmap.height() / pixmap.devicePixelRatio();

			// Center the iconset if there's no text or pixmap
			QRect iconRect;
			int x, y, w, h;
			textRect.getRect(&x, &y, &w, &h);			
			if (button->text.isEmpty())
				iconRect.setRect( x + (w - pixmapWidth)  / 2, 
								  y + (h - pixmapHeight) / 2,
								  pixmapWidth, pixmapHeight);
			else
				iconRect.setRect( x + 4, y + (h - pixmapHeight) / 2,
								  pixmapWidth, pixmapHeight);
			iconRect = visualRect(button->direction, textRect, iconRect);

			if (button->direction == Qt::RightToLeft)
				textRect.adjust(0, 0, -(pixmapWidth + 4), 0);
			else
				textRect.adjust(pixmapWidth + 4, 0, 0, 0);

			proxy()->drawItemPixmap(p, iconRect, Qt::AlignCenter, pixmap);
		}

		int tf = Qt::AlignCenter | Qt::TextShowMnemonic;
		if (!proxy()->styleHint(SH_UnderlineShortcut, button, widget))
			tf |= Qt::TextHideMnemonic;

		// Make the label indicate if the button is a default button or not		
		if (active || (button->features & QStyleOptionButton::DefaultButton)) {
			int i;

			// Text shadow
			if (button->state & State_Enabled)
				for (i=0; i<2; i++)
					proxy()->drawItemText(p, textRect.translated(i + 1, 1), tf, button->palette, (button->state & State_Enabled),
										  button->text, active ? QPalette::Dark : QPalette::Mid);

			// Normal text
			for (i=0; i<2; i++)
				proxy()->drawItemText(p, textRect.translated(i,0), tf, button->palette, (button->state & State_Enabled),
									  button->text, active ? QPalette::Light : QPalette::ButtonText);
		} else
			proxy()->drawItemText(p, textRect, tf, button->palette, (button->state & State_Enabled),
								  button->text, QPalette::ButtonText);
						
		break;
	}

	// TABBAR TAB
	// -------------------------------------------------------------------
	case CE_TabBarTabShape: {
		const QStyleOptionTab *tb = qstyleoption_cast<const QStyleOptionTab *>(opt);
		if (!tb || tb->rect.isEmpty())
			break;

		p->save();
		const QTabBar::Shape tbs = tb->shape;
		const bool selected = tb->state & State_Selected;
		const QRect r = scalePainter(p, tb->rect);
		const int x = r.x(), y = r.y(), bottom = r.bottom(), right = r.right();

		switch (tbs) {
		case QTabBar::RoundedNorth: {
			if (!selected)
				p->translate(0,1);
			p->setPen(selected ? tb->palette.light().color() : tb->palette.shadow().color());
			p->drawLine(x, y+4, x, bottom);
			p->drawLine(x, y+4, x+4, y);
			p->drawLine(x+4, y, right-1, y);
			if (selected)
				p->setPen(tb->palette.shadow().color());
			p->drawLine(right, y+1, right, bottom);

			p->setPen(tb->palette.midlight().color());
			p->drawLine(x+1, y+4, x+1, bottom);
			p->drawLine(x+1, y+4, x+4, y+1);
			p->drawLine(x+5, y+1, right-2, y+1);

			if (selected) {
				p->setPen(tb->palette.mid().color());
				p->drawLine(right-1, y+1, right-1, bottom);
				p->setPen(tb->palette.window().color());
				p->drawLine(x+4, y+2, right-2, y+2);
				p->drawLine(x+3, y+3, right-2, y+3);
				p->fillRect(x+2, y+4, r.width()-4, r.height()-4, tb->palette.window());
			} else {
				p->setPen(tb->palette.mid().color());
				p->drawLine(x+4, y+2, right-1, y+2);
				p->drawLine(x+3, y+3, right-1, y+3);
				p->fillRect(x+2, y+4, r.width()-3, r.height()-6, tb->palette.mid());

				p->setPen(tb->palette.light().color());
				p->drawLine(x, bottom-1, right, bottom-1);
			}

			break;
		}

		case QTabBar::RoundedSouth: {
			if (!selected)
				p->translate(0,-1);
			p->setPen(selected ? tb->palette.light().color() : tb->palette.shadow().color());
			p->drawLine(x, bottom-4, x, y);
			if (selected)
				p->setPen(tb->palette.mid().color());
			p->drawLine(x, bottom-4, x+4, bottom);
			if (selected)
				p->setPen(tb->palette.shadow().color());
			p->drawLine(x+4, bottom, right-1, bottom);
			p->drawLine(right, bottom-1, right, y);

			p->setPen(tb->palette.midlight().color());
			p->drawLine(x+1, bottom-4, x+1, y);
			p->drawLine(x+1, bottom-4, x+4, bottom-1);
			p->drawLine(x+5, bottom-1, right-2, bottom-1);

			if (selected) {
				p->setPen(tb->palette.mid().color());
				p->drawLine(right-1, y, right-1, bottom-1);
				p->setPen(tb->palette.window().color());
				p->drawLine(x+4, bottom-2, right-2, bottom-2);
				p->drawLine(x+3, bottom-3, right-2, bottom-3);
				p->fillRect(x+2, y, r.width()-4, r.height()-4, tb->palette.window());
			} else {
				p->setPen(tb->palette.mid().color());
				p->drawLine(x+4, bottom-2, right-1, bottom-2);
				p->drawLine(x+3, bottom-3, right-1, bottom-3);
				p->fillRect(x+2, y+2, r.width()-3, r.height()-6, tb->palette.mid());
				p->translate(0,1);
				p->setPen(tb->palette.dark().color());
				p->drawLine(x, y, right, y);
			}
			break;
		}

		case QTabBar::TriangularNorth: {
			if (!selected)
				p->translate(0,1);
			p->setPen(selected ? tb->palette.light().color() : tb->palette.shadow().color());
			p->drawLine(x, bottom, x, y+6);
			p->drawLine(x, y+6, x+6, y);
			p->drawLine(x+6, y, right-6, y);
			if (selected)
				p->setPen(tb->palette.mid().color());
			p->drawLine(right-5, y+1, right-1, y+5);
			p->setPen(tb->palette.shadow().color());
			p->drawLine(right, y+6, right, bottom);

			p->setPen(tb->palette.midlight().color());
			p->drawLine(x+1, bottom, x+1, y+6);
			p->drawLine(x+1, y+6, x+6, y+1);
			p->drawLine(x+6, y+1, right-6, y+1);
			p->drawLine(right-5, y+2, right-2, y+5);
			p->setPen(tb->palette.mid().color());
			p->drawLine(right-1, y+6, right-1, bottom);

			QPolygon a(6);
			a.setPoint(0, x+2, bottom);
			a.setPoint(1, x+2, y+7);
			a.setPoint(2, x+7, y+2);
			a.setPoint(3, right-7, y+2);
			a.setPoint(4, right-2, y+7);
			a.setPoint(5, right-2, bottom);
			p->setPen  (selected ? tb->palette.window().color() : tb->palette.mid().color());
			p->setBrush(selected ? tb->palette.window() : tb->palette.mid());
			p->drawPolygon(a);
			p->setBrush(Qt::NoBrush);
			if (!selected) {
				p->translate(0,-1);
				p->setPen(tb->palette.light().color());
				p->drawLine(x, bottom, right, bottom);
			}
			break;
		}

		case QTabBar::TriangularSouth: {
			if (!selected)
				p->translate(0,-1);
			p->setPen(selected ? tb->palette.light().color() : tb->palette.shadow().color());
			p->drawLine(x, y, x, bottom-6);
			if (selected)
				p->setPen(tb->palette.mid().color());
			p->drawLine(x, bottom-6, x+6, bottom);
			if (selected)
				p->setPen(tb->palette.shadow().color());
			p->drawLine(x+6, bottom, right-6, bottom);
			p->drawLine(right-5, bottom-1, right-1, bottom-5);
			if (!selected)
				p->setPen(tb->palette.shadow().color());
			p->drawLine(right, bottom-6, right, y);

			p->setPen(tb->palette.midlight().color());
			p->drawLine(x+1, y, x+1, bottom-6);
			p->drawLine(x+1, bottom-6, x+6, bottom-1);
			p->drawLine(x+6, bottom-1, right-6, bottom-1);
			p->drawLine(right-5, bottom-2, right-2, bottom-5);
			p->setPen(tb->palette.mid().color());
			p->drawLine(right-1, bottom-6, right-1, y);

			QPolygon a(6);
			a.setPoint(0, x+2, y);
			a.setPoint(1, x+2, bottom-7);
			a.setPoint(2, x+7, bottom-2);
			a.setPoint(3, right-7, bottom-2);
			a.setPoint(4, right-2, bottom-7);
			a.setPoint(5, right-2, y);
			p->setPen  (selected ? tb->palette.window().color() : tb->palette.mid().color());
			p->setBrush(selected ? tb->palette.window() : tb->palette.mid());
			p->drawPolygon(a);
			p->setBrush(Qt::NoBrush);
			if (!selected) {
				p->translate(0,1);
				p->setPen(tb->palette.dark().color());
				p->drawLine(x, y, right, y);
			}
			break;
		}
			
		case QTabBar::RoundedWest: {
			if (!selected)
				p->translate(1,0);
			p->setPen(selected ? tb->palette.light().color() : tb->palette.shadow().color());
			p->drawLine(x+1, y, right, y);
			p->drawLine(x, y+1, x, bottom-4);
			if (selected)
				p->setPen(tb->palette.mid().color());
			p->drawLine(x, bottom-4, x+4, bottom);
			if (selected)
				p->setPen(tb->palette.shadow().color());
			p->drawLine(x+4, bottom, right, bottom);

			p->setPen(tb->palette.midlight().color());
			p->drawLine(x+1, y+1, right, y+1);
			p->drawLine(x+1, y+1, x+1, bottom-4);
			p->drawLine(x+1, bottom-4, x+3, bottom-2);

			if (selected) {
				p->setPen(tb->palette.mid().color());
				p->drawLine(x+4, bottom-1, right, bottom-1);
				p->setPen(tb->palette.window().color());
				p->drawLine(x+2, y+2, x+2, bottom-4);
				p->drawLine(x+3, y+2, x+3, bottom-3);
				p->fillRect(x+4, y+2, r.width()-4, r.height()-4, tb->palette.window());
			} else {
				p->setPen(tb->palette.mid().color());
				p->drawLine(x+2, y+2, x+2, bottom-4);
				p->drawLine(x+3, y+2, x+3, bottom-3);
				p->fillRect(x+4, y+2, r.width()-6, r.height()-3, tb->palette.mid());

				p->setPen(tb->palette.light().color());
				p->drawLine(right-1, y, right-1, bottom);
			}
			break;
		}

		case QTabBar::RoundedEast: {
			if (!selected)
				p->translate(-1,0);
			p->setPen(selected ? tb->palette.light().color() : tb->palette.shadow().color());
			p->drawLine(x, y, right-1, y);
			if (selected)
				p->setPen(tb->palette.shadow().color());
			p->drawLine(right, y+1, right, bottom-4);
			p->drawLine(right, bottom-4, right-4, bottom);
			p->drawLine(right-4, bottom, x, bottom);

			p->setPen(tb->palette.midlight().color());
			p->drawLine(x, y+1, right-2, y+1);

			if (selected) {
				p->setPen(tb->palette.mid().color());
				p->drawLine(right-1, y+1, right-1, bottom-4);
				p->drawLine(right-1, bottom-4, right-4, bottom-1);
				p->drawLine(right-4, bottom-1, x, bottom-1);
				p->setPen(tb->palette.window().color());
				p->drawLine(right-2, y+2, right-2, bottom-4);
				p->drawLine(right-3, y+2, right-3, bottom-3);
				p->fillRect(x, y+2, r.width()-4, r.height()-4, tb->palette.window());
			} else {
				p->setPen(tb->palette.mid().color());
				p->drawLine(right-1, y+1, right-1, bottom-4);
				p->drawLine(right-2, y+2, right-2, bottom-3);
				p->drawLine(right-3, y+2, right-3, bottom-2);
				p->fillRect(x+2, y+2, r.width()-6, r.height()-3, tb->palette.mid());
				p->translate(1,0);
				p->setPen(tb->palette.dark().color());
				p->drawLine(x, y, x, bottom);
			}
			break;
		}

		case QTabBar::TriangularWest: {
			if (!selected)
				p->translate(1,0);
			p->setPen(selected ? tb->palette.light().color() : tb->palette.shadow().color());
			p->drawLine(right, y, x+6, y);
			p->drawLine(x+6, y, x, y+6);
			p->drawLine(x, y+6, x, bottom-6);
			if (selected)
				p->setPen(tb->palette.mid().color());
			p->drawLine(x+1, bottom-5, x+5, bottom-1);
			p->setPen(tb->palette.shadow().color());
			p->drawLine(x+6, bottom, right, bottom);

			p->setPen(tb->palette.midlight().color());
			p->drawLine(right, y+1, x+6, y+1);
			p->drawLine(x+6, y+1, x+1, y+6);
			p->drawLine(x+1, y+6, x+1, bottom-6);
			p->drawLine(x+2, bottom-5, x+5, bottom-2);
			p->setPen(tb->palette.mid().color());
			p->drawLine(x+6, bottom-1, right, bottom-1);

			QPolygon a(6);
			a.setPoint(0, right, y+2);
			a.setPoint(1, x+6, y+2);
			a.setPoint(2, x+2, y+6);
			a.setPoint(3, x+2, bottom-6);
			a.setPoint(4, x+6, bottom-2);
			a.setPoint(5, right, bottom-2);
			p->setPen  (selected ? tb->palette.window().color() : tb->palette.mid().color());
			p->setBrush(selected ? tb->palette.window() : tb->palette.mid());
			p->drawPolygon(a);
			p->setBrush(Qt::NoBrush);
			if (!selected) {
				p->translate(-1,0);
				p->setPen(tb->palette.light().color());
				p->drawLine(right, y, right, bottom);
			}
			break;
		}

		case QTabBar::TriangularEast: {
			if (!selected)
				p->translate(-1,0);
			p->setPen(selected ? tb->palette.light().color() : tb->palette.shadow().color());
			p->drawLine(x, y, right-6, y);
			if (selected)
				p->setPen(tb->palette.mid().color());
			p->drawLine(right-5, y+1, right-1, y+5);
			p->setPen(tb->palette.shadow().color());
			p->drawLine(right, y+6, right, bottom-6);
			p->drawLine(right-1, bottom-5, right-5, bottom-1);
			p->drawLine(right-6, bottom, x, bottom);

			p->setPen(tb->palette.midlight().color());
			p->drawLine(x, y+1, right-6, y+1);
			p->drawLine(right-5, y+2, right-2, y+5);
			p->setPen(tb->palette.mid().color());
			p->drawLine(right-1, y+6, right-1, bottom-6);
			p->drawLine(right-2, bottom-5, right-5, bottom-2);
			p->drawLine(right-6, bottom-1, x, bottom-1);

			QPolygon a(6);
			a.setPoint(0, x, y+2);
			a.setPoint(1, right-6, y+2);
			a.setPoint(2, right-2, y+6);
			a.setPoint(3, right-2, bottom-6);
			a.setPoint(4, right-6, bottom-2);
			a.setPoint(5, x, bottom-2);
			p->setPen  (selected ? tb->palette.window().color() : tb->palette.mid().color());
			p->setBrush(selected ? tb->palette.window() : tb->palette.mid());
			p->drawPolygon(a);
			p->setBrush(Qt::NoBrush);
			if (!selected) {
				p->translate(1,0);
				p->setPen(tb->palette.dark().color());
				p->drawLine(x, y, x, bottom);
			}
			break;
		}
		}

		p->restore();
		break;
	}

	// MENUBAR BACKGROUND
	// -------------------------------------------------------------------
	case CE_MenuBarEmptyArea: {
		renderGradient(p, opt->rect, opt->palette.button().color(), false);
		break;
	}
	
	// MENUBAR ITEM (sunken panel on mouse over)
	// -------------------------------------------------------------------
	case CE_MenuBarItem:
	{
		const QStyleOptionMenuItem *menuitem = qstyleoption_cast<const QStyleOptionMenuItem *>(opt);
		if (!menuitem || menuitem->rect.isEmpty())
			break;	   

		if ((menuitem->state & State_Enabled) && (menuitem->state & State_Selected))
			qDrawShadePanel(p, menuitem->rect, menuitem->palette, true,
							1, &menuitem->palette.midlight());
		else {
			p->save();
			p->setClipRect(menuitem->rect, Qt::IntersectClip);
			renderGradient(p, QRect(menuitem->rect.x(), menuitem->menuRect.y() + 1,
									menuitem->rect.width(), menuitem->menuRect.height() - 2),
						   menuitem->palette.button().color(), false);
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

		const int tab = menuitem->reservedShortcutWidth;
		const int checkcol = qMax<int>(menuitem->maxIconWidth, 20);
		const int dim = proxy()->pixelMetric(PM_MenuButtonIndicator, menuitem, widget);
		
		const bool enabled = menuitem->state & State_Enabled;
		const bool checked = menuitem->checkType != QStyleOptionMenuItem::NotCheckable
			? menuitem->checked : false;
		const bool active = menuitem->state & State_Selected;
		const bool reverse = (menuitem->direction == Qt::RightToLeft);

		// Separator
		if ( menuitem->menuItemType == QStyleOptionMenuItem::Separator ) {
			p->save();
			int x,y,w,h;
			scalePainter(p, menuitem->rect).getRect(&x,&y,&w,&h);
			p->setPen( menuitem->palette.dark().color() );
			p->drawLine( x, y, x+w-1, y );
			p->setPen( menuitem->palette.light().color() );
			p->drawLine( x, y+1, x+w-1, y+1 );
			
			p->restore();
			break;
		}

		// Menu background
		if (active)
			qDrawShadePanel(p, menuitem->rect, menuitem->palette, true,
							MENU_ITEM_FRAME, &menuitem->palette.midlight());
		else
			p->fillRect(menuitem->rect, menuitem->palette.button());

		// Compute rects
		int x,y,w,h;
		menuitem->rect.getRect(&x,&y,&w,&h);
		QRect cr(x, y, checkcol, h); // Check mark rect
		QRect sr(x + w - MENU_ARROW_HMARGIN - MENU_ITEM_FRAME - dim, y + h / 2 - dim / 2, dim, dim); // Sub menu indicator
		QRect tr(sr.left() - tab, y, tab, h); // tab/accelerator text
		QRect ir(x + MENU_ITEM_FRAME + checkcol + MENU_HMARGIN, y,
				 tr.left() - (x + MENU_ITEM_FRAME + checkcol + MENU_HMARGIN) - MENU_HMARGIN, h);  // main text
		if ( reverse ) {
			cr = visualRect( menuitem->direction, menuitem->rect, cr );
			sr = visualRect( menuitem->direction, menuitem->rect, sr );
			tr = visualRect( menuitem->direction, menuitem->rect, tr );
			ir = visualRect( menuitem->direction, menuitem->rect, ir );
		}

		// Do we have an icon?
		if (!menuitem->icon.isNull()) {
			// If we have an icon and the menu is checked, draw a sunken frame
			// around the icon
			if (checked && !active)
				qDrawShadePanel(p, cr, menuitem->palette, true, MENU_ITEM_FRAME,
								&menuitem->palette.midlight());
			// Draw the icon
			QIcon::Mode mode = enabled ? QIcon::Normal : QIcon::Disabled;
			if (active && enabled)
				mode = QIcon::Active;
			const auto size = proxy()->pixelMetric(PM_SmallIconSize, menuitem, widget);
			const auto state = checked ? QIcon::On : QIcon::Off;
			const QPixmap pixmap = menuitem->icon.pixmap(QSize(size,size), getDpr(p), mode, state);
			QRect pmr(QPoint(0, 0), pixmap.size() / pixmap.devicePixelRatio());
			pmr.moveCenter(cr.center());
			p->drawPixmap(pmr.topLeft(), pixmap);
		} else if (checked) { // Are we checked (without an icon)?
			// We only have to draw the background if the menu item is inactive -
			// if it's active the "pressed" background is already drawn
			if (!active)
				qDrawShadePanel(p, cr, menuitem->palette, true, MENU_ITEM_FRAME,
								&menuitem->palette.midlight());
			// Draw the check mark
			QStyleOption check(*menuitem);
			check.state &= ~State_On;
			check.rect = cr.adjusted(MENU_ITEM_FRAME, MENU_ITEM_FRAME, -MENU_ITEM_FRAME, -MENU_ITEM_FRAME);
			proxy()->drawPrimitive(PE_IndicatorMenuCheckMark, &check, p, widget);
		}

		// Draw the text
		QStringView s(menuitem->text);
		if (!s.isEmpty()) {
			// Set up text
			const qsizetype t = s.indexOf(u'\t');
			int tf = Qt::AlignVCenter | Qt::TextShowMnemonic | Qt::TextDontClip | Qt::TextSingleLine;
			if (!proxy()->styleHint(SH_UnderlineShortcut, menuitem, widget))
				tf |= Qt::TextHideMnemonic;
			const QPalette::ColorRole textRole = enabled ? QPalette::ButtonText : QPalette::Mid;
			const int alignFlag = tf | visualAlignment(menuitem->direction, Qt::AlignLeft);

			p->save();
			p->setFont(menuitem->font);

			// draw accelerator/tab-text
			if (t >= 0) {
				const QString textToDraw = s.mid(t + 1).toString();
				proxy()->drawItemText(p, tr, alignFlag, menuitem->palette, enabled || active,
									  textToDraw, textRole);
			}

			// Draw main item text
			const QString textToDraw = (t >= 0 ? s.left(t) : s).toString();
			proxy()->drawItemText(p, ir, alignFlag, menuitem->palette, enabled || active,
								  textToDraw, textRole);
			p->restore();
		}

		// Draw submenu indicator (if appropriate)
		if (menuitem->menuItemType == QStyleOptionMenuItem::SubMenu) {
			QStyleOption arrow(*menuitem);
			arrow.rect = sr;
			arrow.state &= ~State_Sunken;
			if (active && !enabled) {
				arrow.state |= State_Enabled;
				arrow.palette.setBrush(QPalette::ButtonText, menuitem->palette.mid());
			}
			proxy()->drawPrimitive((reverse ? PE_IndicatorArrowLeft : PE_IndicatorArrowRight), &arrow, p, widget);
		}
		
		break;
	}

	case CE_MenuEmptyArea: {
		p->fillRect(opt->rect, opt->palette.button());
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
		const QStyleOptionProgressBar *bar = qstyleoption_cast<const QStyleOptionProgressBar *>(opt);
		if (!bar || bar->rect.isEmpty())
			break;
		
#if QT_CONFIG(animation)		
		// private class
		const auto *d = static_cast<const QCommonStylePrivate *>(d_ptr.data());
		if (!d)
			break;
#endif	

		// progress bar properties
		const bool indeterminate = (bar->minimum == 0 && bar->maximum == 0);
		const bool horizontal = bar->state & State_Horizontal;
		const bool inverted = bar->invertedAppearance;

		// progress bar dimensions
		int x,y,w,h;
		bar->rect.getRect(&x,&y,&w,&h);

		// Compute the area over which to draw the bar
		QRect progressBar;
		if (indeterminate) {
			int start, length, remains;
			length = qBound(1, (horizontal ? w : h) / 2, 25);
			remains = qMax((horizontal ? w : h) - length, 1);
			start = qMax(0, bar->progress) % (remains * 2);
			if (start > remains)
				start = 2 * remains - start;

#if QT_CONFIG(animation)
			if (auto *anim = qobject_cast<QProgressStyleAnimation *>(d->animation(bar->styleObject)))
				start = anim->progressStep(remains);
			else if (bar->styleObject)
				d->startAnimation(new QProgressStyleAnimation(d->animationFps, bar->styleObject));
#endif

			if (horizontal)
				progressBar = visualRect( bar->direction, bar->rect,
										  QRect(x + start, y, length, h) );
			else
				progressBar.setRect(x, y + start, w, length);
		} else {
#if QT_CONFIG(animation)
			d->stopAnimation(bar->styleObject);
#endif
			const int progress = qBound(bar->minimum, bar->progress, qMax(bar->minimum, bar->maximum));
			const qint64 totalSteps = qMax(Q_INT64_C(1), qint64(bar->maximum) - bar->minimum);
			const qint64 progressSteps = qint64(progress) - bar->minimum;
			const int length = progressSteps * (horizontal ? w : h) / totalSteps;

			if (horizontal)
				progressBar = visualRect( bar->direction, bar->rect,
										  QRect(x, y, length, h) );
			else
				progressBar.setRect(x, y + h - length, w, length);	
		}

		// Invert the progress bar if needed
		if (inverted) {
			if (horizontal)
				progressBar.moveLeft(x + (w - (progressBar.x() - x) - progressBar.width()));
			else
				progressBar.moveTop(y + (h - (progressBar.y() - y) - progressBar.height()));
		}

		// Draw the bar
		QStyleOptionProgressBar chunk(*bar);
		chunk.rect = progressBar;
		proxy()->drawPrimitive(PE_IndicatorProgressChunk, &chunk, p, widget);
		
		break;
	}

	case CE_ProgressBarLabel: {
		const QStyleOptionProgressBar *bar = qstyleoption_cast<const QStyleOptionProgressBar *>(opt);
		if (!bar || bar->text.isEmpty() || bar->rect.isEmpty())
			break;

		const QRect &rect = bar->rect;
		const QColor textColor = bar->palette.text().color();
		const QColor highlightedTextColor = bar->palette.highlightedText().color();
		const QTextOption textOpt(Qt::AlignAbsolute | Qt::AlignHCenter | Qt::AlignVCenter);

		if (bar->minimum == 0 && bar->maximum == 0) {
			p->save();
			p->setPen(textColor);
			p->drawText(rect, bar->text, textOpt);
			p->restore();
			break;
		}

		QRect leftRect = rect;
		QRect rightRect = rect;

		const bool vertical = !(bar->state & QStyle::State_Horizontal);
		const bool inverted = bar->invertedAppearance;
		const bool reverse = (bar->direction == Qt::RightToLeft) ^ inverted;
		const int progress = qBound(bar->minimum, bar->progress, qMax(bar->minimum, bar->maximum));
		const qint64 totalSteps = qMax(Q_INT64_C(1), qint64(bar->maximum) - bar->minimum);
		const qint64 progressSteps = qint64(progress) - bar->minimum;
		const int progressIndicatorPos = progressSteps * (vertical ? rect.height() : rect.width()) / totalSteps;

		if (vertical) {
			if (inverted) {
				leftRect.setHeight(progressIndicatorPos);
				rightRect.setY(rect.y() + progressIndicatorPos);
			} else {
				leftRect.setHeight(rect.height() - progressIndicatorPos);
				rightRect.setY(rect.y() + rect.height() - progressIndicatorPos);
			}
		} else {
			if (reverse) {
				leftRect.setWidth(rect.width() - progressIndicatorPos);
				rightRect.setX(rect.x() + rect.width() - progressIndicatorPos);
			} else {
				leftRect.setWidth(progressIndicatorPos);
				rightRect.setX(rect.x() + progressIndicatorPos);
			}
		}

		const bool firstIsHighlightedColor = (vertical && !inverted) || (!vertical && reverse);
		p->save();
		p->setClipRect(rightRect, Qt::IntersectClip);
		p->setPen(firstIsHighlightedColor ? highlightedTextColor : textColor);
		p->drawText(rect, bar->text, textOpt);
		p->restore();

		p->save();
		p->setClipRect(leftRect, Qt::IntersectClip);
		p->setPen(firstIsHighlightedColor ? textColor : highlightedTextColor);
		p->drawText(rect, bar->text, textOpt);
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
KlassikStyle::subElementRect(SubElement element, const QStyleOption *opt,
							   const QWidget *widget) const
{
	QRect r;
	if (!opt)
		return r;
	
	switch (element) {
	case SE_PushButtonFocusRect: {
		// We want the focus rect for buttons to be adjusted from
	    // the Qt6 defaults to be similar to Qt 2's defaults.
		const QStyleOptionButton *btn = qstyleoption_cast<const QStyleOptionButton *>(opt);
		if (!btn)
			return QCommonStyle::subElementRect(element, opt, widget);

		int dbw1 = 0, dbw2 = 0;
		if (btn->features & (QStyleOptionButton::DefaultButton | QStyleOptionButton::AutoDefaultButton)) {
			dbw1 = proxy()->pixelMetric(PM_ButtonDefaultIndicator, btn, widget);
			dbw2 = dbw1 * 2;
		}

		const int dfw1 = proxy()->pixelMetric(PM_DefaultFrameWidth, btn, widget) + 2,
			      dfw2 = dfw1 * 2;

		r.setRect(btn->rect.x() + dfw1 + dbw1 + 1,
				  btn->rect.y() + dfw1 + dbw1 + 1,
				  btn->rect.width() - dfw2 - dbw2 - 1,
				  btn->rect.height()- dfw2 - dbw2 - 1);
		r = visualRect(btn->direction, btn->rect, r);
		break;
	}
	case SE_ProgressBarGroove: {
		r = opt->rect;
		break;
	}
	case SE_ProgressBarLabel:
	case SE_ProgressBarContents: {
		const int fw = proxy()->pixelMetric(PM_DefaultFrameWidth, opt, widget);
		r = opt->rect.adjusted(fw,fw,-fw,-fw);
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
KlassikStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *opt,
								   QPainter *p, const QWidget *widget) const
{
	if (!p || !opt)
		return;

	switch (control) {
	// COMBOBOX
	// -------------------------------------------------------------------
	case CC_ComboBox: {
		const QStyleOptionComboBox *combobox = qstyleoption_cast<const QStyleOptionComboBox *>(opt);
		if (!combobox)
			break;
		
		const bool sunken = (combobox->state & (State_On | State_Sunken));

		// QRect's corresponding to combobox frame, arrow, and entry field
		const QRect frame = proxy()->subControlRect(CC_ComboBox, combobox, SC_ComboBoxFrame, widget);
		const QRect arrow = proxy()->subControlRect(CC_ComboBox, combobox, SC_ComboBoxArrow, widget);
		const QRect field = proxy()->subControlRect(CC_ComboBox, combobox, SC_ComboBoxEditField, widget);

		// Draw combobox frame
		if ((combobox->subControls & SC_ComboBoxFrame) && frame.isValid()) {
			p->save();
			int x,y,w,h;
			scalePainter(p, frame).getRect(&x,&y,&w,&h);
			const int x2 = x+w-1;
			const int y2 = y+h-1;

			p->setPen(combobox->palette.shadow().color());
			p->drawLine(x+1, y, x2-1, y);
			p->drawLine(x+1, y2, x2-1, y2);
			p->drawLine(x, y+1, x, y2-1);
			p->drawLine(x2, y+1, x2, y2-1);
			
			renderGradient( p, QRect(x+2, y+2, w-4, h-4),
							combobox->palette.button().color(), false);

			p->setPen(sunken ? combobox->palette.light().color() : combobox->palette.mid().color());
			p->drawLine(x2-1, y+2, x2-1, y2-1);
			p->drawLine(x+1, y2-1, x2-1, y2-1);

			p->setPen(sunken ? combobox->palette.mid().color() : combobox->palette.light().color());
			p->drawLine(x+1, y+1, x2-1, y+1);
			p->drawLine(x+1, y+2, x+1, y2-2);
			
			p->restore();
		}

		// Draw combobox arrow
	    if ((combobox->subControls & SC_ComboBoxArrow) && arrow.isValid()) {
			QStyleOption arrowOpt;
			arrowOpt.state = combobox->state;
			arrowOpt.rect = arrow;
			arrowOpt.palette = combobox->palette;
			proxy()->drawPrimitive(PE_IndicatorArrowDown, &arrowOpt, p, widget);
		}

		// Draw combobox line edit
		if ((combobox->subControls & SC_ComboBoxEditField) && field.isValid()) {
			if (combobox->editable)
				qDrawShadeRect(p, field.adjusted(-1,-1,1,1), combobox->palette, true);
			else if (combobox->state & State_HasFocus) {
				QStyleOptionFocusRect focus;
				focus.QStyleOption::operator=(*combobox);
				focus.rect = proxy()->subElementRect(SE_ComboBoxFocusRect, combobox, widget);
				focus.backgroundColor = combobox->palette.button().color();
				focus.state |= State_FocusAtBorder;
				proxy()->drawPrimitive(PE_FrameFocusRect, &focus, p, widget);
			}
		}
		
		break;
	}

	// SLIDER
	// -------------------------------------------------------------------
	case CC_Slider: {
		const QStyleOptionSlider *slider = qstyleoption_cast<const QStyleOptionSlider *>(opt);
		if (!slider)
			break;

		const bool horizontal = slider->orientation == Qt::Horizontal;

		// Draw groove
		if (slider->subControls & SC_SliderGroove) {
			const QRect groove = proxy()->subControlRect(CC_Slider, slider, SC_SliderGroove, widget);
			if (!groove.isEmpty()) {
				p->save();
				const QRect r = scalePainter(p, groove);
										
				const int gcenter = (horizontal ? r.height() : r.width()) / 2;
				const QRect gr = horizontal
					? QRect(r.x(), r.y()+gcenter-3, r.width(), 7)
					: QRect(r.x()+gcenter-3, r.y(), 7, r.height());

				int x,y,w,h;
				gr.getRect(&x, &y, &w, &h);
				const int x2=x+w-1;
				const int y2=y+h-1;

				p->setPen(slider->palette.dark().color());
				p->drawLine(x+2, y, x2-2, y);
				p->drawLine(x, y+2, x, y2-2);
				p->fillRect(x+2,y+2,w-4, h-4, 
							(slider->state & State_Enabled) ? slider->palette.dark() : slider->palette.mid());
				p->setPen(slider->palette.shadow().color());
				p->setBrush(Qt::NoBrush);
				p->drawRect(x+1, y+1, w-3, h-3);
				p->setPen(slider->palette.light().color());
				p->drawPoint(x+1,y2-1);
				p->drawPoint(x2-1,y2-1);
				p->drawLine(x2, y+2, x2, y2-2);
				p->drawLine(x+2, y2, x2-2, y2);
				p->restore();
			}
		}

		// Draw the handle
		if (slider->subControls & SC_SliderHandle) {
			const QRect handle = proxy()->subControlRect(CC_Slider, slider, SC_SliderHandle, widget);
			if (!handle.isEmpty()) {
				p->save();
				int x,y,w,h;
				scalePainter(p, handle).getRect(&x, &y, &w, &h);
				const int x2 = x+w-1;
				const int y2 = y+h-1;

				p->setPen(slider->palette.mid().color());
				p->drawLine(x+1, y, x2-1, y);
				p->drawLine(x, y+1, x, y2-1);
				p->setPen(slider->palette.shadow().color());
				p->drawLine(x+1, y2, x2-1, y2);
				p->drawLine(x2, y+1, x2, y2-1);

				p->setPen(slider->palette.light().color());
				p->drawLine(x+1, y+1, x2-1, y+1);
				p->drawLine(x+1, y+1, x+1,  y2-1);
				p->setPen(slider->palette.dark().color());
				p->drawLine(x+2, y2-1, x2-1, y2-1);
				p->drawLine(x2-1, y+2, x2-1, y2-1);
				p->setPen(slider->palette.midlight().color());
				p->drawLine(x+2, y+2, x2-2, y+2);
				p->drawLine(x+2, y+2, x+2, y2-2);
				p->setPen(slider->palette.mid().color());
				p->drawLine(x+3, y2-2, x2-2, y2-2);
				p->drawLine(x2-2, y+3, x2-2, y2-2);

				renderGradient(p, QRect(x+3, y+3, w-6, h-6), 
							   slider->palette.button().color(), !horizontal);

				// Paint riffles
				if (horizontal) {
					const int sx = x + (w - 8) / 2;
					p->setPen(slider->palette.light().color());
					p->drawLine(sx, y+4, sx, y2-4);
					p->drawLine(sx+3, y+4, sx+3, y2-4);
					p->drawLine(sx+6, y+4, sx+6, y2-4);
					p->setPen((slider->state & State_Enabled) ? slider->palette.shadow().color(): slider->palette.mid().color());
					p->drawLine(sx+1, y+4, sx+1, y2-4);
					p->drawLine(sx+4, y+4, sx+4, y2-4);
					p->drawLine(sx+7, y+4, sx+7, y2-4);
				} else {
					const int sy = y + (h - 8) / 2;
					p->setPen(slider->palette.light().color());
					p->drawLine(x+4, sy, x2-4, sy);
					p->drawLine(x+4, sy+3, x2-4, sy+3);
					p->drawLine(x+4, sy+6, x2-4, sy+6);
					p->setPen((slider->state & State_Enabled) ? slider->palette.shadow().color(): slider->palette.mid().color());
					p->drawLine(x+4, sy+1, x2-4, sy+1);
					p->drawLine(x+4, sy+4, x2-4, sy+4);
					p->drawLine(x+4, sy+7, x2-4, sy+7);
				}
				
				p->restore();
			}
		}

		// Tick marks
		if (slider->subControls & SC_SliderTickmarks) {
			QStyleOptionSlider copy(*slider);
			copy.subControls = SC_SliderTickmarks;
			QCommonStyle::drawComplexControl(CC_Slider, &copy, p, widget);
		}
			
		break;
	}
		
	default: {
		QCommonStyle::drawComplexControl(control, opt, p, widget);
		break;
	}
	}
   
}

int
KlassikStyle::pixelMetric(PixelMetric metric, const QStyleOption *opt,
							const QWidget *widget) const
{
	int ret = 0;

	switch (metric) {
	// BUTTONS
	// -------------------------------------------------------------------
	case PM_ButtonMargin:
		ret = 4;
		break;

	case PM_ButtonShiftHorizontal:
	case PM_ButtonShiftVertical:
		ret = 1;
		break;
		
	case PM_ButtonDefaultIndicator: {
		if ( m_styleType == HighColor )
			ret = 0;
		else
			ret = 3;
		break;
	}

	case PM_MenuButtonIndicator: {
		if ( m_styleType != B3 )
			ret = 12;
		else
			ret = 11;
		break;
	}

	// CHECKBOXES / RADIO BUTTONS
	// -------------------------------------------------------------------
	case PM_ExclusiveIndicatorWidth:	// Radiobutton size
	case PM_ExclusiveIndicatorHeight:
	case PM_IndicatorWidth:				// Checkbox size
	case PM_IndicatorHeight:
		ret = 13;						// 13x13
		break;

	// TABS
	// ------------------------------------------------------------------------
	case PM_TabBarTabVSpace:
		ret = 10;
		break;

	case PM_TabBarTabOverlap:
		ret = 0;
		break;
		
	// SLIDER
	// ------------------------------------------------------------------------
	case PM_SliderLength:
		ret = 18;
		break;

	case PM_SliderThickness:
		ret = 24;
		break;

	case PM_SliderControlThickness: {
		const QStyleOptionSlider *slider = qstyleoption_cast<const QStyleOptionSlider *>(opt);
		if (!slider)
			break;

		int thickness = (slider->orientation == Qt::Horizontal) ?
			slider->rect.height() : slider->rect.width();

		if (slider->subControls & SC_SliderTickmarks)
			thickness = ((thickness*2)/3) + 3;

		ret = thickness;		
		break;
	}

	// SPLITTER
	// ------------------------------------------------------------------------
	case PM_DockWidgetSeparatorExtent:
	case PM_SplitterWidth:
		ret = 6;
		break;

	// FRAMES
	// ------------------------------------------------------------------------
	case PM_MenuBarPanelWidth:
		ret = 1;
		break;

	case PM_DockWidgetFrameWidth:
		ret = 1;
		break;

	// GENERAL
	// ------------------------------------------------------------------------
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
		ret = proxy()->pixelMetric( PM_ScrollBarExtent, opt, widget);
		break;
		
	default:
		ret = QCommonStyle::pixelMetric(metric, opt, widget);
		break;
	}
	
	return ret;
}

QSize
KlassikStyle::sizeFromContents(ContentsType contents,
							   const QStyleOption *opt,
							   const QSize &contentsSize,
							   const QWidget *widget) const
{
	QSize size(contentsSize);
	switch (contents) {
    // PUSHBUTTON SIZE
	// -------------------------------------------------------------------
	case CT_PushButton: {
		const QStyleOptionButton *button = qstyleoption_cast<const QStyleOptionButton *>(opt);
		if (!button)
			break;

		const int bm = proxy()->pixelMetric(PM_ButtonMargin, button, widget);
		const int fw = proxy()->pixelMetric(PM_DefaultFrameWidth, button, widget) * 2;

		size.rwidth() += bm + fw + 6; // ### Add 6 to make way for bold font.
		size.rheight() += bm + fw;

		if (button->features & (QStyleOptionButton::DefaultButton | QStyleOptionButton::AutoDefaultButton)) {
			if (size.width() < 80 && !button->text.isEmpty())
				size.rwidth() = 80;

			if (m_styleType != StyleType::HighColor) {
				const int di = proxy()->pixelMetric(PM_ButtonDefaultIndicator, button, widget);
				size.rwidth() += di*2;
				size.rheight() += di*2;
			}				
		}

		if (size.height() < 22)
			size.rheight() = 22;
		break;
	}
		
		
	// MENU ITEM SIZE
	// -------------------------------------------------------------------
	case CT_MenuItem:
	case CT_MenuBarItem: {
		const QStyleOptionMenuItem *menuitem = qstyleoption_cast<const QStyleOptionMenuItem *>(opt);
		if (!menuitem)
			break;

		// Set separator dimensions
		if (menuitem->menuItemType == QStyleOptionMenuItem::Separator) {
			size = QSize(10, 2);
			break;
		}

		// Set menuitem height
		int h = 16;
		h = qMax(h, menuitem->fontMetrics.height());
		if (!menuitem->icon.isNull()) {
			const int iconExtent = proxy()->pixelMetric(PM_SmallIconSize, menuitem, widget);
			h = qMax(h,
					 menuitem->icon.actualSize(QSize(iconExtent,
													 iconExtent)).height());
		}
		h += 2*MENU_ITEM_FRAME + 2*MENU_VMARGIN;
							
		// Set menuitem width
		int w = size.width() + 2*MENU_ITEM_FRAME + 2*MENU_HMARGIN;
		if (contents == CT_MenuItem) {			
			const int maxpmw = menuitem->maxIconWidth;
			const int dim = proxy()->pixelMetric(PM_MenuButtonIndicator, menuitem, widget);
			w += dim + MENU_ARROW_HMARGIN; // Add space reserved for submenu arrow
			w += qMax(maxpmw,20); // Area reserved for icon/checkmark
			if (menuitem->text.contains(u'\t'))
				w += MENU_ACCEL_SPACING; // Area to separate tab/accelerator text
		}
		
		size = QSize(w,h);	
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
KlassikStyle::styleHint(StyleHint sh, const QStyleOption *opt,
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
	}
	}
	
	return ret;
}
