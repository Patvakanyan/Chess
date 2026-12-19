#include "StartPage.hpp"
#include "board/ChessScene.hpp"
#include "board/ChessView.hpp"
#include "theme/Theme.hpp"

#include <QFrame>
#include <QLabel>
#include <QResizeEvent>
#include <QVBoxLayout>

namespace
{
	class BoardPreview : public QWidget
	{
	public:
		BoardPreview(QWidget *frame, QWidget *parent) : QWidget(parent), m_frame(frame)
		{
			auto *layout = new QVBoxLayout(this);
			layout->setContentsMargins(0, 0, 0, 0);
			layout->setSizeConstraint(QLayout::SetNoConstraint);
			layout->addWidget(frame, 0, Qt::AlignCenter);
		}

		QSize minimumSizeHint() const override { return {180, 180}; }
		QSize sizeHint() const override { return {480, 480}; }

	protected:
		void resizeEvent(QResizeEvent *event) override
		{
			QWidget::resizeEvent(event);
			const int side = qMin(width(), height());
			m_frame->setFixedSize(side, side);
		}

	private:
		QWidget *m_frame;
	};
}

StartPage::StartPage(QWidget *parent) : QWidget(parent)
{
	auto *title = new QLabel(tr("New game"), this);
	title->setProperty("role", "hero");
	auto *hint = new QLabel(tr("Choose how you’d like to play."), this);
	hint->setProperty("role", "muted");
	hint->setWordWrap(true);

	auto *local = new ActionButton(tr("Local game"), Theme::Icon::Local, ActionButton::Kind::Card,
		this, tr("Play a friend on the same board."));
	auto *stockfish = new ActionButton(tr("Play vs Computer"), Theme::Icon::Computer, ActionButton::Kind::Card,
		this, tr("Choose your side and challenge Stockfish."));
	connect(local, &QPushButton::clicked, this, [this] { emit modeSelected(GameMode::TwoPlayers); });
	connect(stockfish, &QPushButton::clicked, this, [this] { emit modeSelected(GameMode::VsStockfish); });

	auto *selection = new QVBoxLayout;
	selection->setSpacing(12);
	selection->addStretch();
	selection->addWidget(title);
	selection->addWidget(hint);
	selection->addSpacing(14);
	selection->addWidget(local);
	selection->addWidget(stockfish);
	selection->addStretch();

	auto *preview = new QFrame(this);
	preview->setProperty("panel", true);
	auto *previewLayout = new QVBoxLayout(preview);
	previewLayout->setContentsMargins(12, 12, 12, 12);
	auto *scene = new ChessScene(preview);
	ChessScene::PositionView artwork;
	using Kind = PieceKind;
	artwork.board[0][6] = PieceView{Kind::King, false};
	artwork.board[0][5] = PieceView{Kind::Rook, false};
	artwork.board[1][5] = PieceView{Kind::Pawn, false};
	artwork.board[1][7] = PieceView{Kind::Pawn, false};
	artwork.board[2][6] = PieceView{Kind::Pawn, false};
	artwork.board[3][3] = PieceView{Kind::Bishop, false};
	artwork.board[4][4] = PieceView{Kind::Knight, true};
	artwork.board[5][2] = PieceView{Kind::Queen, true};
	artwork.board[6][1] = PieceView{Kind::Pawn, true};
	artwork.board[6][5] = PieceView{Kind::Pawn, true};
	artwork.board[6][7] = PieceView{Kind::Pawn, true};
	artwork.board[7][6] = PieceView{Kind::King, true};
	scene->showPosition(artwork);
	scene->setInteractive(false);
	auto *view = new ChessView(scene, preview);
	view->setFocusPolicy(Qt::NoFocus);
	view->setAttribute(Qt::WA_TransparentForMouseEvents);
	view->setAccessibleName(tr("Sample chess position"));
	view->setAccessibleDescription({});
	view->setToolTip({});
	view->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	previewLayout->addWidget(view);

	auto *body = new QHBoxLayout;
	body->setSpacing(32);
	body->addLayout(selection, 5);
	body->addWidget(new BoardPreview(preview, this), 6);
	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(32, 26, 32, 26);
	layout->addStretch(1);
	layout->addLayout(body, 7);
	layout->addStretch(1);
}
