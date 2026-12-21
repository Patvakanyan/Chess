#pragma once

#include <QWidget>
#include <optional>
#include <string>

#include "game/GameMode.hpp"

class QPushButton;
class QLabel;
class ChessScene;

class StartPage : public QWidget
{
	Q_OBJECT

public:
	explicit StartPage(QWidget *parent = nullptr);

	void setCustomPosition(const std::optional<std::string> &fen);
	void setResumeAvailable(bool available);

signals:
	void setupRequested();
	void resumeRequested();
	void modeSelected(GameMode mode);

private:
	QPushButton *m_setup;
	QPushButton *m_resume;
	ChessScene *m_previewScene;
	QLabel *m_turn;
};
