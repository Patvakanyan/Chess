#include "ChessScene.hpp"
#include "theme/Theme.hpp"

#include <cctype>
#include <stdexcept>
#include <QApplication>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsSimpleTextItem>
#include <QPainter>
#include <QVariantAnimation>

namespace
{
	constexpr int kCoordinateMargin = 28;
	constexpr int kGlyphReferenceSize = 100;
	constexpr char kFiles[] = "abcdefgh";
	const QColor kWhitePieceFill(0xf3, 0xe5, 0xc8);
	const QColor kWhitePieceOutline(0x35, 0x28, 0x1d);
	const QColor kBlackPieceFill(0x24, 0x24, 0x24);
	const QColor kBlackPieceOutline(0xc8, 0xb9, 0x9c);

	enum Layer { Square, Highlight, Piece, Coordinate, Cursor, Drag };

	bool isLightSquare(int row, int column)
	{
		return (row + column) % 2 == 0;
	}

	// Unicode "black" chess glyphs (solid shapes) are used for both sides;
	// fill and outline colors distinguish the teams.
	constexpr char16_t glyphFor(PieceKind kind)
	{
		switch (kind)
		{
		case PieceKind::King:
			return 0x265A;
		case PieceKind::Queen:
			return 0x265B;
		case PieceKind::Rook:
			return 0x265C;
		case PieceKind::Bishop:
			return 0x265D;
		case PieceKind::Knight:
			return 0x265E;
		case PieceKind::Pawn:
			return 0x265F;
		}
		return 0;
	}


	QFont pieceFont()
	{
		QFont font;
		font.setFamilies({QStringLiteral("Noto Sans Symbols 2"),
						  QStringLiteral("Segoe UI Symbol"),
						  QStringLiteral("Apple Symbols"),
						  QStringLiteral("DejaVu Sans")});
		font.setPixelSize(kGlyphReferenceSize);
		return font;
	}
}

PieceView PieceView::fromFenChar(char symbol)
{
	const bool white = std::isupper(static_cast<unsigned char>(symbol)) != 0;
	switch (std::toupper(static_cast<unsigned char>(symbol)))
	{
	case 'K': return {PieceKind::King, white};
	case 'Q': return {PieceKind::Queen, white};
	case 'R': return {PieceKind::Rook, white};
	case 'B': return {PieceKind::Bishop, white};
	case 'N': return {PieceKind::Knight, white};
	case 'P': return {PieceKind::Pawn, white};
	default: throw std::invalid_argument("Unknown FEN piece");
	}
}

void ChessScene::showLayout(const std::array<std::array<char, 8>, 8> &layout)
{
	PositionView view;
	for (int row = 0; row < kBoardSize; ++row)
		for (int col = 0; col < kBoardSize; ++col)
			if (const char symbol = layout[row][col])
				view.board[row][col] = PieceView::fromFenChar(symbol);
	showPosition(view);
}

ChessScene::ChessScene(QObject *parent, bool blackAtBottom)
	: QGraphicsScene(parent), m_blackAtBottom(blackAtBottom)
{
	setSceneRect(-kCoordinateMargin, 0, kBoardPixels + kCoordinateMargin, kBoardPixels + kCoordinateMargin);
	addRect(sceneRect(), Qt::NoPen, Theme::darkSquare.darker(230))->setZValue(Square - 1);
	drawBoardSquares();
	drawCoordinates();
}

QPointF ChessScene::displayedCenter(QPoint square) const
{
	if (m_blackAtBottom)
		square = QPoint(kBoardSize - 1 - square.x(), kBoardSize - 1 - square.y());
	return QPointF((square.x() + 0.5) * kSquareSize, (square.y() + 0.5) * kSquareSize);
}

