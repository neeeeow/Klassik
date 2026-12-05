/*
  SPDX-FileCopyrightText: 2026-2027 neeeeow <https://github.com/neeeeow>

  SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "popuptitle.h"

#include <QPainter>
#include <QStyle>
#include <QStyleOptionHeader>

Widgets::PopupTitleWidget::PopupTitleWidget(const QIcon &icon, const QString &title, QWidget *parent)
	: QWidget(parent), m_icon(icon), m_title(title)
{
	setAttribute(Qt::WA_TransparentForMouseEvents);
}

void
Widgets::PopupTitleWidget::paintEvent(QPaintEvent *)
{
	QPainter p(this);

	// Draw the background
	QStyleOptionHeader header;
	header.initFrom(this);
	header.state |= QStyle::State_Enabled;
	header.palette.setCurrentColorGroup(QPalette::Active);
	style()->drawControl(QStyle::CE_HeaderSection, &header, &p, this);

	// Set up QPainter
	QFont f(font());
	f.setBold(true);
	p.setFont(f);		

	// Rect for drawing the title text
	QRect titleRect;
	// Flags for drawing the text
	int tf;
	
	// Draw the contents
	if (!m_icon.isNull()) {
		const int iconExtent = style()->pixelMetric(QStyle::PM_SmallIconSize);
		const QRect iconRect = style()->visualRect(
			header.direction, rect(),
			QRect(4, 0, iconExtent, height()));
		titleRect = style()->visualRect(
			header.direction, rect(),
			QRect(iconExtent + 8, 0, width() - iconExtent - 12, height()));
		tf = Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine | Qt::TextHideMnemonic;

		const QPixmap pixmap = m_icon.pixmap(QSize(iconExtent, iconExtent), devicePixelRatioF());
		QRect pmr(QPoint(0, 0), pixmap.size() / pixmap.devicePixelRatio());
		pmr.moveCenter(iconRect.center());		
		p.drawPixmap(pmr.topLeft(), pixmap);
	} else {
		titleRect = rect().adjusted(4,0,-4,0);
		tf = Qt::AlignCenter | Qt::TextSingleLine | Qt::TextHideMnemonic;
	}

	if (!m_title.isEmpty()) {
		QPalette pal = palette();
		pal.setCurrentColorGroup(QPalette::Active);
		style()->drawItemText(&p, titleRect, tf, pal, true, m_title, QPalette::ButtonText);
	}
}


QSize
Widgets::PopupTitleWidget::sizeHint() const
{
	QFont f(font());
	f.setBold(true);
	const QFontMetrics fm(f);
	const int iconExtent = style()->pixelMetric(QStyle::PM_SmallIconSize);
	const bool hasIcon = !m_icon.isNull();
	
	const int textWidth = fm.size(Qt::TextSingleLine | Qt::TextHideMnemonic, m_title).width();
	const int w = textWidth + (hasIcon ? iconExtent + 12 : 8);
	const int h = qMax(hasIcon ? iconExtent : 0, fm.height()) + 8;
	return QSize(w, h);
}
