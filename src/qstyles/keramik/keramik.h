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

#pragma once

#include <QCommonStyle>
#include <QPainter>
#include <QStylePlugin>

class KeramikStylePlugin : public QStylePlugin
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QStyleFactoryInterface" FILE "keramik.json")

public:
	QStyle *create(const QString &key) override;
};

class KeramikStyle : public QCommonStyle
{
	Q_OBJECT

public:
	KeramikStyle();
	~KeramikStyle() override;

	using QCommonStyle::polish;
	using QCommonStyle::unpolish;
	void polish(QWidget *widget) override;
	void unpolish(QWidget *widget) override;
	void polish(QPalette &pal) override;

	QPixmap standardPixmap(StandardPixmap sp, const QStyleOption *opt = nullptr,
						   const QWidget *widget = nullptr) const override;

	QIcon standardIcon(StandardPixmap sp, const QStyleOption *opt = nullptr,
					   const QWidget *widget = nullptr) const override;

	void drawPrimitive(PrimitiveElement pe, const QStyleOption *opt,
					   QPainter *p, const QWidget *widget = nullptr) const override;

	void drawControl(ControlElement control, const QStyleOption *opt,
					 QPainter *p, const QWidget *widget = nullptr) const override;

	QRect subElementRect(SubElement element, const QStyleOption *opt,
						 const QWidget *widget = nullptr) const override;

	void drawComplexControl(ComplexControl control, const QStyleOptionComplex *opt,
							QPainter *p, const QWidget *widget = nullptr) const override;

	QRect subControlRect(ComplexControl control, const QStyleOptionComplex *opt,
						 SubControl sc, const QWidget *widget = nullptr) const override;

	SubControl hitTestComplexControl(ComplexControl control, const QStyleOptionComplex *opt,
									 const QPoint &pos, const QWidget *widget = nullptr) const override;

	int pixelMetric(PixelMetric metric, const QStyleOption *opt = nullptr,
					const QWidget *widget = nullptr) const override;

	QSize sizeFromContents(ContentsType contents, const QStyleOption *opt,
						   const QSize &contentsSize,
						   const QWidget *widget = nullptr) const override;

	int styleHint(StyleHint sh, const QStyleOption *opt = nullptr,
				  const QWidget *widget = nullptr,
				  QStyleHintReturn *hret = nullptr) const override;

private:
	enum TitleBarMode
	{
		TitleBarNone = 0,
		TitleBarRegular,
		TitleBarMaximized
	};

	mutable bool m_forceSmallMode = false;
	mutable bool m_customScrollMode = false;
	mutable TitleBarMode m_titleBarMode = TitleBarNone;

	mutable const void *m_activeSubLineTarget = nullptr;
	mutable bool m_subLine2Active = false;
};
