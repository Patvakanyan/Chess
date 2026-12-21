#include "GamePanel.hpp"
#include "GameController.hpp"
#include "theme/Theme.hpp"

#include <QHeaderView>
#include <QLabel>
#include <QPainter>
#include <QPixmapCache>
#include <QSignalBlocker>
#include <QStyle>
#include <QTableWidget>
#include <QVBoxLayout>

#include <array>

namespace
{
	QLabel *label(const QString &text, const char *role, QWidget *parent)
	{
		auto *widget = new QLabel(text, parent);
		widget->setProperty("role", role);
		return widget;
	}

	QFrame *rule(QWidget *parent)
	{
		auto *frame = new QFrame(parent);
		frame->setProperty("rule", true);
		return frame;
	}

	QPixmap piecePixmap(PieceKind kind, bool white)
	{
		const QString key = QStringLiteral("chess-piece-%1-%2").arg(static_cast<int>(kind)).arg(white);
		QPixmap image;
		if (!QPixmapCache::find(key, &image))
		{
			image = ChessScene::pieceIcon(kind, white, 64);
			QPixmapCache::insert(key, image);
		}
		return image;
	}
}

class CaptureStrip : public QWidget
{
public:
	CaptureStrip(bool white, QWidget *parent) : QWidget(parent), m_white(white)
	{
		setAccessibleName(tr("Captured pieces"));
		setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
	}

	void setCaptures(const QVector<PieceKind> &pieces)
	{
		m_counts.fill(0);
		for (PieceKind piece : pieces)
			++m_counts[static_cast<int>(piece)];
		static const QStringList names{tr("King"), tr("Queen"), tr("Rook"), tr("Bishop"), tr("Knight"), tr("Pawn")};
		QStringList description;
		for (int i = 0; i < static_cast<int>(m_counts.size()); ++i)
		{
			if (m_counts[i])
				description << tr("%1 ×%2").arg(names.at(i)).arg(m_counts[i]);
		}
		setToolTip(description.join(QStringLiteral(", ")));
		setAccessibleDescription(toolTip());
		setVisible(!pieces.isEmpty());
		updateGeometry();
		update();
	}

	QSize sizeHint() const override
	{
		int width = 0;
		for (int count : m_counts)
		{
			if (count > 0)
				width += 23;
			if (count > 1)
				width += fontMetrics().horizontalAdvance(QString::number(count));
		}
		return QSize(width, 24);
	}

protected:
	void paintEvent(QPaintEvent *) override
	{
		QPainter painter(this);
		painter.setRenderHint(QPainter::SmoothPixmapTransform);
		painter.setPen(Theme::colors().muted);
		int x = 0;
		for (int i = 0; i < static_cast<int>(m_counts.size()); ++i)
		{
			if (!m_counts[i])
				continue;
			painter.drawPixmap(QRect(x, 2, 20, 20), piecePixmap(static_cast<PieceKind>(i), m_white));
			x += 20;
			if (m_counts[i] > 1)
			{
				const QString count = QString::number(m_counts[i]);
				const int width = fontMetrics().horizontalAdvance(count);
				painter.drawText(QRect(x, 0, width, height()), Qt::AlignVCenter, count);
				x += width;
			}
			x += 3;
		}
	}

private:
	bool m_white;
	std::array<int, 6> m_counts{};
};

PlayerCard::PlayerCard(const QString &name, bool white, QWidget *parent)
	: QFrame(parent)
{
	setProperty("panel", true);
	setProperty("turn", false);
	auto *layout = new QHBoxLayout(this);
	layout->setContentsMargins(10, 7, 11, 7);
	layout->setSpacing(9);
	auto *piece = new QLabel(this);
	piece->setFixedSize(34, 34);
	piece->setPixmap(piecePixmap(PieceKind::King, white));
	piece->setScaledContents(true);
	layout->addWidget(piece);

	auto *identity = new QVBoxLayout;
	identity->setSpacing(2);
	const QString color = white ? tr("White") : tr("Black");
	identity->addWidget(label(name, "heading", this));
	if (name != color)
		identity->addWidget(label(color, "muted", this));
	layout->addLayout(identity);
	layout->addStretch();
	m_captures = new CaptureStrip(!white, this);
	m_captures->hide();
	layout->addWidget(m_captures);
	m_turn = label(tr("To move"), "accent", this);
	layout->addWidget(m_turn);
}

void PlayerCard::updatePlayer(bool active, const QVector<PieceKind> &captures)
{
	if (property("turn").toBool() != active)
	{
		setProperty("turn", active);
		style()->unpolish(this);
		style()->polish(this);
	}
	m_turn->setVisible(active);
	m_captures->setCaptures(captures);
}

