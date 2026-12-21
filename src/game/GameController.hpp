#pragma once

#include "board/ChessScene.hpp"
#include "GameMode.hpp"
#include "chess/Game.hpp"

#include <QObject>
#include <QString>
#include <QTimer>

#include <vector>

class QSoundEffect;

class GameController : public QObject
{
	Q_OBJECT

public:
	struct Frame
	{
		ChessScene::PositionView position;
		QVector<PieceKind> whiteCaptures;
		QVector<PieceKind> blackCaptures;
		QString notation;
		Color turn = Color::White;
		bool finished = false;
	};

	explicit GameController(ChessScene *scene, QWidget *parent, GameMode mode,
		int stockfishDepth, bool soundEnabled, Color playerColor,
		const std::optional<std::string> &fen = std::nullopt);

	int latestIndex() const { return static_cast<int>(m_frames.size()) - 1; }
	qint64 startingMoveNumber() const { return m_startingMoveNumber; }
	int viewedIndex() const { return m_viewedIndex; }
	const Frame &frame(int index) const { return m_frames.at(index); }
	QString computerMove() const;
	QString statusText() const;
	bool hasError() const { return !m_engineError.isEmpty(); }

	void viewPosition(int index);
	bool canUndo() const;
	void undoMove();
	void setSoundEnabled(bool enabled);

signals:
	void presentationChanged();
	void gameEnded(const QString &result);

private:
	void onSquareClicked(int row, int column);
	void onDragStarted(int row, int column);
	void onSquareDropped(int row, int column);
	bool canInteract() const;
	bool tryMoveSelected(const Position &destination);
	void trySelect(const Position &position);
	void clearSelection();
	void playEngineMoveIfNeeded();
	void playEngineMove();
	void playMoveSound() const;
	void recordPosition();
	QString resultText() const;

	QTimer m_engineTimer;
	bool m_engineAvailable = true;
	bool m_choosingPromotion = false;
	Game m_game;
	GameMode m_mode;
	Color m_playerColor;
	int m_stockfishDepth;
	QSoundEffect *m_moveSound = nullptr;
	ChessScene *m_scene;
	std::optional<Position> m_selected;
	std::vector<Position> m_legalMoves;
	QVector<Frame> m_frames;
	int m_viewedIndex = -1;
	qint64 m_startingMoveNumber = 1;
	QString m_engineError;
};
