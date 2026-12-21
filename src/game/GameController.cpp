#include "GameController.hpp"
#include "board/PromotionDialog.hpp"

#include "chess/Piece.hpp"
#include "chess/Square.hpp"
#include "chess/utils/ChessUtils.hpp"

#include <QSoundEffect>
#include <QUrl>

#include <algorithm>
#include <utility>

namespace
{
	PieceKind toKind(PieceType type)
	{
		switch (type)
		{
		case PieceType::KING:   return PieceKind::King;
		case PieceType::QUEEN:  return PieceKind::Queen;
		case PieceType::ROOK:   return PieceKind::Rook;
		case PieceType::BISHOP: return PieceKind::Bishop;
		case PieceType::KNIGHT: return PieceKind::Knight;
		default:                return PieceKind::Pawn;
		}
	}

	QPoint squareOf(const Position &position)
	{
		return QPoint(position.getY(), position.getX());
	}

	QString notationOf(const Move &move, const Board &board)
	{
		QString notation = QString::fromStdString(move.toString());
		if (move.getCustomMoveType() == CustomMoveType::PROMOTION)
		{
			const Position &to = move.getTo();
			const Piece *promoted = board[to.getX()][to.getY()].getPiece();
			if (promoted)
				notation += QStringLiteral("=%1").arg(QLatin1Char(pieceTypeToChar(promoted->getType())));
		}
		return notation;
	}
}

GameController::GameController(ChessScene *scene, QWidget *parent, GameMode mode,
	int stockfishDepth, bool soundEnabled, Color playerColor, const std::optional<std::string> &fen)
	: QObject(parent),
	  m_mode(mode),
	  m_playerColor(playerColor),
	  m_stockfishDepth(std::clamp(stockfishDepth, 1, 20)),
	  m_scene(scene)
{
	connect(m_scene, &ChessScene::squareClicked, this, &GameController::onSquareClicked);
	connect(m_scene, &ChessScene::dragStarted, this, &GameController::onDragStarted);
	connect(m_scene, &ChessScene::squareDropped, this, &GameController::onSquareDropped);
	m_engineTimer.setSingleShot(true);
	connect(&m_engineTimer, &QTimer::timeout, this, &GameController::playEngineMove);

	setSoundEnabled(soundEnabled);
	if (fen)
		m_game.startFromFen(*fen);
	else
		m_game.startGame(false);
	m_startingMoveNumber = m_game.fullMoveNumber();
	if (m_mode == GameMode::VsStockfish)
	{
		try
		{
			m_game.getStockfishEngine().startEngine();
		}
		catch (const std::exception &)
		{
			if (fen)
				throw std::runtime_error("Stockfish could not start.");
			m_engineAvailable = false;
			m_engineError = tr("Stockfish could not start.");
		}
	}
	recordPosition();
	playEngineMoveIfNeeded();
}

void GameController::onSquareClicked(int row, int column)
{
	if (!canInteract())
		return;

	const Position clicked(row, column);
	if (m_selected && tryMoveSelected(clicked))
		return;
	trySelect(clicked);
}

void GameController::onDragStarted(int row, int column)
{
	if (canInteract())
		trySelect(Position(row, column));
}

void GameController::onSquareDropped(int row, int column)
{
	if (canInteract() && m_selected)
		tryMoveSelected(Position(row, column));
}

bool GameController::canInteract() const
{
	return m_viewedIndex == latestIndex() && !m_choosingPromotion &&
		(m_mode != GameMode::VsStockfish || m_game.getCurrentTurn() == m_playerColor) &&
		!m_game.isGameOver() && !m_engineTimer.isActive();
}

bool GameController::tryMoveSelected(const Position &destination)
{
	const Position from = *m_selected;
	if (std::find(m_legalMoves.begin(), m_legalMoves.end(), destination) == m_legalMoves.end())
		return false;

	PieceType promotionType = PieceType::NONE;
	if (m_game.isPromotionMove(from, destination))
	{
		m_choosingPromotion = true;
		PromotionDialog dialog(m_game.getCurrentTurn() == Color::White, static_cast<QWidget *>(parent()));
		const int result = dialog.exec();
		m_choosingPromotion = false;
		if (result != QDialog::Accepted)
			return true;
		promotionType = dialog.selectedPiece();
	}

	try
	{
		m_game.makeMove(from, destination, promotionType);
	}
	catch (const InvalidMoveException &)
	{
		return false;
	}

	playMoveSound();
	recordPosition();
	playEngineMoveIfNeeded();
	return true;
}

void GameController::playEngineMoveIfNeeded()
{
	if (m_mode != GameMode::VsStockfish ||
		m_game.getCurrentTurn() == m_playerColor ||
		!m_engineAvailable ||
		m_engineTimer.isActive() ||
		m_game.isGameOver())
	{
		return;
	}

	m_engineTimer.start(500);
}

void GameController::playEngineMove()
{
	try
	{
		StockfishEngine &engine = m_game.getStockfishEngine();
		const Move move = engine.getBestMove(m_game.getFEN(), m_stockfishDepth);
		m_game.makeMove(move.getFrom(), move.getTo(), move.getPromotionType());
		playMoveSound();
		recordPosition();
	}
	catch (const std::exception &)
	{
		m_engineError = tr("Stockfish could not complete its move.");
		emit presentationChanged();
	}
}

