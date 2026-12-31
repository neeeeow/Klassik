/*
  SPDX-FileCopyrightText: 2026-2027 neeeeow <https://github.com/neeeeow>

  SPDX-FileCopyrightText: 1999-2001 Daniel Duley <mosfet@kde.org>
  SPDX-FileCopyrightText: 1999-2001 Matthias Ettrich <ettrich@kde.org>
  SPDX-FileCopyrightText: 1999-2001 Karol Szwed <gallium@kde.org>
  
  SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "kde2.h"
#include "bits.h"

#include <KDecoration3/DecorationSettings>
#include <KDecoration3/DecoratedWindow>
#include <KPluginFactory>
#include <KIconLoader>

#include <QPainter>
#include <QPixmap>

#include <qdrawutil.h>

#define TITLE_EDGE_TOP 3
#define TITLE_EDGE_BOTTOM 1

K_PLUGIN_FACTORY_WITH_JSON(
	KDE2DecorationFactory,
	"metadata.json",
	registerPlugin<KDE2Decoration>();
	)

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

static void
drawGradient(QPixmap &pixmap, const QColor &ca, const QColor &cb,
			 qreal x1=0, qreal y1=0, qreal x2=0, qreal y2=1)
{
	QPainter painter(&pixmap);
	painter.setRenderHint(QPainter::Antialiasing);
	
	QLinearGradient gradient(x1, y1, x2, y2);
	gradient.setCoordinateMode(QGradient::ObjectBoundingMode);
	gradient.setColorAt(0, ca);
	gradient.setColorAt(1, cb);
	
	painter.fillRect(pixmap.rect(), gradient);
	painter.end();
}

static QPixmap&
pixmapIntensity(QPixmap &pixmap, float percent)
{
	if (pixmap.isNull())
		return pixmap;

	QImage image = pixmap.toImage();
	if (image.format() != QImage::Format_ARGB32)
		image = image.convertToFormat(QImage::Format_ARGB32);

	const bool brighten = (percent >= 0.0f);
	if (percent < 0.0f)
		percent = -percent;

	unsigned char segTbl[256];
	for (int i = 0; i < 256; ++i) {
		segTbl[i] = static_cast<unsigned char>(qBound(0, static_cast<int>(i * percent), 255));
	}

	for (int y = 0; y < image.height(); ++y) {
		QRgb *line = reinterpret_cast<QRgb *>(image.scanLine(y));
		for (int x = 0; x < image.width(); ++x) {
			int r = qRed(line[x]);
			int g = qGreen(line[x]);
			int b = qBlue(line[x]);
			const int a = qAlpha(line[x]);

			if (brighten) {
				r = qMin(255, r + segTbl[r]);
				g = qMin(255, g + segTbl[g]);
				b = qMin(255, b + segTbl[b]);
			} else {
				r = qMax(0, r - segTbl[r]);
				g = qMax(0, g - segTbl[g]);
				b = qMax(0, b - segTbl[b]);
			}
			line[x] = qRgba(r, g, b, a);
		}
	}

	pixmap = QPixmap::fromImage(image);
	return pixmap;
}

static QRect
mapScaledRect(const QTransform &dt, const QRectF &rect)
{
	const QRectF mapped = dt.mapRect(rect);
	const int x1 = qRound(mapped.left());
	const int y1 = qRound(mapped.top());
	const int x2 = qRound(mapped.right());
	const int y2 = qRound(mapped.bottom());
	return QRect(x1, y1, x2 - x1, y2 - y1);
}

static QTransform
scalePainter(QPainter *p)
{
	/* Scales a QPainter and returns the QTransform used to scale up the painter to logical coordinates */
	
	const QTransform dt = p->deviceTransform();	  
	if (dt.type() > QTransform::TxScale || !dt.isInvertible()
		|| dt.m11() <= 0 || dt.m22() <= 0
		|| (qFuzzyCompare(dt.m11(), qreal(1.0)) && qFuzzyCompare(dt.m22(), qreal(1.0))))
		// if the device has rotate, shear, or projection transformations, then we don't do anything.
		// we also skip non-invertable and unscaled transforms.
		return QTransform();

	// Invert the device transform
	p->setWorldTransform(dt.inverted(), true);
	return dt;
}


