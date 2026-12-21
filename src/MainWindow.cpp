#include "MainWindow.hpp"

#include "board/ChessScene.hpp"
#include "board/ChessView.hpp"
#include "game/GameController.hpp"
#include "game/GamePanel.hpp"
#include "pages/SettingsPage.hpp"
#include "pages/StartPage.hpp"
#include "pages/PositionEditor.hpp"
#include "theme/Theme.hpp"

#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QResizeEvent>
#include <QSettings>
#include <QStackedWidget>
#include <QVBoxLayout>

#include <utility>

namespace
{
	class BoardColumn : public QWidget
	{
	public:
		BoardColumn(ChessView *board, PlayerCard *white, PlayerCard *black, bool blackAtBottom, QWidget *parent)
			: QWidget(parent), m_board(board), m_white(white), m_black(black)
		{
			m_layout = new QVBoxLayout(this);
			m_layout->setContentsMargins(0, 0, 0, 0);
			m_layout->setSpacing(8);
			m_layout->setSizeConstraint(QLayout::SetNoConstraint);
			m_layout->addStretch();
			m_layout->addWidget(blackAtBottom ? white : black, 0, Qt::AlignHCenter);
			m_layout->addWidget(board, 0, Qt::AlignHCenter);
			m_layout->addWidget(blackAtBottom ? black : white, 0, Qt::AlignHCenter);
			m_layout->addStretch();
		}

		void setOrientation(bool blackAtBottom)
		{
			m_layout->removeWidget(m_white);
			m_layout->removeWidget(m_black);
			m_layout->insertWidget(1, blackAtBottom ? m_white : m_black, 0, Qt::AlignHCenter);
			m_layout->insertWidget(3, blackAtBottom ? m_black : m_white, 0, Qt::AlignHCenter);
		}

		QSize minimumSizeHint() const override { return {280, 300}; }
		QSize sizeHint() const override { return {620, 650}; }

	protected:
		void resizeEvent(QResizeEvent *event) override
		{
			QWidget::resizeEvent(event);
			const int strips = m_white->sizeHint().height() + m_black->sizeHint().height();
			const int side = qMax(1, qMin(width(), height() - strips - m_layout->spacing() * 2));
			m_board->setFixedSize(side, side);
			m_white->setFixedWidth(side);
			m_black->setFixedWidth(side);
		}

	private:
		ChessView *m_board;
		PlayerCard *m_white;
		PlayerCard *m_black;
		QVBoxLayout *m_layout;
	};

	QLabel *heading(const QString &text, QWidget *parent)
	{
		auto *label = new QLabel(text, parent);
		label->setProperty("role", "pageTitle");
		return label;
	}

	QWidget *dialogBody(QDialog &dialog)
	{
		auto *layout = new QVBoxLayout(&dialog);
		layout->setContentsMargins(20, 20, 20, 20);
		auto *body = new QWidget(&dialog);
		layout->addWidget(body);
		return body;
	}
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
	setWindowTitle(tr("Chess"));
	setMinimumSize(840, 580);
	resize(1240, 820);

	QSettings settings;
	m_stockfishDepth = qBound(1, settings.value(QStringLiteral("stockfish/depth"), 10).toInt(), 20);
	m_soundEnabled = settings.value(QStringLiteral("audio/moveSounds"), true).toBool();
	m_playerColor = settings.value(QStringLiteral("game/playerColor"), QStringLiteral("white")).toString()
		== QStringLiteral("black") ? Color::Black : Color::White;
	m_darkTheme = settings.value(QStringLiteral("appearance/theme"), QStringLiteral("dark")).toString()
		!= QStringLiteral("light");
	m_animationsEnabled = settings.value(QStringLiteral("appearance/animations"), true).toBool();

	auto *shell = new QWidget(this);
	auto *layout = new QHBoxLayout(shell);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(0);
	layout->addWidget(createSidebar());
	m_stack = new QStackedWidget(shell);
	layout->addWidget(m_stack, 1);
	setCentralWidget(shell);

