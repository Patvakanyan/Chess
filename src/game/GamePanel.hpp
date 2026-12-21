#pragma once

#include "board/ChessScene.hpp"

#include <QFrame>
#include <QString>

class CaptureStrip;
class GameController;
class QLabel;
class QPushButton;
class QTableWidget;

class PlayerCard : public QFrame
{
public:
	PlayerCard(const QString &name, bool white, QWidget *parent = nullptr);

	void updatePlayer(bool active, const QVector<PieceKind> &captures);

private:
	QLabel *m_turn;
	CaptureStrip *m_captures;
};

class GamePanel : public QFrame
{
	Q_OBJECT

public:
	GamePanel(int stockfishDepth, QWidget *parent = nullptr);
	void updateGame(const GameController &game);

signals:
	void positionRequested(int index);
	void undoRequested();
	void flipRequested();
	void newGameRequested();

private:
	QLabel *m_status;
	QLabel *m_position;
	QLabel *m_empty;
	QLabel *m_computerMove = nullptr;
	QTableWidget *m_moves;
	QPushButton *m_undo;
	int m_shownMoves = 0;
};
