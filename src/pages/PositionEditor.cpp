#include "PositionEditor.hpp"
#include "board/ChessView.hpp"
#include "chess/utils/ChessUtils.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDrag>
#include <QDropEvent>
#include <QFormLayout>
#include <QGroupBox>
#include <QInputDialog>
#include <QLabel>
#include <QMimeData>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QToolButton>
#include <cctype>
#include <limits>

namespace
{
	constexpr char symbols[] = "KQRBNP";
	constexpr char pieceMime[] = "application/x-chess-setup-piece";

}

PositionEditor::PositionEditor(const std::optional<std::string> &pending, QWidget *parent)
	: QDialog(parent)
{
	setWindowTitle(tr("Setup Board"));
	resize(1000, 600);
	auto *outer = new QVBoxLayout(this);
	auto *columns = new QHBoxLayout;
	outer->addLayout(columns, 1);
	auto *palette = new QGroupBox(tr("Pieces"), this);
	auto *pieces = new QGridLayout(palette);
	const QStringList names{tr("king"), tr("queen"), tr("rook"), tr("bishop"), tr("knight"), tr("pawn")};
	for (int side = 0; side < 2; ++side)
	{
		pieces->addWidget(new QLabel(side ? tr("Black") : tr("White")), 0, side);
		for (int row = 0; row < 6; ++row)
		{
			const char c = side ? std::tolower(symbols[row]) : symbols[row];
			auto *piece = new QToolButton(palette);
			piece->setProperty("piece", QString(QChar::fromLatin1(c)));
			piece->setCheckable(true);
			piece->setAutoExclusive(true);
			piece->setIcon(ChessScene::pieceIcon(PieceView::fromFenChar(c).kind, !side, 56));
			piece->setIconSize(QSize(34, 34));
			piece->setAccessibleName((side ? tr("Black %1") : tr("White %1")).arg(names[row]));
			piece->setToolTip(piece->accessibleName());
			piece->installEventFilter(this);
			connect(piece, &QToolButton::clicked, this, [this, c] { m_brush = c; });
			pieces->addWidget(piece, row + 1, side);
		}
	}
	auto *hint = new QLabel(tr("Drag to place or move. Right-click to remove."), palette);
	hint->setWordWrap(true);
	hint->setMaximumWidth(142);
	hint->setProperty("role", "muted");
	pieces->addWidget(hint, 7, 0, 1, 2);
	columns->addWidget(palette, 0, Qt::AlignTop);
	m_scene = new ChessScene(this);
	m_view = new ChessView(m_scene, this);
	m_view->setMinimumSize(220, 220);
	m_view->setToolTip(tr("Drag pieces onto or across the board. Right-click to remove a piece."));
	m_view->setAcceptDrops(true);
	m_view->viewport()->setAcceptDrops(true);
	m_view->viewport()->installEventFilter(this);
	columns->addWidget(m_view, 1);
	connect(m_scene, &ChessScene::squareClicked, this, [this](int row, int col)
	{
		if (m_brush)
			place({col, row}, m_brush);
	});
	connect(m_scene, &ChessScene::dragStarted, this, [this](int row, int col)
	{
		m_source = QPoint(col, row);
		m_scene->showSelection(m_source);
	});
	connect(m_scene, &ChessScene::squareDropped, this, [this](int row, int col)
	{
		if (!m_source)
			return;
		char &source = m_layout[m_source->y()][m_source->x()];
		const char c = source;
		source = 0;
		place({col, row}, c);
	});

	auto *panel = new QWidget(this);
	panel->setMaximumWidth(330);
	auto *controls = new QVBoxLayout(panel);
	auto *fields = new QFormLayout;
	controls->addLayout(fields);
	m_turn = new QComboBox;
	m_turn->addItems({tr("White"), tr("Black")});
	fields->addRow(tr("Side to move"), m_turn);
	const QStringList rights{tr("White kingside"), tr("White queenside"), tr("Black kingside"), tr("Black queenside")};
	auto *castling = new QGroupBox(tr("Castling rights"));
	auto *checks = new QGridLayout(castling);
	for (int i = 0; i < 4; ++i)
	{
		m_rights[i] = new QCheckBox(rights[i]);
		checks->addWidget(m_rights[i], i / 2, i % 2);
	}
	fields->addRow(castling);
	m_target = new QComboBox;
	m_target->addItem(tr("None"));
	for (char rank : {'3', '6'})
		for (char file = 'a'; file <= 'h'; ++file)
			m_target->addItem(QString(QChar::fromLatin1(file)) + QChar::fromLatin1(rank));
	fields->addRow(tr("En passant target"), m_target);
	m_half = new QSpinBox;
	m_half->setRange(0, std::numeric_limits<int>::max());
	m_full = new QSpinBox;
	m_full->setRange(1, std::numeric_limits<int>::max());
	fields->addRow(tr("Halfmove clock"), m_half);
	fields->addRow(tr("Fullmove number"), m_full);
	controls->addWidget(new QLabel(tr("FEN")));
	m_preview = new QPlainTextEdit;
	m_preview->setReadOnly(true);
	m_preview->setAccessibleName(tr("Generated FEN"));
	m_preview->setMaximumHeight(80);
	controls->addWidget(m_preview);
	auto *actions = new QGridLayout;
	controls->addLayout(actions);
	auto add = [&](const QString &text, int row, int col, auto callback)
	{
		auto *button = new QPushButton(text);
		actions->addWidget(button, row, col);
		connect(button, &QPushButton::clicked, this, callback);
	};
	add(tr("Import FEN"), 0, 0, [this]
	{
		bool ok;
		const QString input = QInputDialog::getText(this, tr("Import FEN"), tr("Position FEN"), QLineEdit::Normal, {}, &ok);
		if (ok)
			loadFen(input.trimmed().toStdString());
	});
	add(tr("Copy FEN"), 0, 1, [this] { QApplication::clipboard()->setText(m_preview->toPlainText()); });
	add(tr("Clear board"), 1, 0, [this] { loadFen("8/8/8/8/8/8/8/8 w - - 0 1"); });
	add(tr("Set up starting pieces"), 1, 1, [this] { loadFen(ChessFenUtils::startingFen); });
	add(tr("Flip board"), 2, 0, [this] { m_scene->flip(); });
	m_error = new QLabel;
	m_error->setProperty("role", "alert");
	m_error->setWordWrap(true);
	controls->addWidget(m_error);
	controls->addStretch();
	columns->addWidget(panel);
	auto *buttons = new QDialogButtonBox(QDialogButtonBox::Cancel);
	auto *apply = buttons->addButton(tr("Apply Position"), QDialogButtonBox::AcceptRole);
	apply->setProperty("primary", true);
	auto *standard = buttons->addButton(tr("Discard custom setup"), QDialogButtonBox::ResetRole);
	connect(standard, &QPushButton::clicked, this, [this] { m_applied.reset(); accept(); });
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	connect(apply, &QPushButton::clicked, this, [this]
	{
		try
		{
			const auto candidate = fen();
			ChessFenUtils::validateStartingFen(candidate);
			m_applied = candidate;
			accept();
		}
		catch (const std::exception &e) { m_error->setText(QString::fromUtf8(e.what())); }
	});
	outer->addWidget(buttons);
	for (auto *box : m_rights)
		connect(box, &QCheckBox::toggled, this, &PositionEditor::refreshFen);
	for (auto *combo : {m_turn, m_target})
		connect(combo, &QComboBox::currentIndexChanged, this, &PositionEditor::refreshFen);
	for (auto *counter : {m_full, m_half})
		connect(counter, &QSpinBox::valueChanged, this, &PositionEditor::refreshFen);
	loadFen(pending.value_or(ChessFenUtils::startingFen));
}

