/*
  SPDX-FileCopyrightText: 2026-2027 neeeeow <https://github.com/neeeeow>

  SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "painteditem.h"

#include <QQuickWindow>
#include <QSGNode>
#include <QSGSimpleTextureNode>
#include <QPainter>
#include <QApplication>
#include <QImage>

#include <QtQuick/private/qquickpalette_p.h>

PaintedItem::PaintedItem(QQuickItem *parent) : QQuickItem(parent)
{
	setFlag(QQuickItem::ItemHasContents, true);
}

void
PaintedItem::componentComplete()
{
	QQuickItem::componentComplete();

	// Load the active QStyle
	loadStyle();

	// Load in the QQuickPalette
	m_quickPalette = qvariant_cast<QQuickPalette *>(property("palette"));

	// Connect signals
	connect(qGuiApp, &QGuiApplication::layoutDirectionChanged, this, &PaintedItem::requestRepaint, Qt::UniqueConnection);
	connect(this, &PaintedItem::propertyChanged, this, &PaintedItem::requestRepaint, Qt::UniqueConnection);
	connect(this, &PaintedItem::styleChanged, this, &PaintedItem::requestRepaint, Qt::UniqueConnection);
	connect(this, &QQuickItem::paletteChanged, this, &PaintedItem::requestRepaint, Qt::UniqueConnection);

	// Request the initial repaint
	requestRepaint();
}

void
PaintedItem::loadStyle()
{
	if (QCoreApplication::closingDown())
		return;
	m_style = QApplication::style();
	// We cannot connect to QEvent::StyleChange, so we do it this way instead
	if (m_style) {
	    connect(m_style, &QObject::destroyed, this, &PaintedItem::loadStyle,
				static_cast<Qt::ConnectionType>(Qt::QueuedConnection | Qt::UniqueConnection));
	}
	Q_EMIT styleChanged();
}	

QPalette
PaintedItem::palette() const
{
	if (!m_quickPalette)
		return QPalette();
	QPalette palette = m_quickPalette->toQPalette();
	if (!isEnabled())
		palette.setCurrentColorGroup(QPalette::Disabled);
	else if (window() && !window()->isActive())
		palette.setCurrentColorGroup(QPalette::Inactive);
	else
		palette.setCurrentColorGroup(QPalette::Active);
	return palette;
}

QStyleOption
PaintedItem::baseStyleOption() const
{
	QStyleOption opt;
	opt.palette = palette();
	opt.rect = rect();
	opt.direction = QGuiApplication::layoutDirection();
	if (isEnabled())
		opt.state |= QStyle::State_Enabled;
	if ((window() && window()->isActive()) || !window())
		// If the window pointer is null, just default to the active state
		opt.state |= QStyle::State_Active;
	if (hasActiveFocus())
		opt.state |= QStyle::State_HasFocus;
	if (isHovered())
		opt.state |= QStyle::State_MouseOver;
	if (isSunken())
		opt.state |= QStyle::State_Sunken;
	if (isChecked())
		opt.state |= QStyle::State_On;
	return opt;
}

void
PaintedItem::scalePainter(QPainter *painter)
{
	if (!painter)
		return;
	const QTransform dt = painter->deviceTransform();
	if (dt.type() <= QTransform::TxScale && !dt.isIdentity())
		painter->setWorldTransform(dt.inverted(), true);
}

void
PaintedItem::updatePolish()
{
	QQuickItem::updatePolish();

	// Here we paint the control to the internal QImage
	if (size().isEmpty() || !window() || !m_style) {
		m_paintedImage = QImage(); // Clear out the QImage
		m_imageDirty = false;
		update();
		return;
	}

	const qreal dpr = window()->effectiveDevicePixelRatio();
	const QSize imgSize(width()*dpr, height()*dpr); // conversion to int implicitly floors, which is what we want to avoid elements bleeding.

	if (m_paintedImage.size() != imgSize)
		m_paintedImage = QImage(imgSize, QImage::Format_ARGB32_Premultiplied);
	m_paintedImage.setDevicePixelRatio(dpr);
	m_paintedImage.fill(Qt::transparent);

	QPainter painter(&m_paintedImage);
	const QSize logicalSize = rect().size();
	if (!logicalSize.isEmpty()) {
		// We scale the painter to ensure that the logical size directly
		// corresponds to the pixels of the texture image.
		const qreal sx = qreal(imgSize.width()) / (logicalSize.width() * dpr);
		const qreal sy = qreal(imgSize.height()) / (logicalSize.height() * dpr);
		if (!qFuzzyCompare(sx, qreal(1.0)) || !qFuzzyCompare(sy, qreal(1.0)))
			painter.scale(sx, sy);
	}
	paint(&painter);
	painter.end();

	m_imageDirty = true;
	update();
}


QSGNode *
PaintedItem::updatePaintNode(QSGNode *oldNode, QQuickItem::UpdatePaintNodeData *)
{		
	auto *node = static_cast<QSGSimpleTextureNode *>(oldNode);

	if (m_paintedImage.isNull() || !window()) {
		// If we cannot create a texture or there is no window to draw on,
		// the node should not exist.
		delete node;
		return nullptr;
	}

	if (!node || m_imageDirty) {
		auto *texture = window()->createTextureFromImage(m_paintedImage, QQuickWindow::TextureCanUseAtlas);
		if (!texture) {
			delete node;
			return nullptr;
		}

		if (!node) {
			node = new QSGSimpleTextureNode();
			node->setOwnsTexture(true);
			node->setFiltering(QSGTexture::Nearest);
		}

		node->setTexture(texture);
		m_imageDirty = false;
	}

	// Snap the top left corner to the nearest pixel
	const qreal dpr = window()->effectiveDevicePixelRatio();
	const QRectF sceneRect = mapRectToScene(boundingRect());
	const qreal pxX = qFloor(sceneRect.left() * dpr + 0.5);
	const qreal pxY = qFloor(sceneRect.top() * dpr + 0.5);
	const QRectF bounds = mapRectFromScene(QRectF(
											   pxX / dpr,
											   pxY / dpr,
											   m_paintedImage.width() / dpr,
											   m_paintedImage.height() / dpr
											   ));
	node->setRect(bounds);
	return node;
}

void
PaintedItem::itemChange(QQuickItem::ItemChange change, const QQuickItem::ItemChangeData &value)
{
	QQuickItem::itemChange(change, value);
	switch (change) {
	case ItemEnabledHasChanged:
	case ItemActiveFocusHasChanged:
	case ItemAntialiasingHasChanged:
	case ItemDevicePixelRatioHasChanged:
	case ItemSceneChange:
		requestRepaint();
		break;
	default:
		break;
	}
}

void
PaintedItem::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
	QQuickItem::geometryChange(newGeometry, oldGeometry);

	// We only need to repaint the image if the geometry size changes ...
	if (newGeometry.size() != oldGeometry.size())
		requestRepaint();
	// ... however, we will need to update the paint node if
	// position changes, since our HiDPI corrections depend on position
	else if (newGeometry.topLeft() != oldGeometry.topLeft())
		update();
}