KDE2Decoration::KDE2Decoration(QObject *parent, const QVariantList &args) : Decoration(parent, args)
{
}

bool
KDE2Decoration::init()
{
	updateBorders();	
	createPixmaps();

	// Create buttons
	auto createGroup = [this](KDecoration3::DecorationButtonGroup::Position pos) {
		auto group = new KDecoration3::DecorationButtonGroup(pos, this, [pos](auto type, auto deco, auto parent) {
			return KDE2Button::create(type, pos, deco, parent);
		});
		group->setSpacing(0);
		return group;
	};
	m_leftButtons  = createGroup(KDecoration3::DecorationButtonGroup::Position::Left);
	m_rightButtons = createGroup(KDecoration3::DecorationButtonGroup::Position::Right);

	auto s = settings();

	// Signals requiring a simple update
	connect(window(), &KDecoration3::DecoratedWindow::activeChanged, this, qOverload<>(&KDE2Decoration::update));
	connect(window(), &KDecoration3::DecoratedWindow::captionChanged, this, qOverload<>(&KDE2Decoration::update));

	// Signals requiring full reconfiguration
	connect(s.get(), &KDecoration3::DecorationSettings::reconfigured, this, &KDE2Decoration::reconfigure);
	connect(s.get(), &KDecoration3::DecorationSettings::borderSizeChanged, this, &KDE2Decoration::reconfigure);
	connect(s.get(), &KDecoration3::DecorationSettings::fontChanged, this, &KDE2Decoration::reconfigure);
	connect(window(), &KDecoration3::DecoratedWindow::paletteChanged, this, [this]() {
		createPixmaps();
		update();
	});
	connect(window(), &KDecoration3::DecoratedWindow::scaleChanged, this, &KDE2Decoration::reconfigure);
	
	// Signals requiring border size changes
	connect(window(), &KDecoration3::DecoratedWindow::maximizedChanged, this, &KDE2Decoration::updateBorders);
	connect(window(), &KDecoration3::DecoratedWindow::resizeableChanged, this, &KDE2Decoration::updateBorders);	
		
	// Signals requiring button and titlebar geometry recalculation (NB: updateTitlebar() is called in updateButtonsGeometry())
	connect(this, &KDecoration3::Decoration::bordersChanged, this, &KDE2Decoration::updateButtonsGeometry);
	connect(s.get(), &KDecoration3::DecorationSettings::decorationButtonsLeftChanged, this, &KDE2Decoration::updateButtonsGeometry);
	connect(s.get(), &KDecoration3::DecorationSettings::decorationButtonsRightChanged, this, &KDE2Decoration::updateButtonsGeometry);
	connect(window(), &KDecoration3::DecoratedWindow::sizeChanged, this, &KDE2Decoration::updateButtonsGeometry);
	connect(window(), &KDecoration3::DecoratedWindow::widthChanged, this, &KDE2Decoration::updateButtonsGeometry);
	connect(window(), &KDecoration3::DecoratedWindow::adjacentScreenEdgesChanged, this, &KDE2Decoration::updateButtonsGeometry);
	connect(window(), &KDecoration3::DecoratedWindow::shadedChanged, this, &KDE2Decoration::updateButtonsGeometry);

	updateButtonsGeometry();
	update();
	
	return true;
}

void
KDE2Decoration::reconfigure()
{
	/* This is called whenever the windows are reconfigured */

	updateBorders();
	createPixmaps();	
	updateButtonsGeometry();
}