void PositionEditor::loadFen(const std::string &text)
{
	try
	{
		GameState state;
		const auto layout = ChessFenUtils::parse(text, state);
		const QString target = state.enPassantTarget ? QString::fromStdString(state.enPassantTarget->toString()) : QString{};
		const int index = target.isEmpty() ? 0 : m_target->findText(target);
		if (index < 0)
			throw std::invalid_argument("En passant target must be on rank 3 or 6.");
		m_layout = layout;
		m_turn->setCurrentIndex(state.turn == Color::White ? 0 : 1);
		const auto &c = state.castling;
		const bool rights[]{c.whiteKingside, c.whiteQueenside, c.blackKingside, c.blackQueenside};
		for (int i = 0; i < 4; ++i)
			m_rights[i]->setChecked(rights[i]);
		m_target->setCurrentIndex(index);
		m_half->setValue(state.halfMoveClock);
		m_full->setValue(state.fullMoveNumber);
		refreshBoard();
	}
	catch (const std::exception &e) { m_error->setText(QString::fromUtf8(e.what())); }
}

std::string PositionEditor::fen() const
{
	GameState state;
	state.turn = m_turn->currentIndex() ? Color::Black : Color::White;
	state.castling = {m_rights[0]->isChecked(), m_rights[1]->isChecked(), m_rights[2]->isChecked(), m_rights[3]->isChecked()};
	if (m_target->currentIndex() > 0)
		state.enPassantTarget = Position(m_target->currentText().toStdString());
	state.halfMoveClock = m_half->value();
	state.fullMoveNumber = m_full->value();
	return ChessFenUtils::format(m_layout, state);
}