void GameController::setSoundEnabled(bool enabled)
{
	if (enabled && !m_moveSound)
	{
		m_moveSound = new QSoundEffect(this);
		m_moveSound->setSource(QUrl(QStringLiteral("qrc:/sound/castle.wav")));
	}
	else if (!enabled)
	{
		delete m_moveSound;
		m_moveSound = nullptr;
	}
}

void GameController::playMoveSound() const
{
	if (m_moveSound)
		m_moveSound->play();
}

void GameController::trySelect(const Position &position)
{
	const Square &square = m_game.getBoard()[position.getX()][position.getY()];
	if (square.isEmpty() || square.getPiece()->getColor() != m_game.getCurrentTurn())
	{
		clearSelection();
		return;
	}

	m_legalMoves = m_game.legalMovesFrom(position);
	m_selected = position;
	QVector<QPoint> targets;
	for (const Position &to : m_legalMoves)
		targets.push_back(squareOf(to));
	m_scene->showSelection(squareOf(position), targets);
}

void GameController::clearSelection()
{
	m_selected.reset();
	m_legalMoves.clear();
	m_scene->showSelection(std::nullopt);
}

void GameController::viewPosition(int index)
{
	if (index < 0 || index > latestIndex() || index == m_viewedIndex)
		return;

	m_viewedIndex = index;
	clearSelection();
	m_scene->setInteractive(index == latestIndex() && !m_game.isGameOver());
	m_scene->showPosition(frame(index).position);
	emit presentationChanged();
}

bool GameController::canUndo() const
{
	const int firstPlayerPosition = m_mode == GameMode::VsStockfish && frame(0).turn != m_playerColor ? 1 : 0;
	return !m_choosingPromotion && m_viewedIndex == latestIndex() && latestIndex() > firstPlayerPosition;
}

void GameController::undoMove()
{
	if (!canUndo())
		return;

	m_engineTimer.stop();
	do
	{
		m_game.undoMove();
		m_frames.removeLast();
	} while (m_mode == GameMode::VsStockfish && m_game.getCurrentTurn() != m_playerColor);

	if (m_engineAvailable)
		m_engineError.clear();
	viewPosition(latestIndex());
}

QString GameController::computerMove() const
{
	if (m_mode != GameMode::VsStockfish || latestIndex() == 0)
		return {};
	const int index = m_game.getCurrentTurn() == m_playerColor ? latestIndex() : latestIndex() - 1;
	return frame(index).notation;
}

void GameController::recordPosition()
{
	const bool followLive = m_viewedIndex == latestIndex();
	Frame next;
	next.turn = m_game.getCurrentTurn();
	next.finished = m_game.isGameOver();
	if (!m_frames.isEmpty())
	{
		next.whiteCaptures = m_frames.last().whiteCaptures;
		next.blackCaptures = m_frames.last().blackCaptures;
	}
	const bool checked = ChessAttackUtils::isInCheck(m_game.getBoard(), next.turn);
	for (int row = 0; row < ChessScene::kBoardSize; ++row)
	{
		for (int column = 0; column < ChessScene::kBoardSize; ++column)
		{
			const Piece *piece = m_game.getBoard()[row][column].getPiece();
			if (!piece)
				continue;
			next.position.board[row][column] = PieceView{toKind(piece->getType()), piece->getColor() == Color::White};
			if (checked && piece->getColor() == next.turn && piece->getType() == PieceType::KING)
				next.position.checkedKing = QPoint(column, row);
		}
	}

	if (const Move *move = m_game.getLastMove())
	{
		next.notation = notationOf(*move, m_game.getBoard());
		next.position.lastMove = {squareOf(move->getFrom()), squareOf(move->getTo())};
		if (move->getCapturedPieceType() != PieceType::NONE)
		{
			auto &captures = next.turn == Color::Black ? next.whiteCaptures : next.blackCaptures;
			captures.push_back(toKind(move->getCapturedPieceType()));
		}
	}

	m_frames.push_back(std::move(next));
	if (followLive)
	{
		m_viewedIndex = latestIndex();
		clearSelection();
		m_scene->setInteractive(!m_game.isGameOver());
		m_scene->showPosition(m_frames.last().position, m_viewedIndex > 0);
	}

	emit presentationChanged();
	if (m_game.isGameOver())
		emit gameEnded(resultText());
}

QString GameController::resultText() const
{
	switch (m_game.getResult())
	{
	case ChessGameResult::Checkmate:
		return m_game.getCurrentTurn() == Color::White
			? tr("Black wins by checkmate.") : tr("White wins by checkmate.");
	case ChessGameResult::Stalemate:
		return tr("Draw by stalemate.");
	case ChessGameResult::Draw:
		return tr("Draw by the 50-move rule.");
	default:
		return {};
	}
}

QString GameController::statusText() const
{
	if (!m_engineError.isEmpty())
		return m_engineError;
	if (m_game.isGameOver())
		return resultText();

	const Frame &live = m_frames.last();
	const bool computerTurn = m_mode == GameMode::VsStockfish && live.turn != m_playerColor;
	if (computerTurn)
		return live.position.checkedKing ? tr("Stockfish to move, in check") : tr("Stockfish to move");

	const QString side = live.turn == Color::White ? tr("White") : tr("Black");
	return live.position.checkedKing ? tr("%1 to move, in check").arg(side) : tr("%1 to move").arg(side);
}
