#include "ChessView.hpp"
#include "ChessScene.hpp"

#include <QKeyEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QShowEvent>

ChessView::ChessView(ChessScene *scene, QWidget *parent)
	: QGraphicsView(scene, parent)
{
	setAlignment(Qt::AlignCenter);
	setFrameShape(QFrame::NoFrame);
	setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing |
				   QPainter::SmoothPixmapTransform);
	setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	setFocusPolicy(Qt::StrongFocus);
	setAccessibleName(tr("Chessboard"));
	setAccessibleDescription(tr("Use the arrow keys to navigate squares and Enter or Space to select."));
	setToolTip(tr("Click or drag pieces. With keyboard focus, use the arrows and Enter."));
}

void ChessView::resizeEvent(QResizeEvent *event)
{
	QGraphicsView::resizeEvent(event);
	fitScene();
}

void ChessView::showEvent(QShowEvent *event)
{
	QGraphicsView::showEvent(event);
	fitScene();
}

void ChessView::keyPressEvent(QKeyEvent *event)
{
	auto *board = static_cast<ChessScene *>(scene());
	QPoint step;
	switch (event->key())
	{
	case Qt::Key_Left:  step = QPoint(-1, 0); break;
	case Qt::Key_Right: step = QPoint(1, 0); break;
	case Qt::Key_Up:    step = QPoint(0, -1); break;
	case Qt::Key_Down:  step = QPoint(0, 1); break;
	case Qt::Key_Return:
	case Qt::Key_Enter:
	case Qt::Key_Space:
		board->setKeyboardSquare(m_cursor);
		board->activateSquare(m_cursor);
		return;
	default:
		QGraphicsView::keyPressEvent(event);
		return;
	}
	m_cursor += board->blackAtBottom() ? -step : step;
	m_cursor.setX(qBound(0, m_cursor.x(), ChessScene::kBoardSize - 1));
	m_cursor.setY(qBound(0, m_cursor.y(), ChessScene::kBoardSize - 1));
	board->setKeyboardSquare(m_cursor);
}

void ChessView::focusOutEvent(QFocusEvent *event)
{
	if (auto *board = static_cast<ChessScene *>(scene()))
		board->setKeyboardSquare(std::nullopt);
	QGraphicsView::focusOutEvent(event);
}

void ChessView::focusInEvent(QFocusEvent *event)
{
	QGraphicsView::focusInEvent(event);
	if (event->reason() == Qt::TabFocusReason || event->reason() == Qt::BacktabFocusReason)
	{
		if (auto *board = static_cast<ChessScene *>(scene()))
			board->setKeyboardSquare(m_cursor);
	}
}

void ChessView::fitScene()
{
	const qreal side = qMin(viewport()->width(), viewport()->height());
	if (side > 0)
	{
		const qreal scale = side / scene()->sceneRect().width();
		setTransform(QTransform::fromScale(scale, scale));
		centerOn(scene()->sceneRect().center());
	}
}