GamePanel::GamePanel(int stockfishDepth, QWidget *parent) : QFrame(parent)
{
	setProperty("panel", true);
	setMinimumWidth(224);
	setMaximumWidth(324);
	setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(15, 15, 15, 15);
	layout->setSpacing(10);

	layout->addWidget(label(tr("Game status"), "heading", this));
	m_status = label({}, "accent", this);
	m_status->setWordWrap(true);
	layout->addWidget(m_status);
	layout->addWidget(rule(this));

	auto *heading = new QHBoxLayout;
	heading->addWidget(label(tr("Moves"), "heading", this));
	heading->addStretch();
	m_position = label(tr("Live"), "accent", this);
	heading->addWidget(m_position);
	layout->addLayout(heading);

	m_moves = new QTableWidget(0, 3, this);
	m_moves->setAccessibleName(tr("Move history"));
	m_moves->setHorizontalHeaderLabels({tr("#"), tr("White"), tr("Black")});
	m_moves->verticalHeader()->hide();
	m_moves->verticalHeader()->setDefaultSectionSize(30);
	m_moves->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
	m_moves->horizontalHeader()->resizeSection(0, 32);
	m_moves->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
	m_moves->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
	m_moves->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	m_moves->setEditTriggers(QAbstractItemView::NoEditTriggers);
	m_moves->setSelectionMode(QAbstractItemView::SingleSelection);
	m_moves->setShowGrid(false);
	m_moves->setMinimumHeight(84);
	m_moves->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);

	auto *emptyLayout = new QVBoxLayout(m_moves->viewport());
	m_empty = label(tr("Moves will appear here."), "muted", m_moves->viewport());
	m_empty->setAlignment(Qt::AlignCenter);
	m_empty->setWordWrap(true);
	m_empty->setAttribute(Qt::WA_TransparentForMouseEvents);
	emptyLayout->addWidget(m_empty);
	layout->addWidget(m_moves, 1);

	if (stockfishDepth > 0)
	{
		layout->addWidget(rule(this));
		auto *engineHeading = new QHBoxLayout;
		engineHeading->addWidget(label(tr("Stockfish"), "heading", this));
		engineHeading->addStretch();
		engineHeading->addWidget(label(tr("Depth setting %1").arg(stockfishDepth), "muted", this));
		layout->addLayout(engineHeading);
		m_computerMove = label({}, "muted", this);
		m_computerMove->setWordWrap(true);
		m_computerMove->hide();
		layout->addWidget(m_computerMove);
	}

	layout->addWidget(rule(this));
	m_undo = new ActionButton(tr("Undo move"), Theme::Icon::Undo, ActionButton::Kind::Standard, this);
	m_undo->setToolTip(stockfishDepth > 0 ? tr("Take back your last move and any computer reply") : tr("Take back the last move"));
	layout->addWidget(m_undo);
	auto *flip = new ActionButton(tr("Flip board"), Theme::Icon::Flip, ActionButton::Kind::Standard, this);
	auto *newGame = new ActionButton(tr("New game"), Theme::Icon::Plus, ActionButton::Kind::Primary, this);
	layout->addWidget(flip);
	layout->addWidget(newGame);

	connect(m_moves, &QTableWidget::currentCellChanged, this,
		[this](int row, int column)
		{
			const auto *item = m_moves->item(row, column);
			const int ply = item ? item->data(Qt::UserRole).toInt() : 0;
			if (ply > 0 && ply <= m_shownMoves)
				emit positionRequested(ply);
		});
	connect(flip, &QPushButton::clicked, this, &GamePanel::flipRequested);
	connect(m_undo, &QPushButton::clicked, this, &GamePanel::undoRequested);
	connect(newGame, &QPushButton::clicked, this, &GamePanel::newGameRequested);
}

void GamePanel::updateGame(const GameController &game)
{
	const QSignalBlocker block(m_moves);
	const int live = game.latestIndex();
	const int viewed = game.viewedIndex();
	const int offset = game.frame(0).turn == Color::Black ? 1 : 0;
	m_undo->setEnabled(game.canUndo());
	if (live < m_shownMoves)
	{
		m_moves->setRowCount(0);
		m_shownMoves = 0;
	}
	while (m_shownMoves < live)
	{
		const int ply = ++m_shownMoves;
		const int row = (ply - 1 + offset) / 2;
		const int column = (ply - 1 + offset) % 2 + 1;
		if (row >= m_moves->rowCount())
		{
			m_moves->insertRow(row);
			auto *number = new QTableWidgetItem(QString::number(game.startingMoveNumber() + row));
			number->setFlags(Qt::ItemIsEnabled);
			number->setTextAlignment(Qt::AlignCenter);
			m_moves->setItem(row, 0, number);
			auto *empty = new QTableWidgetItem;
			empty->setFlags(Qt::NoItemFlags);
			m_moves->setItem(row, column == 1 ? 2 : 1, empty);
		}
		auto *notation = new QTableWidgetItem(game.frame(ply).notation);
		notation->setData(Qt::UserRole, ply);
		notation->setTextAlignment(Qt::AlignCenter);
		m_moves->setItem(row, column, notation);
	}
	m_empty->setVisible(live == 0);
	if (viewed > 0)
	{
		auto *item = m_moves->item((viewed - 1 + offset) / 2, (viewed - 1 + offset) % 2 + 1);
		m_moves->setCurrentItem(item, QItemSelectionModel::ClearAndSelect);
		m_moves->scrollToItem(item);
	}
	else
	{
		m_moves->setCurrentItem(nullptr);
		m_moves->clearSelection();
		m_moves->scrollToTop();
	}

	m_status->setText(game.statusText());
	const QString role = game.hasError() ? QStringLiteral("alert") : QStringLiteral("accent");
	if (m_status->property("role").toString() != role)
	{
		m_status->setProperty("role", role);
		m_status->style()->unpolish(m_status);
		m_status->style()->polish(m_status);
	}

	m_position->setText(viewed == live ? tr("Live position")
		: viewed == 0 ? tr("Starting position") : tr("Reviewing move %1").arg(game.startingMoveNumber() + (viewed - 1 + offset) / 2));
	if (m_computerMove)
	{
		const QString move = game.computerMove();
		m_computerMove->setText(tr("Last engine move: %1").arg(move));
		m_computerMove->setVisible(!move.isEmpty());
	}
}