	m_startPage = new StartPage(m_stack);
	m_settingsPage = new SettingsPage(m_stack);
	m_stack->addWidget(m_startPage);
	m_stack->addWidget(m_settingsPage);
	connect(m_startPage, &StartPage::setupRequested, this, [this]
	{
		PositionEditor editor(m_pendingFen, this);
		if (editor.exec() == QDialog::Accepted)
		{
			m_pendingFen = editor.appliedPosition();
			m_startPage->setCustomPosition(m_pendingFen);
		}
	});
	connect(m_startPage, &StartPage::modeSelected, this, [this](GameMode mode) { selectMode(mode, true); });
	connect(m_startPage, &StartPage::resumeRequested, this, [this]
	{
		m_stack->setCurrentWidget(m_gamePage);
		updateNavigation();
	});
	connect(m_settingsPage, &SettingsPage::settingsSaved, this, &MainWindow::saveSettings);
	connect(m_settingsPage, &SettingsPage::backRequested, this, &MainWindow::closeSettings);
	connect(m_settingsPage, &SettingsPage::themeChanged, this, &MainWindow::applyTheme);
	connect(m_settingsPage, &SettingsPage::animationsChanged, this, &MainWindow::setAnimationsEnabled);

	Theme::setAnimationsEnabled(m_animationsEnabled);
	applyTheme(m_darkTheme);
	updateNavigation();
}

QWidget *MainWindow::createSidebar()
{
	auto *sidebar = new QFrame(this);
	sidebar->setObjectName(QStringLiteral("navigation"));
	sidebar->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
	auto *layout = new QVBoxLayout(sidebar);
	layout->setContentsMargins(12, 22, 12, 15);
	layout->setSpacing(5);
	auto *brand = new QHBoxLayout;
	brand->setContentsMargins(5, 0, 0, 0);
	brand->setSpacing(8);
	m_brand = new QLabel(sidebar);
	m_brand->setFixedSize(34, 34);
	m_brand->setAlignment(Qt::AlignCenter);
	brand->addWidget(m_brand);
	auto *name = new QLabel(tr("Chess"), sidebar);
	name->setProperty("role", "pageTitle");
	brand->addWidget(name);
	brand->addStretch();
	layout->addLayout(brand);
	layout->addSpacing(26);

	const auto add = [sidebar, layout](const QString &text, Theme::Icon icon)
	{
		auto *button = new ActionButton(text, icon, ActionButton::Kind::Navigation, sidebar);
		layout->addWidget(button);
		return button;
	};
	m_home = add(tr("Home"), Theme::Icon::Home);
	m_local = add(tr("Local game"), Theme::Icon::Local);
	m_computer = add(tr("Play vs Computer"), Theme::Icon::Computer);
	layout->addStretch();
	m_settings = add(tr("Settings"), Theme::Icon::Settings);
	m_theme = add(tr("Light theme"), Theme::Icon::Sun);
	m_theme->setCheckable(false);

	connect(m_home, &QPushButton::clicked, this, &MainWindow::showHome);
	connect(m_local, &QPushButton::clicked, this, [this] { selectMode(GameMode::TwoPlayers); });
	connect(m_computer, &QPushButton::clicked, this, [this] { selectMode(GameMode::VsStockfish); });
	connect(m_settings, &QPushButton::clicked, this, &MainWindow::showSettings);
	connect(m_theme, &QPushButton::clicked, this, [this] { applyTheme(!m_darkTheme); });
	return sidebar;
}

void MainWindow::selectMode(GameMode mode, bool startNew)
{
	if (!startNew && m_gamePage && m_mode == mode &&
		(m_stack->currentWidget() != m_startPage || !m_pendingFen))
	{
		m_stack->setCurrentWidget(m_gamePage);
		updateNavigation();
		return;
	}
	if (mode == GameMode::TwoPlayers)
	{
		startGame(mode, m_stockfishDepth, m_playerColor);
		return;
	}

	updateNavigation();
	QDialog dialog(this);
	dialog.setWindowTitle(tr("Play vs Computer"));
	dialog.setMinimumWidth(340);
	auto *body = dialogBody(dialog);
	auto *layout = new QVBoxLayout(body);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(14);
	layout->addWidget(heading(tr("Play vs Computer"), body));
	auto *options = new ComputerOptions(body);
	options->setOptions(m_stockfishDepth, m_playerColor);
	layout->addWidget(options);
	auto *buttons = new QHBoxLayout;
	auto *cancel = new QPushButton(tr("Cancel"), body);
	auto *play = new QPushButton(tr("Start game"), body);
	play->setProperty("primary", true);
	play->setDefault(true);
	buttons->addWidget(cancel);
	buttons->addStretch();
	buttons->addWidget(play);
	layout->addLayout(buttons);
	connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
	connect(play, &QPushButton::clicked, &dialog, &QDialog::accept);
	Theme::fadeIn(body);
	if (dialog.exec() == QDialog::Accepted)
		startGame(mode, options->depth(), options->color());
}

