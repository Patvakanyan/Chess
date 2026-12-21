#include "StartPage.hpp"
#include "board/ChessScene.hpp"
#include "board/ChessView.hpp"
#include "theme/Theme.hpp"
#include "chess/utils/ChessUtils.hpp"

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
	m_resume = new QPushButton(tr("Continue game"), this);
	m_resume->setProperty("primary", true);
	m_resume->hide();
	connect(m_resume, &QPushButton::clicked, this, &StartPage::resumeRequested);
	selection->addWidget(m_resume);
	selection->addWidget(local);
	selection->addWidget(stockfish);
	m_setup = new QPushButton(tr("Setup Board"), this);
	selection->addWidget(m_setup);
	connect(m_setup, &QPushButton::clicked, this, &StartPage::setupRequested);
	selection->addStretch();

	auto *preview = new QFrame(this);
	preview->setProperty("panel", true);
	auto *previewLayout = new QVBoxLayout(preview);
	previewLayout->setContentsMargins(12, 12, 12, 12);
	m_previewScene = new ChessScene(preview);
	m_previewScene->setInteractive(false);
	auto *view = new ChessView(m_previewScene, preview);
	view->setFocusPolicy(Qt::NoFocus);
	view->setAttribute(Qt::WA_TransparentForMouseEvents);
	view->setAccessibleName(tr("Starting position"));
	view->setAccessibleDescription({});
	view->setToolTip({});
	view->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	previewLayout->addWidget(view, 1);
	m_turn = new QLabel(preview);
	m_turn->setAlignment(Qt::AlignCenter);
	previewLayout->addWidget(m_turn);
	setCustomPosition(std::nullopt);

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

void StartPage::setCustomPosition(const std::optional<std::string> &fen)
{
	GameState state;
	m_previewScene->showLayout(ChessFenUtils::parse(fen.value_or(ChessFenUtils::startingFen), state));
	m_turn->setText(state.turn == Color::White ? tr("White to move") : tr("Black to move"));
	m_setup->setText(fen ? tr("Setup Board · Custom position") : tr("Setup Board"));
}

void StartPage::setResumeAvailable(bool available)
{
	m_resume->setVisible(available);
}