void PositionEditor::refreshFen()
{
	m_error->clear();
	m_preview->setPlainText(QString::fromStdString(fen()));
}

void PositionEditor::refreshBoard()
{
	m_source.reset();
	m_scene->showSelection(std::nullopt);
	m_scene->showLayout(m_layout);
	refreshFen();
}

void PositionEditor::place(QPoint square, char piece)
{
	m_layout[square.y()][square.x()] = piece;
	refreshBoard();
}

bool PositionEditor::eventFilter(QObject *object, QEvent *event)
{
	if (auto *button = qobject_cast<QToolButton *>(object))
	{
		if (event->type() == QEvent::MouseButtonPress)
			m_press = static_cast<QMouseEvent *>(event)->position().toPoint();
		if (event->type() == QEvent::MouseMove)
		{
			auto *mouse = static_cast<QMouseEvent *>(event);
			if ((mouse->buttons() & Qt::LeftButton) && (mouse->position().toPoint() - m_press).manhattanLength() >= QApplication::startDragDistance())
			{
				QDrag drag(button);
				auto *mime = new QMimeData;
				mime->setData(pieceMime, button->property("piece").toString().toLatin1());
				drag.setMimeData(mime);
				drag.setPixmap(button->icon().pixmap(40, 40));
				button->setDown(false);
				drag.exec(Qt::CopyAction);
				return true;
			}
		}
	}
	else if (object == m_view->viewport())
	{
		if (event->type() == QEvent::DragEnter || event->type() == QEvent::DragMove || event->type() == QEvent::Drop)
		{
			auto *drop = static_cast<QDropEvent *>(event);
			const QByteArray data = drop->mimeData()->data(pieceMime);
			const auto square = m_scene->boardSquare(m_view->mapToScene(drop->position().toPoint()));
			if (square && data.size() == 1 && QByteArray("KQRBNPkqrbnp").contains(data[0]))
			{
				drop->acceptProposedAction();
				if (event->type() == QEvent::Drop)
					place(*square, data[0]);
			}
			return true;
		}
		if (event->type() == QEvent::MouseButtonPress)
		{
			auto *mouse = static_cast<QMouseEvent *>(event);
			if (mouse->button() == Qt::RightButton)
			{
				const auto square = m_scene->boardSquare(m_view->mapToScene(mouse->position().toPoint()));
				if (square)
					place(*square, 0);
				return true;
			}
		}
	}
	return QDialog::eventFilter(object, event);
}