void
KDE2Decoration::updateBorders()
{
	// Read in border size from settings
	{		
		auto s = settings();
		using enum KDecoration3::BorderSize;
		switch (s->borderSize()) {
		case Large:
			m_borderWidth = 8;
			break;
		case VeryLarge:
			m_borderWidth = 12;
			break;
		case Huge:
			m_borderWidth = 18;
			break;
		case VeryHuge:
			m_borderWidth = 27;
			break;
		case Oversized:
			m_borderWidth = 40;
			break;
		case Normal:
		default:
			m_borderWidth = 4;
		}
	}
	m_grabBorderWidth = (m_borderWidth > 15) ? m_borderWidth + 15 : 2*m_borderWidth;
	
	const qreal scale = window()->scale();
	const QFontMetrics metrics(settings()->font());
	const int topBorderWidth = std::max({16, metrics.height(), m_borderWidth}) + TITLE_EDGE_TOP + TITLE_EDGE_BOTTOM;
	m_titleHeight = topBorderWidth - ((TITLE_EDGE_TOP + TITLE_EDGE_BOTTOM)/scale);	 
	
	setBorders(QMarginsF(m_borderWidth, topBorderWidth, m_borderWidth,
						 (window()->isResizeable() && !window()->isMaximized()) ? m_grabBorderWidth : m_borderWidth));
}

void
KDE2Decoration::updateButtonsGeometry()
{
	if (!m_leftButtons || !m_rightButtons)
		return;

	const qreal scale = window()->scale();
	const qreal buttonSize = qRound(m_titleHeight * scale) / scale;
	const auto buttons = m_leftButtons->buttons() + m_rightButtons->buttons();
	for (auto *button : buttons) {
		if (button->type() == KDecoration3::DecorationButtonType::Spacer)
			button->setGeometry(QRectF(0, 0, m_borderWidth/2, buttonSize));
		else
			button->setGeometry(QRectF(0, 0, buttonSize, buttonSize));
	}

	m_leftButtons->setPos(QPointF(m_borderWidth, TITLE_EDGE_TOP/scale));
	m_rightButtons->setPos(QPointF(size().width() - m_rightButtons->geometry().width() - m_borderWidth, TITLE_EDGE_TOP/scale));
	
	updateTitleBar();
	update();
}

void
KDE2Decoration::updateTitleBar()
{
	qreal x, width;	
	const qreal scale = window()->scale();
	if (m_leftButtons && m_rightButtons) {
		x = m_leftButtons->geometry().right() + 1/scale;
		width = qMax<qreal>(0, m_rightButtons->geometry().left() - 2/scale - x);
	} else {
		x = 0;
		width = window()->width();
	}

	setTitleBar(QRectF(x, TITLE_EDGE_TOP/scale, width, m_titleHeight));
}