std::optional<QPoint> ChessScene::boardSquare(const QPointF &point) const
{
	if (point.x() < 0 || point.x() >= kBoardPixels || point.y() < 0 || point.y() >= kBoardPixels)
		return std::nullopt;
	const QPoint square(static_cast<int>(point.x()) / kSquareSize, static_cast<int>(point.y()) / kSquareSize);
	if (m_blackAtBottom)
		return QPoint(kBoardSize - 1 - square.x(), kBoardSize - 1 - square.y());
	return square;
}

void ChessScene::drawBoardSquares()
{
	for (int row = 0; row < kBoardSize; ++row)
	{
		for (int column = 0; column < kBoardSize; ++column)
		{
			const QColor color = isLightSquare(row, column) ? Theme::lightSquare : Theme::darkSquare;
			auto *square = addRect(column * kSquareSize, row * kSquareSize,
				kSquareSize, kSquareSize, Qt::NoPen, color);
			square->setZValue(Square);
		}
	}
}

void ChessScene::drawCoordinates()
{
	qDeleteAll(m_coordinates);
	m_coordinates.clear();
	QFont font = QApplication::font();
	font.setPixelSize(19);
	font.setBold(true);

	for (int index = 0; index < kBoardSize; ++index)
	{
		const int fileIndex = m_blackAtBottom ? kBoardSize - 1 - index : index;
		auto *file = addSimpleText(QString(QLatin1Char(kFiles[fileIndex])), font);
		file->setPos(index * kSquareSize + (kSquareSize - file->boundingRect().width()) / 2,
			kBoardPixels + (kCoordinateMargin - file->boundingRect().height()) / 2);
		file->setBrush(Theme::lightSquare);
		file->setZValue(Coordinate);
		m_coordinates.push_back(file);

		const int rankNumber = m_blackAtBottom ? index + 1 : kBoardSize - index;
		auto *rank = addSimpleText(QString::number(rankNumber), font);
		rank->setPos(-(kCoordinateMargin + rank->boundingRect().width()) / 2,
			index * kSquareSize + (kSquareSize - rank->boundingRect().height()) / 2);
		rank->setBrush(Theme::lightSquare);
		rank->setZValue(Coordinate);
		m_coordinates.push_back(rank);
	}
}

const QPainterPath &ChessScene::glyphPath(PieceKind kind)
{
	const int key = static_cast<int>(kind);

	auto it = m_glyphCache.find(key);
	if (it == m_glyphCache.end())
	{
		QPainterPath path;
		path.addText(0, 0, pieceFont(), QString(QChar(glyphFor(kind))));
		it = m_glyphCache.insert(key, path);
	}
	return it.value();
}

QGraphicsPathItem *ChessScene::createPieceItem(const PieceView &piece, QPoint square)
{
	const QPainterPath &path = glyphPath(piece.kind);
	const QRectF bounds = path.boundingRect();
	if (bounds.isEmpty())
		return nullptr;

	auto *item = addPath(path);
	item->setBrush(piece.white ? kWhitePieceFill : kBlackPieceFill);
	item->setPen(QPen(piece.white ? kWhitePieceOutline : kBlackPieceOutline, 1.8));
	item->setZValue(Piece);

	const qreal scale = kSquareSize * 0.72 / qMax(bounds.height(), bounds.width());
	item->setTransformOriginPoint(bounds.center());
	item->setScale(scale);
	item->setPos(displayedCenter(square) - bounds.center());
	return item;
}

QGraphicsPathItem *ChessScene::pieceItem(QPoint square) const
{
	return m_items[square.y()][square.x()];
}

void ChessScene::rebuildPieces()
{
	for (int row = 0; row < kBoardSize; ++row)
	{
		for (int column = 0; column < kBoardSize; ++column)
		{
			auto *&item = m_items[row][column];
			delete item;
			const auto &piece = m_position.board[row][column];
			item = piece ? createPieceItem(*piece, QPoint(column, row)) : nullptr;
		}
	}
}