void MainWindow::startGame(GameMode mode, int depth, Color color)
{
	const bool vsComputer = mode == GameMode::VsStockfish;
	const bool blackAtBottom = vsComputer && color == Color::Black;
	auto *page = new QWidget(m_stack);
	auto *scene = new ChessScene(page, blackAtBottom);
	GameController *controller;
	try
	{
		controller = new GameController(scene, page, mode, depth, m_soundEnabled, color, m_pendingFen);
	}
	catch (const std::exception &e)
	{
		delete page;
		showHome();
		QMessageBox::warning(this, tr("Cannot start game"), QString::fromUtf8(e.what()));
		return;
	}

	releaseGame();
	m_gamePage = page;
	m_scene = scene;
	m_controller = controller;
	m_mode = mode;
	m_sessionDepth = depth;
	m_sessionColor = color;
	auto *layout = new QVBoxLayout(m_gamePage);
	layout->setContentsMargins(22, 18, 22, 22);
	layout->setSpacing(12);
	layout->addWidget(heading(vsComputer ? tr("Play vs Computer") : tr("Local game"), m_gamePage));

	auto *body = new QHBoxLayout;
	body->setSpacing(16);
	auto *view = new ChessView(m_scene);
	m_whiteCard = new PlayerCard(vsComputer ? (blackAtBottom ? tr("Stockfish") : tr("You")) : tr("White"), true);
	m_blackCard = new PlayerCard(vsComputer ? (blackAtBottom ? tr("You") : tr("Stockfish")) : tr("Black"), false);
	auto *board = new BoardColumn(view, m_whiteCard, m_blackCard, blackAtBottom, m_gamePage);
	body->addWidget(board, 4);
	m_gamePanel = new GamePanel(vsComputer ? depth : 0, m_gamePage);
	body->addWidget(m_gamePanel, 2);
	layout->addLayout(body, 1);

	m_pendingFen.reset();
	m_startPage->setCustomPosition(m_pendingFen);
	connect(m_controller, &GameController::presentationChanged, this, &MainWindow::updateGamePage);
	connect(m_controller, &GameController::gameEnded, this, &MainWindow::showGameResult);
	connect(m_gamePanel, &GamePanel::positionRequested, m_controller, &GameController::viewPosition);
	connect(m_gamePanel, &GamePanel::undoRequested, m_controller, &GameController::undoMove);
	connect(m_gamePanel, &GamePanel::newGameRequested, this, &MainWindow::showHome);
	connect(m_gamePanel, &GamePanel::flipRequested, board, [board, scene = m_scene]
	{
		scene->flip();
		board->setOrientation(scene->blackAtBottom());
	});
	m_stack->addWidget(m_gamePage);
	m_stack->setCurrentWidget(m_gamePage);
	updateGamePage();
	updateNavigation();
}

void MainWindow::releaseGame()
{
	if (!m_gamePage)
		return;

	// Stop pending GUI callbacks before releasing the old page.
	delete m_controller;
	m_controller = nullptr;
	m_stack->removeWidget(m_gamePage);
	m_gamePage->deleteLater();
	m_gamePage = nullptr;
	m_settingsReturnPage = nullptr;
	m_scene = nullptr;
	m_whiteCard = nullptr;
	m_blackCard = nullptr;
	m_gamePanel = nullptr;
	m_pendingResult.clear();
}

void MainWindow::showHome()
{
	m_stack->setCurrentWidget(m_startPage);
	updateNavigation();
}

void MainWindow::showSettings()
{
	if (m_stack->currentWidget() != m_settingsPage)
	{
		m_settingsReturnPage = m_stack->currentWidget();
		m_settingsPage->setSettings(m_stockfishDepth, m_soundEnabled, m_playerColor,
			m_darkTheme, m_animationsEnabled);
		m_stack->setCurrentWidget(m_settingsPage);
	}
	updateNavigation();
}

void MainWindow::closeSettings()
{
	m_stack->setCurrentWidget(m_settingsReturnPage ? m_settingsReturnPage : m_startPage);
	m_settingsReturnPage = nullptr;
	updateNavigation();
}

