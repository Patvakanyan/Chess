#pragma once

#include <QGraphicsView>

class ChessScene;

class ChessView : public QGraphicsView
{
public:
	explicit ChessView(ChessScene *scene, QWidget *parent = nullptr);

protected:
	void resizeEvent(QResizeEvent *event) override;
	void showEvent(QShowEvent *event) override;
	void keyPressEvent(QKeyEvent *event) override;
	void focusInEvent(QFocusEvent *event) override;
	void focusOutEvent(QFocusEvent *event) override;

private:
	void fitScene();
	QPoint m_cursor{0, 7};
};