void
KDE2Decoration::createPixmaps()
{
	const QPalette palette = window()->palette();
	const QColor activeTitleColor(window()->color(KDecoration3::ColorGroup::Active,
												  KDecoration3::ColorRole::TitleBar));
	const QColor inactiveTitleColor(window()->color(KDecoration3::ColorGroup::Inactive,
													KDecoration3::ColorRole::TitleBar));
	const QColor activeButtonColor(window()->color(QPalette::Active, QPalette::Button));
	const QColor inactiveButtonColor(window()->color(QPalette::Inactive, QPalette::Button));
	const qreal scale = window()->scale();

	// Titlebar stipple
	if (true) { // TODO: add option to show/hide the stipple
		QPainter p;
		QPainter maskPainter;		
		int i, x, y;
		m_pixmaps.titlePix = QPixmap(132, qRound(m_titleHeight*scale)+2);
		m_pixmaps.titlePix.fill(Qt::transparent);
		QBitmap mask(132, qRound(m_titleHeight*scale)+2);
		mask.fill(Qt::color0);

		p.begin(&m_pixmaps.titlePix);
		maskPainter.begin(&mask);
		maskPainter.setPen(Qt::color1);

		for(i=0, y=2; i < 9; ++i, y+=4) {
			for(x=1; x <= 132; x+=3) {
				p.setPen(activeTitleColor.lighter(150));
				p.drawPoint(x, y);
				maskPainter.drawPoint(x, y);
				p.setPen(activeTitleColor.darker(150));
				p.drawPoint(x+1, y+1);
				maskPainter.drawPoint(x+1, y+1);
			}
		}
		maskPainter.end();
		p.end();
		m_pixmaps.titlePix.setMask(mask);
	} else {
		m_pixmaps.titlePix = QPixmap();
	}

	QPainter p;
	
	// Pins
	m_pixmaps.pinUpPix = QPixmap(16, 16);
	m_pixmaps.pinUpPix.fill(Qt::transparent);
	p.begin( &m_pixmaps.pinUpPix );
	colorBitmaps( &p, palette, 0, 0, 16, 16, true, pinup_white_bits,
				  pinup_gray_bits, nullptr, nullptr, pinup_dgray_bits, nullptr );
	p.end();
	m_pixmaps.pinUpPix.setMask(QBitmap::fromData(
								   QSize(16, 16),
								   pinup_mask_bits, QImage::Format_MonoLSB));

	m_pixmaps.pinDownPix = QPixmap(16, 16);
	m_pixmaps.pinDownPix.fill(Qt::transparent);
	p.begin( &m_pixmaps.pinDownPix );
	colorBitmaps( &p, palette, 0, 0, 16, 16, true, pindown_white_bits,
				  pindown_gray_bits, nullptr, nullptr, pindown_dgray_bits, nullptr );
	p.end();
	m_pixmaps.pinDownPix.setMask(QBitmap::fromData(
									 QSize(16, 16),
									 pindown_mask_bits, QImage::Format_MonoLSB));

	auto drawButtonBackground = [](QPixmap &pixmap, const QColor &bg, const bool sunken) {
		QPainter p;
		const int w = pixmap.width();
		const int h = pixmap.height();
		const int x2 = w-1;
		const int y2 = h-1;

		// Colors
		const QColor light = bg.lighter(150);
		const QColor dark = bg.darker();
		const QColor mid = bg.darker(150);

		// background
		drawGradient(pixmap, bg.lighter(130), bg.darker(130));

		p.begin(&pixmap);
		// outer frame
		p.setPen(mid);
		p.drawLine(0, 0, x2, 0);
		p.drawLine(0, 0, 0, y2);
		p.setPen(light);
		p.drawLine(x2, 0, x2, y2);
		p.drawLine(0, y2, x2, y2);
		p.setPen(dark);
		p.drawRect(1, 1, w-3, h-3);
		p.setPen(sunken ? mid : light);
		p.drawLine(2, 2, x2-2, 2);
		p.drawLine(2, 2, 2, y2-2);
		p.setPen(sunken ? light : mid);
		p.drawLine(x2-2, 2, x2-2, y2-2);
		p.drawLine(2, y2-2, x2-2, y2-2);
	};

	// Button backgrounds	
	QSize buttonPixSize(qRound(m_titleHeight * scale), qRound(m_titleHeight * scale));	
	m_pixmaps.leftBtnUpPix = QPixmap(buttonPixSize);
	m_pixmaps.leftBtnUpPix.fill(Qt::transparent);
	m_pixmaps.leftBtnDownPix = QPixmap(buttonPixSize);
	m_pixmaps.leftBtnDownPix.fill(Qt::transparent);
	m_pixmaps.ileftBtnUpPix = QPixmap(buttonPixSize);
	m_pixmaps.ileftBtnUpPix.fill(Qt::transparent);
	m_pixmaps.ileftBtnDownPix = QPixmap(buttonPixSize);
	m_pixmaps.ileftBtnDownPix.fill(Qt::transparent);

	m_pixmaps.rightBtnUpPix = QPixmap(buttonPixSize);
	m_pixmaps.rightBtnUpPix.fill(Qt::transparent);
	m_pixmaps.rightBtnDownPix = QPixmap(buttonPixSize);
	m_pixmaps.rightBtnDownPix.fill(Qt::transparent);
	m_pixmaps.irightBtnUpPix = QPixmap(buttonPixSize);
	m_pixmaps.irightBtnUpPix.fill(Qt::transparent);
	m_pixmaps.irightBtnDownPix = QPixmap(buttonPixSize);
	m_pixmaps.irightBtnDownPix.fill(Qt::transparent);
	
	drawButtonBackground( m_pixmaps.leftBtnUpPix, activeTitleColor, false );
	drawButtonBackground( m_pixmaps.leftBtnDownPix, activeTitleColor, true );

	drawButtonBackground( m_pixmaps.rightBtnUpPix, activeButtonColor, false );
	drawButtonBackground( m_pixmaps.rightBtnDownPix, activeButtonColor, true );

	drawButtonBackground( m_pixmaps.ileftBtnUpPix, inactiveTitleColor, false );
	drawButtonBackground( m_pixmaps.ileftBtnDownPix, inactiveTitleColor, true );

	drawButtonBackground( m_pixmaps.irightBtnUpPix, inactiveButtonColor, false );
	drawButtonBackground( m_pixmaps.irightBtnDownPix, inactiveButtonColor, true );
}

