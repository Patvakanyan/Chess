#pragma once

#include <QWidget>
#include "chess/utils/Color.hpp"

class QCheckBox;
class QComboBox;
class QSpinBox;

class ComputerOptions : public QWidget
{
public:
	ComputerOptions(QWidget *parent = nullptr);
	void setOptions(int depth, Color color);
	int depth() const;
	Color color() const;

private:
	QSpinBox *m_depth;
	QComboBox *m_color;
};

class SettingsPage : public QWidget
{
	Q_OBJECT

public:
	explicit SettingsPage(QWidget *parent = nullptr);
	void setSettings(int depth, bool sound, Color color, bool dark, bool animations);
	void setDarkTheme(bool dark);

signals:
	void settingsSaved(int depth, bool sound, Color color);
	void backRequested();
	void themeChanged(bool dark);
	void animationsChanged(bool enabled);

private:
	ComputerOptions *m_computer;
	QComboBox *m_theme;
	QCheckBox *m_animations;
	QCheckBox *m_sound;
};
