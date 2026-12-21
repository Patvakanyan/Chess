#pragma once

#include "game/GameMode.hpp"
#include "chess/utils/Color.hpp"

#include <QMainWindow>
#include <optional>
#include <string>

class ActionButton;
class ChessScene;
class GameController;
class GamePanel;
class PlayerCard;
class QLabel;
class QWidget;
class QStackedWidget;
class StartPage;
class SettingsPage;

class MainWindow : public QMainWindow
{
	Q_OBJECT

public:
	explicit MainWindow(QWidget *parent = nullptr);

private:
	QWidget *createSidebar();
	std::optional<std::string> m_pendingFen;
	void selectMode(GameMode mode, bool startNew = false);
	void startGame(GameMode mode, int depth, Color color);
	void releaseGame();
	void showHome();
	void showSettings();
	void closeSettings();
	void saveSettings(int depth, bool sound, Color color);
	void applyTheme(bool dark);
	void setAnimationsEnabled(bool enabled);
	void updateNavigation();
	void updateGamePage();
	void showGameResult(const QString &result);

	QStackedWidget *m_stack = nullptr;
	StartPage *m_startPage = nullptr;
	SettingsPage *m_settingsPage = nullptr;
	QWidget *m_settingsReturnPage = nullptr;
	QWidget *m_gamePage = nullptr;
	ActionButton *m_home = nullptr;
	ActionButton *m_local = nullptr;
	ActionButton *m_computer = nullptr;
	ActionButton *m_settings = nullptr;
	ActionButton *m_theme = nullptr;
	QLabel *m_brand = nullptr;

	int m_stockfishDepth = 10;
	bool m_soundEnabled = true;
	Color m_playerColor = Color::White;
	bool m_darkTheme = true;
	bool m_animationsEnabled = true;

	GameMode m_mode = GameMode::TwoPlayers;
	int m_sessionDepth = 10;
	Color m_sessionColor = Color::White;
	ChessScene *m_scene = nullptr;
	GameController *m_controller = nullptr;
	GamePanel *m_gamePanel = nullptr;
	PlayerCard *m_whiteCard = nullptr;
	PlayerCard *m_blackCard = nullptr;
	QString m_pendingResult;
};
