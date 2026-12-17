/*
  SPDX-FileCopyrightText: 2026-2027 neeeeow <https://github.com/neeeeow>

  SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

#include "painteditem.h"

class StyledFrame : public PaintedItem
{
	/*
	   QML element which draws a frame using QStyle
	*/
	  
	Q_OBJECT
	QML_ELEMENT
	// Line width to be used by the frame. By Qt6 conventions, QStyle always uses
	// PM_DefaultFrameWidth for a styled frame's line width
	Q_PROPERTY(int lineWidth READ lineWidth NOTIFY styleChanged FINAL)
public:
	explicit StyledFrame(QQuickItem *parent = nullptr) : PaintedItem(parent) {}
	int lineWidth() const {
		return style() ? style()->pixelMetric(QStyle::PM_DefaultFrameWidth) : 1; // 1 is the default linewidth of a QFrame
	}
	
private:		
	void paint(QPainter *p) const override {
		if (!style())
			return;

		QStyleOptionFrame frame;
		frame.QStyleOption::operator=(baseStyleOption());
		frame.frameShape = QFrame::StyledPanel;
		frame.lineWidth = lineWidth();
		if (!isSunken())
			frame.state |= QStyle::State_Raised;	

		style()->drawControl(QStyle::CE_ShapedFrame, &frame, p);
	}
};