void
KDE2Decoration::paint(QPainter *p, const QRectF &repaintRegion)
{	
	int offset;

	// Colors
	const QPalette palette = window()->palette();
	const QColor titleColor(window()->color(window()->isActive() ? KDecoration3::ColorGroup::Active :
											KDecoration3::ColorGroup::Inactive,
											KDecoration3::ColorRole::TitleBar));
	const QColor frameColor(window()->color(window()->isActive() ? KDecoration3::ColorGroup::Active :
											KDecoration3::ColorGroup::Inactive,
											KDecoration3::ColorRole::Frame));
	const QColor foregroundColor(window()->color(window()->isActive() ? KDecoration3::ColorGroup::Active :
												 KDecoration3::ColorGroup::Inactive,
												 KDecoration3::ColorRole::Foreground));

	// Scale our QPainter as appropriate
	p->save();
	p->setRenderHint(QPainter::Antialiasing, false);
	const QTransform dt = scalePainter(p);

	// Window scale
	const qreal scale = dt.isIdentity() ? 1.0 : dt.m11();
	const int scaledTitleHeight = qRound(m_titleHeight * scale);
	const int scaledBorderWidth = qRound(m_borderWidth * scale);
	const int scaledGrabBorderWidth = qRound(m_grabBorderWidth * scale);

	// Obtain widget bounds.
	QRect r = mapScaledRect(dt, rect());
	const int x = r.x();
	const int y = r.y();
	const int x2 = r.right();
	const int y2 = r.bottom();
	const int w	 = r.width();
	const int h	 = r.height();

	// Fill the background of the decoration with the window color, since
	// with HiDPI scaling small 1px gaps can sometimes appear due to qdrawutil.h's rounding
	p->fillRect(r, palette.window());

	// Determine where to place the extended left titlebar
	const int leftFrameStart = (h > 42) ? y+scaledTitleHeight+26 : y+scaledTitleHeight;

	// Determine where to make the titlebar color transition
	r = mapScaledRect(dt, titleBar());
	const int rightOffset = r.x()+r.width()+1;

	// Create a disposable pixmap buffer for the titlebar
	// very early before drawing begins so there is no lag
	// during painting pixels.
	const int titleBufferWidth = rightOffset - x - 3;
	QPixmap titleBuffer;
	if (titleBufferWidth > 0 && scaledTitleHeight >= 0) {
		titleBuffer = QPixmap(titleBufferWidth, scaledTitleHeight + 1);
		titleBuffer.fill(Qt::transparent);
	}
	
	// Draw an outer black frame
	p->setPen(Qt::black);
	p->drawRect(x,y,w-1,h-1);

	// Draw part of the frame that is the titlebar color
	p->setPen(titleColor.lighter());
	p->drawLine(x+1, y+1, rightOffset-1, y+1);
	p->drawLine(x+1, y+1, x+1, leftFrameStart+scaledBorderWidth-4);

	// Draw titlebar colour separator line
	p->setPen(titleColor.darker());
	p->drawLine(rightOffset-1, y+1, rightOffset-1, y+scaledTitleHeight+2);

	p->fillRect(x+2, y+scaledTitleHeight+3,
				scaledBorderWidth-4, leftFrameStart+scaledBorderWidth-y-scaledTitleHeight-8,
				titleColor);

	
	// Finish drawing the titlebar extension
	p->setPen(Qt::black);
	p->drawLine(x+1, leftFrameStart+scaledBorderWidth-4, x+scaledBorderWidth-2, leftFrameStart-1);
	p->setPen(titleColor.darker(150));
	p->drawLine(x+scaledBorderWidth-2, y+scaledTitleHeight+3, x+scaledBorderWidth-2, leftFrameStart-2);
	
	// Fill out the border edges
	p->setPen(frameColor.lighter());
	p->drawLine(rightOffset, y+1, x2-1, y+1);
	p->drawLine(x+1, leftFrameStart+scaledBorderWidth-3, x+1, y2-1);
	p->setPen(frameColor.darker());
	p->drawLine(x2-1, y+1, x2-1, y2-1);
	p->drawLine(x+1, y2-1, x2-1, y2-1);

	p->setPen(frameColor);
	QPolygon a;
	const QBrush brush( frameColor, Qt::SolidPattern );
	p->setBrush(brush);
	a.setPoints( 4, x+2,			 leftFrameStart+scaledBorderWidth-4,
				 x+scaledBorderWidth-2, leftFrameStart,
				 x+scaledBorderWidth-2, y2-2,
				 x+2,			  y2-2);
	p->drawPolygon(a);
	p->setBrush(Qt::NoBrush);
	p->fillRect(x2-scaledBorderWidth+2, y+scaledTitleHeight+3,
				scaledBorderWidth-3, y2-y-scaledTitleHeight-4,
				frameColor);

	// Draw the bottom handle if required
	if (window()->isResizeable() && !window()->isMaximized()) {
		// We need to use non-scaled coordinates here, since qDrawShadePanel scales things internally, and as such
		// if we pre-scale the painter things get ugly.
		const int x = rect().x();
		const int x2 = rect().right() - 1; // remember -1 since rect() is a QRectF!!
		const int y2 = rect().bottom() - 1;
		const int w	 = rect().width();
		p->save();
		if (!dt.isIdentity()) // revert the painter transformation!
			p->setWorldTransform(dt, true);
		
		if (w > 50) {
			qDrawShadePanel(p, x+1, y2-m_grabBorderWidth+2, 2*m_borderWidth+12, m_grabBorderWidth-2,
							palette, false, 1, &palette.mid());
			qDrawShadePanel(p, x+2*m_borderWidth+13, y2-m_grabBorderWidth+2, w-4*m_borderWidth-26, m_grabBorderWidth-2,
							palette, false, 1, window()->isActive() ?
							&palette.window() :
							&palette.mid());
			qDrawShadePanel(p, x2-2*m_borderWidth-12, y2-m_grabBorderWidth+2, 2*m_borderWidth+12, m_grabBorderWidth-2,
							palette, false, 1, &palette.mid());
		} else
			qDrawShadePanel(p, x+1, y2-m_grabBorderWidth+2, w-2, m_grabBorderWidth-2,
							palette, false, 1, window()->isActive() ?
							&palette.window() :
							&palette.mid());
		offset = scaledGrabBorderWidth;
		p->restore();
	} else {
		p->fillRect(x+2, y2-scaledBorderWidth+2, w-4, scaledBorderWidth-3,
					frameColor);
		offset = scaledBorderWidth;
	}

	// Draw a frame around the wrapped widget.
	p->setPen( frameColor.darker() );
	p->drawRect( x+scaledBorderWidth-1, y+scaledTitleHeight+3, w-2*scaledBorderWidth+1, h-scaledTitleHeight-offset-3 );
	
	// Fill with frame color behind RHS buttons
	p->fillRect( rightOffset, y+2, x2-rightOffset-1, scaledTitleHeight+1, frameColor);

	// Draw the title bar
	if (!titleBuffer.isNull()) {
		QPainter p2(&titleBuffer);

		// Draw the title bar background
		p2.fillRect(titleBuffer.rect(), titleColor);

		// Draw the title text on the pixmap
		QFont fnt = settings()->font();
		fnt.setPointSizeF(fnt.pointSizeF() * scale);
		p2.setFont(fnt);

		// Draw the titlebar stipple if active and available
		if (window()->isActive() && !m_pixmaps.titlePix.isNull()) {
			const QFontMetrics fm(fnt);
			const int captionWidth = fm.horizontalAdvance(window()->caption());
			const int stippleWidth = r.width() - captionWidth - 4;
			if (stippleWidth > 0) {
				if (window()->caption().isRightToLeft())
					p2.drawTiledPixmap(r.x(), 0, stippleWidth,
									   scaledTitleHeight+1, m_pixmaps.titlePix);
				else
					p2.drawTiledPixmap(r.x()+captionWidth+3, 0, stippleWidth,
									   scaledTitleHeight+1, m_pixmaps.titlePix);
			}
		}

		p2.setPen(foregroundColor);
		p2.drawText(r.x(), 1, r.width()-1, r.height(),
					(window()->caption().isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter,
					window()->caption());
		p2.end();

		p->drawPixmap(x+2, y+2, titleBuffer);
	}
	p->restore();
	
	if (m_leftButtons)
		m_leftButtons->paint(p, repaintRegion);
	if (m_rightButtons)
		m_rightButtons->paint(p, repaintRegion);	
}

KDE2Button::KDE2Button(KDecoration3::DecorationButtonType type,
					   KDecoration3::DecorationButtonGroup::Position position,
					   KDecoration3::Decoration *decoration,
					   QObject *parent)
	: KDecoration3::DecorationButton(type, decoration, parent),
	  m_position(position)
{	
	setGeometry(QRectF(0,0,14,14)); // default to 14x14 as a backup

	using enum KDecoration3::DecorationButtonType;
	switch (type) {
	case Maximize:
		connect(decoration->window(), &KDecoration3::DecoratedWindow::maximizedChanged, this, &KDE2Button::setIconBits);
		break;
	case Shade:
		connect(decoration->window(), &KDecoration3::DecoratedWindow::shadedChanged, this, &KDE2Button::setIconBits);
		break;
	case KeepBelow:
		connect(decoration->window(), &KDecoration3::DecoratedWindow::keepBelowChanged, this, &KDE2Button::setIconBits);
		break;
	case KeepAbove:
		connect(decoration->window(), &KDecoration3::DecoratedWindow::keepAboveChanged, this, &KDE2Button::setIconBits);
		break;
	default:
		break;
	}

	setIconBits();
}

KDE2Button
*KDE2Button::create(KDecoration3::DecorationButtonType type,
					KDecoration3::DecorationButtonGroup::Position position,
					KDecoration3::Decoration *decoration,
					QObject *parent)
{
	if (auto d = qobject_cast<KDecoration3::Decoration *>(decoration)) {
		KDE2Button *b = new KDE2Button(type, position, d, parent);
		return b;
	} else
		return nullptr;	
}

void
KDE2Button::setIconBits()
{
	// Set decoration bitmap to be drawn
	using enum KDecoration3::DecorationButtonType;
	switch (type()) {
	case Minimize:
		m_iconBits = QBitmap::fromData(QSize(10,10), iconify_bits);
		break;
	case Maximize:
		m_iconBits = QBitmap::fromData(QSize(10,10), decoration()->window()->isMaximized() ? minmax_bits : maximize_bits);
		break;
	case Close:
		m_iconBits = QBitmap::fromData(QSize(10,10), close_bits);
		break;
	case ContextHelp:
		m_iconBits = QBitmap::fromData(QSize(10,10), question_bits);
		break;
	case Shade:
		m_iconBits = QBitmap::fromData(QSize(10,10), decoration()->window()->isShaded() ? shade_on_bits : shade_off_bits);
		break;
	case KeepBelow:
		m_iconBits = QBitmap::fromData(QSize(10,10), decoration()->window()->isKeepBelow() ? below_on_bits : below_off_bits);
		break;
	case KeepAbove:
		m_iconBits = QBitmap::fromData(QSize(10,10), decoration()->window()->isKeepAbove() ? above_on_bits : above_off_bits);
		break;
	default:
		m_iconBits = QBitmap();
		break;
	}
	update();
}

void
KDE2Button::paint(QPainter *p, const QRectF &repaintRegion)
{
	Q_UNUSED(repaintRegion);
	if (type() == KDecoration3::DecorationButtonType::Spacer)
		return;

	const auto *deco = qobject_cast<KDE2Decoration *>(decoration());
	if (!deco)
		return;
	const KDE2Pixmaps &pixmaps = deco->pixmaps();

	// Get scaled button geometry
	p->save();
	p->setRenderHint(QPainter::Antialiasing, false);
	const QRect geometryScaled = mapScaledRect(scalePainter(p), geometry());
	const int x = geometryScaled.x();
	const int y = geometryScaled.y();
	const int w	 = geometryScaled.width();
	const int h = geometryScaled.height();
	
	const bool active = deco->window()->isActive();
	if (!m_iconBits.isNull()) {
		// First draw the button background
		QPixmap btnbg;
		if (isLeft() )	{
			if (isPressed())
				btnbg = active ?
					pixmaps.leftBtnDownPix : pixmaps.ileftBtnDownPix;
			else
				btnbg = active ?
					pixmaps.leftBtnUpPix : pixmaps.ileftBtnUpPix;
		} else {
			if (isPressed())
				btnbg = active ?
					pixmaps.rightBtnDownPix : pixmaps.irightBtnDownPix;
			else
				btnbg = active ?
					pixmaps.rightBtnUpPix : pixmaps.irightBtnUpPix;
		}
		p->drawPixmap(geometryScaled,btnbg);

		// Next draw the button icon
		const QColor btnColor = isLeft()
			? decoration()->window()->color(active ? KDecoration3::ColorGroup::Active : KDecoration3::ColorGroup::Inactive,
											KDecoration3::ColorRole::TitleBar)
			: decoration()->window()->color(active ? QPalette::Active : QPalette::Inactive,
											QPalette::Button);
		const bool darkDeco = qGray(btnColor.rgb()) > 127;

		if (isHovered())
			p->setPen( darkDeco ? Qt::darkGray : Qt::lightGray );
		else
			p->setPen( darkDeco ? Qt::black : Qt::white );

		const int xOff = x + (w-10)/2;
		const int yOff = y + (h-10)/2;
		p->drawPixmap(isPressed() ? xOff+1: xOff, isPressed() ? yOff+1 : yOff, m_iconBits);
	} else {
		QPixmap btnpix;
		if (type() == KDecoration3::DecorationButtonType::OnAllDesktops) {
			btnpix = isChecked() ? pixmaps.pinDownPix : pixmaps.pinUpPix;
		} else {
			const int iconSize = KIconLoader::global()->currentSize(KIconLoader::Small);
			btnpix = decoration()->window()->icon().pixmap(iconSize,iconSize);
		}

		if (isHovered())
			btnpix = pixmapIntensity(btnpix, 0.8);

		if (w < 16) {
			btnpix.convertFromImage(btnpix.toImage().scaled(12, 12, Qt::KeepAspectRatio, Qt::SmoothTransformation));
			p->drawPixmap(x,y,btnpix);
		} else {
			p->drawPixmap(x + w/2-8, y + h/2-8, btnpix);
		}		
	}
	p->restore();
}

#include "kde2.moc"
