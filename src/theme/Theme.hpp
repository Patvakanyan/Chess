#pragma once

#include <QColor>
#include <QPushButton>

class QVariantAnimation;

namespace Theme
{
	enum class Icon
	{
		Home, Local, Computer, Settings, Sun, Moon, Plus, Flip, Arrow, Undo
	};

	struct Colors
	{
		QColor background, panel, secondary, text, muted, primary, accent, border, error;
	};

	const QColor lightSquare("#E7D8B9");
	const QColor darkSquare("#77866B");
	const QColor previousMove("#E3B85E");
	const QColor selectedSquare("#F4D485");

	const Colors &colors();
	void apply(bool dark);
	void setAnimationsEnabled(bool enabled);
	bool animationsEnabled();
	void fadeIn(QWidget *content);
}

class ActionButton : public QPushButton
{
public:
	enum class Kind { Standard, Primary, Navigation, Card };

	ActionButton(const QString &text, Theme::Icon icon, Kind kind, QWidget *parent = nullptr,
		const QString &description = {});

	void setGlyph(Theme::Icon icon);
	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

protected:
	bool event(QEvent *event) override;
	void paintEvent(QPaintEvent *event) override;

private:
	Theme::Icon m_glyph;
	Kind m_kind;
	QString m_description;
	QVariantAnimation *m_transition;
	QVariantAnimation *m_selectionTransition = nullptr;
	qreal m_progress = 0;
	qreal m_selectionProgress = 0;
};