void MainWindow::saveSettings(int depth, bool sound, Color color)
{
	m_stockfishDepth = qBound(1, depth, 20);
	m_soundEnabled = sound;
	m_playerColor = color;

	QSettings settings;
	settings.setValue(QStringLiteral("stockfish/depth"), m_stockfishDepth);
	settings.setValue(QStringLiteral("audio/moveSounds"), m_soundEnabled);
	settings.setValue(QStringLiteral("game/playerColor"),
		m_playerColor == Color::Black ? QStringLiteral("black") : QStringLiteral("white"));
	if (m_controller)
		m_controller->setSoundEnabled(sound);

	closeSettings();
}

void MainWindow::applyTheme(bool dark)
{
	m_darkTheme = dark;
	QSettings settings;
	settings.setValue(QStringLiteral("appearance/theme"), dark ? QStringLiteral("dark") : QStringLiteral("light"));
	Theme::apply(dark);
	m_settingsPage->setDarkTheme(dark);
	m_theme->setGlyph(dark ? Theme::Icon::Sun : Theme::Icon::Moon);
	m_theme->setText(dark ? tr("Light theme") : tr("Dark theme"));
	m_brand->setPixmap(ChessScene::pieceIcon(PieceKind::Knight, dark, 64).scaled(34, 34, Qt::KeepAspectRatio, Qt::SmoothTransformation));
	if (m_scene)
		m_scene->refreshHighlights();
}

void MainWindow::setAnimationsEnabled(bool enabled)
{
	m_animationsEnabled = enabled;
	Theme::setAnimationsEnabled(enabled);
	QSettings settings;
	settings.setValue(QStringLiteral("appearance/animations"), enabled);
}

void MainWindow::updateNavigation()
{
	QWidget *current = m_stack->currentWidget();
	const bool game = m_gamePage && current == m_gamePage;
	m_startPage->setResumeAvailable(m_gamePage != nullptr);
	m_home->setChecked(current == m_startPage);
	m_local->setChecked(game && m_mode == GameMode::TwoPlayers);
	m_computer->setChecked(game && m_mode == GameMode::VsStockfish);
	m_settings->setChecked(current == m_settingsPage);
	if (game && !m_pendingResult.isEmpty())
		showGameResult(std::exchange(m_pendingResult, QString{}));
}

void MainWindow::updateGamePage()
{
	m_gamePanel->updateGame(*m_controller);
	const auto &frame = m_controller->frame(m_controller->viewedIndex());
	m_whiteCard->updatePlayer(!frame.finished && frame.turn == Color::White, frame.whiteCaptures);
	m_blackCard->updatePlayer(!frame.finished && frame.turn == Color::Black, frame.blackCaptures);
}

void MainWindow::showGameResult(const QString &result)
{
	if (m_stack->currentWidget() != m_gamePage)
	{
		m_pendingResult = result;
		return;
	}
	auto *dialog = new QDialog(m_gamePage);
	dialog->setWindowTitle(tr("Game over"));
	dialog->setAttribute(Qt::WA_DeleteOnClose);
	auto *body = dialogBody(*dialog);
	auto *layout = new QVBoxLayout(body);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(14);
	layout->addWidget(heading(tr("Game over"), body));
	auto *details = new QLabel(result, body);
	details->setWordWrap(true);
	layout->addWidget(details);

	auto *buttons = new QHBoxLayout;
	auto *home = new QPushButton(tr("Main menu"), body);
	auto *view = new QPushButton(tr("View game"), body);
	auto *again = new QPushButton(tr("Play again"), body);
	again->setProperty("primary", true);
	buttons->addWidget(home);
	buttons->addWidget(view);
	buttons->addWidget(again);
	layout->addLayout(buttons);

	connect(home, &QPushButton::clicked, this, [this, dialog]
	{
		dialog->accept();
		showHome();
	});
	connect(view, &QPushButton::clicked, this, [this, dialog]
	{
		m_controller->viewPosition(m_controller->latestIndex());
		dialog->accept();
	});
	connect(again, &QPushButton::clicked, this, [this, dialog]
	{
		dialog->accept();
		startGame(m_mode, m_sessionDepth, m_sessionColor);
	});
	Theme::fadeIn(body);
	dialog->open();
}
