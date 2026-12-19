#pragma once

#include <QWidget>

#include "game/GameMode.hpp"

class StartPage : public QWidget
{
	Q_OBJECT

public:
	explicit StartPage(QWidget *parent = nullptr);

signals:
	void modeSelected(GameMode mode);
};
