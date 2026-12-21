#pragma once

#include <QGraphicsScene>
#include <QHash>
#include <QPainterPath>
#include <QVector>

#include <array>
#include <optional>

class QGraphicsPathItem;
class QGraphicsSceneMouseEvent;
class QVariantAnimation;

enum class PieceKind { King, Queen, Rook, Bishop, Knight, Pawn };

struct PieceView
{
	PieceKind kind;
	bool white;
	static PieceView fromFenChar(char symbol);
};

class ChessScene : public QGraphicsScene
{
	Q_OBJECT

public:
	static constexpr int kSquareSize = 80;
	static constexpr int kBoardSize = 8;
	static constexpr int kBoardPixels = kSquareSize * kBoardSize;

	using Board = std::array<std::array<std::optional<PieceView>, kBoardSize>, kBoardSize>;

	// Board coordinates always match the engine. QPoint uses x = column, y = row.
	struct PositionView
	{
		Board board{};
		QVector<QPoint> lastMove;
		std::optional<QPoint> checkedKing;
	};

	explicit ChessScene(QObject *parent = nullptr, bool blackAtBottom = false);

	void showLayout(const std::array<std::array<char, 8>, 8> &layout);
	void showPosition(const PositionView &position, bool animate = false);
	void showSelection(std::optional<QPoint> selected, const QVector<QPoint> &targets = {});
	std::optional<QPoint> boardSquare(const QPointF &point) const;
	void flip();
	bool blackAtBottom() const { return m_blackAtBottom; }
	void setInteractive(bool interactive);
	void refreshHighlights();
	void setKeyboardSquare(std::optional<QPoint> square);
	void activateSquare(const QPoint &square);
	static QPixmap pieceIcon(PieceKind kind, bool white, int size);

signals:
	void squareClicked(int row, int column);
	void dragStarted(int row, int column);
	void squareDropped(int row, int column);

protected:
	void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
	void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) override;
	void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;
	void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;

private:
	using ItemGrid = std::array<std::array<QGraphicsPathItem *, kBoardSize>, kBoardSize>;

	void drawBoardSquares();
	void drawCoordinates();
	QPointF displayedCenter(QPoint square) const;
	QGraphicsPathItem *pieceItem(QPoint square) const;
	QGraphicsPathItem *createPieceItem(const PieceView &piece, QPoint square);
	const QPainterPath &glyphPath(PieceKind kind);
	void rebuildPieces();
	void animatePieces(const Board &previous);
	void stopAnimation();
	void resetPointer();

	bool m_blackAtBottom;
	bool m_interactive = true;
	PositionView m_position;
	ItemGrid m_items{};
	QHash<int, QPainterPath> m_glyphCache;
	QVector<QGraphicsItem *> m_coordinates;
	QVector<QGraphicsItem *> m_highlights;
	std::optional<QPoint> m_selected;
	QVector<QPoint> m_targets;
	std::optional<QPoint> m_keyboardSquare;
	std::optional<QPoint> m_pressed;
	std::optional<QPoint> m_dragged;
	std::optional<QPointF> m_dropOrigin;
	bool m_dragAttempted = false;
	QVariantAnimation *m_animation = nullptr;
};