void ChessScene::showPosition(const PositionView &position, bool animate)
{
	stopAnimation();
	resetPointer();
	const Board previous = m_position.board;
	m_position = position;
	rebuildPieces();
	refreshHighlights();
	if (animate && Theme::animationsEnabled() && position.lastMove.size() == 2)
		animatePieces(previous);
}

void ChessScene::animatePieces(const Board &previous)
{
	struct Slide { QGraphicsPathItem *item; QPointF end; QPointF offset; };
	QVector<Slide> slides;
	const QPoint from = m_position.lastMove.first();
	const QPoint to = m_position.lastMove.last();
	const auto addSlide = [this, &slides](QPointF source, QPoint destination)
	{
		if (auto *item = pieceItem(destination))
			slides.push_back({item, item->pos(), source - displayedCenter(destination)});
	};
	addSlide(m_dropOrigin.value_or(displayedCenter(from)), to);

	// A secondary piece can move in the same accepted position update.
	// Match removed pieces to new pieces in the snapshots (the main move is already paired).
	for (int row = 0; row < kBoardSize; ++row)
	{
		for (int column = 0; column < kBoardSize; ++column)
		{
			const QPoint destination(column, row);
			const auto &piece = m_position.board[row][column];
			if (destination == to || !piece || previous[row][column])
				continue;

			for (int sourceColumn = 0; sourceColumn < kBoardSize; ++sourceColumn)
			{
				const auto &oldPiece = previous[row][sourceColumn];
				if (QPoint(sourceColumn, row) != from && oldPiece &&
					oldPiece->white == piece->white && oldPiece->kind == piece->kind &&
					!m_position.board[row][sourceColumn])
				{
					addSlide(displayedCenter(QPoint(sourceColumn, row)), destination);
					break;
				}
			}
		}
	}

	m_animation = new QVariantAnimation(this);
	m_animation->setDuration(180);
	m_animation->setStartValue(0.0);
	m_animation->setEndValue(1.0);
	m_animation->setEasingCurve(QEasingCurve::OutCubic);
	for (const Slide &slide : slides)
		slide.item->setPos(slide.end + slide.offset);
	connect(m_animation, &QVariantAnimation::valueChanged, this, [slides](const QVariant &value)
	{
		for (const Slide &slide : slides)
			slide.item->setPos(slide.end + slide.offset * (1 - value.toReal()));
	});
	m_animation->start();
}

void ChessScene::stopAnimation()
{
	delete m_animation;
	m_animation = nullptr;
}

void ChessScene::flip()
{
	stopAnimation();
	resetPointer();
	m_blackAtBottom = !m_blackAtBottom;
	rebuildPieces();
	drawCoordinates();
	refreshHighlights();
}

QPixmap ChessScene::pieceIcon(PieceKind kind, bool white, int size)
{
	QPainterPath path;
	path.addText(0, 0, pieceFont(), QString(QChar(glyphFor(kind))));
	const QRectF b = path.boundingRect();

	QPixmap pix(size, size);
	pix.fill(Qt::transparent);

	QPainter p(&pix);
	p.setRenderHint(QPainter::Antialiasing);

	if (b.isEmpty())
		return pix;
	const qreal s = qMin(size * 0.85 / b.width(), size * 0.85 / b.height());
	p.translate(size / 2.0, size / 2.0);
	p.scale(s, s);
	p.translate(-b.center());

	p.setBrush(white ? kWhitePieceFill : kBlackPieceFill);
	p.setPen(QPen(white ? kWhitePieceOutline : kBlackPieceOutline, 1.8));
	p.drawPath(path);
	return pix;
}

void ChessScene::showSelection(std::optional<QPoint> selected, const QVector<QPoint> &targets)
{
	m_selected = selected;
	m_targets = targets;
	refreshHighlights();
}

