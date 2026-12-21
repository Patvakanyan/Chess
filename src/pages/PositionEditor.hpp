#pragma once

#include "board/ChessScene.hpp"
#include "chess/utils/ChessUtils.hpp"

#include <QDialog>
#include <QPoint>

class ChessView;
class QComboBox;
class QCheckBox;
class QLabel;
class QPlainTextEdit;
class QSpinBox;

class PositionEditor : public QDialog
{
public:
	explicit PositionEditor(const std::optional<std::string> &pending, QWidget *parent = nullptr);
	const std::optional<std::string> &appliedPosition() const { return m_applied; }

protected:
	bool eventFilter(QObject *object, QEvent *event) override;

private:
	void loadFen(const std::string &fen);
	std::string fen() const;
	void refreshBoard();
	void refreshFen();
	void place(QPoint square, char piece);

	ChessFenUtils::Layout m_layout{};
	std::optional<std::string> m_applied;
	ChessScene *m_scene;
	ChessView *m_view;
	QComboBox *m_turn;
	std::array<QCheckBox *, 4> m_rights;
	QComboBox *m_target;
	QSpinBox *m_half, *m_full;
	QPlainTextEdit *m_preview;
	QLabel *m_error;
	QPoint m_press;
	std::optional<QPoint> m_source;
	char m_brush = 0;
};