void ChessScene::refreshHighlights()
{
	qDeleteAll(m_highlights);
	m_highlights.clear();
	const auto &c = Theme::colors();
	const auto bounds = [this](QPoint square, qreal size)
	{
		const QPointF center = displayedCenter(square);
		return QRectF(center.x() - size / 2, center.y() - size / 2, size, size);
	};
	const auto mark = [this, &bounds](QPoint square, QColor color, int opacity)
	{
		color.setAlpha(opacity);
		auto *item = addRect(bounds(square, kSquareSize), Qt::NoPen, color);
		item->setZValue(Highlight);
		m_highlights.push_back(item);
	};
	for (const QPoint &square : m_position.lastMove)
		mark(square, Theme::previousMove, 142);
	if (m_selected)
		mark(*m_selected, Theme::selectedSquare, 195);
	if (m_position.checkedKing)
		mark(*m_position.checkedKing, c.error, 225);

	QColor targetInk = Theme::darkSquare.darker(235);
	targetInk.setAlpha(160);
	for (const QPoint &target : m_targets)
	{
		const bool occupied = m_position.board[target.y()][target.x()].has_value();
		auto *item = occupied
			? addEllipse(bounds(target, kSquareSize - 12), QPen(targetInk, 5))
			: addEllipse(bounds(target, 20), Qt::NoPen, targetInk);
		item->setZValue(Highlight);
		m_highlights.push_back(item);
	}
	if (m_interactive && m_keyboardSquare)
	{
		auto *outline = addRect(bounds(*m_keyboardSquare, kSquareSize - 7),
			QPen(Theme::darkSquare.darker(300), 4, Qt::DashLine));
		outline->setZValue(Cursor);
		m_highlights.push_back(outline);
	}
}

void ChessScene::setInteractive(bool interactive)
{
	if (m_interactive == interactive)
		return;
	m_interactive = interactive;
	resetPointer();
	setKeyboardSquare(std::nullopt);
}

void ChessScene::setKeyboardSquare(std::optional<QPoint> square)
{
	m_keyboardSquare = square;
	refreshHighlights();
}

void ChessScene::activateSquare(const QPoint &square)
{
	if (m_interactive)
		emit squareClicked(square.y(), square.x());
}

void ChessScene::resetPointer()
{
	if (m_dragged)
	{
		if (auto *item = pieceItem(*m_dragged))
		{
			item->setPos(displayedCenter(*m_dragged) - item->path().boundingRect().center());
			item->setZValue(Piece);
		}
	}
	m_dragged.reset();
	m_pressed.reset();
	m_dragAttempted = false;
}

void ChessScene::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
	if (!m_interactive || event->button() != Qt::LeftButton)
	{
		event->ignore();
		return;
	}

	resetPointer();
	setKeyboardSquare(std::nullopt);
	m_pressed = boardSquare(event->scenePos());
	event->setAccepted(m_pressed.has_value());
}

void ChessScene::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event)
{
	mousePressEvent(event);
}

void ChessScene::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
	if (!m_pressed || !(event->buttons() & Qt::LeftButton))
		return;
	if (!m_dragAttempted && (event->screenPos() - event->buttonDownScreenPos(Qt::LeftButton)).manhattanLength()
		>= QApplication::startDragDistance())
	{
		m_dragAttempted = true;
		emit dragStarted(m_pressed->y(), m_pressed->x());
		if (m_pressed && m_selected == m_pressed && pieceItem(*m_pressed))
			m_dragged = m_pressed;
	}
	if (m_dragged)
	{
		auto *item = pieceItem(*m_dragged);
		item->setZValue(Drag);
		item->setPos(event->scenePos() - item->path().boundingRect().center());
	}
}

void ChessScene::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
	if (event->button() != Qt::LeftButton || !m_pressed)
		return;
	const auto released = boardSquare(event->scenePos());
	const bool drop = m_dragged && released && m_dragged != released;
	const bool click = !m_dragAttempted && released == m_pressed;
	resetPointer();
	if (drop)
	{
		m_dropOrigin = event->scenePos();
		emit squareDropped(released->y(), released->x());
		m_dropOrigin.reset();
	}
	else if (click)
		activateSquare(*released);
}
