#include "Theme.hpp"

#include <QApplication>
#include <QEvent>
#include <QGraphicsOpacityEffect>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QVariantAnimation>

namespace
{
	const Theme::Colors darkColors{
		QColor("#15181E"), QColor("#21262E"), QColor("#2D343E"), QColor("#F1F3F5"),
		QColor("#A0A7B1"), QColor("#637B57"), QColor("#E7C78E"), QColor("#353C46"), QColor("#C96B6B")};
	const Theme::Colors lightColors{
		QColor("#F2F3F0"), QColor("#FFFFFF"), QColor("#E5E8E2"), QColor("#252A30"),
		QColor("#69736B"), QColor("#637B57"), QColor("#546B49"), QColor("#D8DDD5"), QColor("#A54444")};
	bool darkTheme = true;
	bool animate = true;

	QColor blend(const QColor &from, const QColor &to, qreal progress)
	{
		return QColor::fromRgbF(from.redF() + (to.redF() - from.redF()) * progress,
			from.greenF() + (to.greenF() - from.greenF()) * progress,
			from.blueF() + (to.blueF() - from.blueF()) * progress);
	}

	void drawIcon(QPainter &p, Theme::Icon icon, const QRectF &rect, const QColor &color)
	{
		p.save();
		p.translate(rect.topLeft());
		p.scale(rect.width() / 24, rect.height() / 24);
		p.setPen(QPen(color, 1.65, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		p.setBrush(Qt::NoBrush);
		const auto line = [&p](qreal x1, qreal y1, qreal x2, qreal y2)
		{
			p.drawLine(QPointF(x1, y1), QPointF(x2, y2));
		};
		using Glyph = Theme::Icon;
		switch (icon)
		{
		case Glyph::Home:
			p.drawRoundedRect(QRectF(4, 4, 16, 16), 2, 2);
			line(12, 4, 12, 20);
			line(4, 12, 20, 12);
			break;
		case Glyph::Local:
			p.drawEllipse(QRectF(5, 4, 6, 6));
			p.drawArc(QRectF(2, 12, 12, 13), 0, 180 * 16);
			p.drawArc(QRectF(13, 4, 6, 6), -115 * 16, 230 * 16);
			p.drawArc(QRectF(11, 12, 11, 13), 0, 90 * 16);
			break;
		case Glyph::Computer:
			p.drawRoundedRect(QRectF(3, 4, 18, 12), 2, 2);
			line(12, 16, 12, 20);
			line(8, 20, 16, 20);
			line(9, 10, 11, 12);
			line(11, 12, 15, 8);
			break;
		case Glyph::Settings:
			line(4, 6, 9, 6); line(13, 6, 20, 6);
			line(4, 12, 14, 12); line(18, 12, 20, 12);
			line(4, 18, 7, 18); line(11, 18, 20, 18);
			p.drawEllipse(QPointF(11, 6), 2, 2);
			p.drawEllipse(QPointF(16, 12), 2, 2);
			p.drawEllipse(QPointF(9, 18), 2, 2);
			break;
		case Glyph::Sun:
			p.drawEllipse(QPointF(12, 12), 4, 4);
			for (int i = 0; i < 8; ++i)
			{
				p.translate(12, 12);
				p.rotate(45);
				p.translate(-12, -12);
				line(12, 2.5, 12, 4.5);
			}
			break;
		case Glyph::Moon:
		{
			QPainterPath moon;
			moon.moveTo(20.5, 15);
			moon.cubicTo(13.5, 17, 7, 10.5, 9, 3.5);
			moon.cubicTo(1, 6, 2.5, 21.5, 13.5, 21);
			moon.cubicTo(17, 21, 19.5, 18, 20.5, 15);
			p.drawPath(moon);
			break;
		}
		case Glyph::Plus:
			line(12, 5, 12, 19);
			line(5, 12, 19, 12);
			break;
		case Glyph::Flip:
			line(8, 19, 8, 5); line(4, 9, 8, 5); line(8, 5, 12, 9);
			line(16, 5, 16, 19); line(12, 15, 16, 19); line(16, 19, 20, 15);
			break;
		case Glyph::Arrow:
			line(5, 12, 19, 12); line(13, 6, 19, 12); line(19, 12, 13, 18);
			break;
		case Glyph::Undo:
			line(4, 9, 9, 4); line(4, 9, 9, 14);
			line(4, 9, 14, 9);
			p.drawArc(QRectF(9, 9, 10, 10), -90 * 16, 180 * 16);
			line(10, 19, 14, 19);
			break;
		}
		p.restore();
	}
}

const Theme::Colors &Theme::colors()
{
	return darkTheme ? darkColors : lightColors;
}

void Theme::apply(bool dark)
{
	darkTheme = dark;
	const Colors &c = colors();
	if (qApp->styleSheet().isEmpty())
		QApplication::setStyle(QStringLiteral("Fusion"));
	QPalette palette;
	palette.setColor(QPalette::Window, c.background);
	palette.setColor(QPalette::WindowText, c.text);
	palette.setColor(QPalette::Base, c.panel);
	palette.setColor(QPalette::AlternateBase, c.secondary);
	palette.setColor(QPalette::Text, c.text);
	palette.setColor(QPalette::Button, c.panel);
	palette.setColor(QPalette::ButtonText, c.text);
	palette.setColor(QPalette::Highlight, c.primary);
	palette.setColor(QPalette::HighlightedText, Qt::white);
	palette.setColor(QPalette::ToolTipBase, c.panel);
	palette.setColor(QPalette::ToolTipText, c.text);
	palette.setColor(QPalette::Disabled, QPalette::Text, c.muted);
	palette.setColor(QPalette::Disabled, QPalette::ButtonText, c.muted);
	qApp->setPalette(palette);

	qApp->setStyleSheet(QStringLiteral(R"(
		QWidget { color: %1; }
		QMainWindow, QDialog { background: %2; }
		QLabel[role="hero"] { font-size: 44px; font-weight: 650; }
		QLabel[role="pageTitle"] { font-size: 28px; font-weight: 650; }
		QLabel[role="heading"] { font-size: 16px; font-weight: 650; }
		QLabel[role="muted"] { color: %3; }
		QLabel[role="accent"] { color: %4; font-weight: 650; }
		QLabel[role="alert"] { color: %8; font-weight: 650; }
		QFrame[panel="true"] { background: %5; border: 1px solid %6; border-radius: 12px; }
		QFrame[turn="true"] { border-color: %4; }
		QFrame#navigation { background: %5; border-right: 1px solid %6; }
		QFrame[rule="true"] { background: %6; min-height: 1px; max-height: 1px; }
		QPushButton, QComboBox, QSpinBox {
			background: %7; border: 1px solid transparent; border-radius: 11px; padding: 8px 14px;
		}
		QComboBox, QSpinBox { padding-right: 34px; }
		QComboBox::drop-down, QSpinBox::up-button, QSpinBox::down-button {
			subcontrol-origin: padding; width: 29px; background: transparent; border: 0;
		}
		QComboBox::drop-down { subcontrol-position: top right; }
		QSpinBox::up-button { subcontrol-position: top right; border-top-right-radius: 10px; }
		QSpinBox::down-button { subcontrol-position: bottom right; border-bottom-right-radius: 10px; }
		QSpinBox::up-button:hover, QSpinBox::down-button:hover { background: %6; }
		QComboBox QAbstractItemView {
			background: %5; border: 1px solid %6; outline: 0; padding: 4px;
			selection-background-color: %9; selection-color: white;
		}
		QPushButton:hover, QComboBox:hover, QSpinBox:hover { background: %10; }
		QPushButton:pressed { background: %2; }
		QPushButton:focus, QComboBox:focus, QSpinBox:focus, QCheckBox:focus { border: 1px solid %4; }
		QCheckBox { spacing: 9px; padding: 3px; border: 1px solid transparent; border-radius: 7px; }
		QPushButton[primary="true"] { color: white; background: %11; font-weight: 650; }
		QPushButton[primary="true"]:hover { background: %12; }
		QPushButton[primary="true"]:pressed { background: %13; }
		QGraphicsView { border: 0; background: %2; }
		QTableWidget { background: %5; border: 0; selection-background-color: %9; color: %1; }
		QTableWidget:focus { border: 1px solid %4; }
		QHeaderView::section { color: %3; background: %7; border: 0; padding: 5px 2px; }
		QScrollArea { border: 0; background: %2; }
		QScrollBar:vertical { background: %5; width: 8px; margin: 0; }
		QScrollBar::handle:vertical { background: %6; border-radius: 4px; min-height: 24px; }
		QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
		QToolTip { background: %5; color: %1; border: 1px solid %6; padding: 3px; }
	)").arg(c.text.name(), c.background.name(), c.muted.name(), c.accent.name(),
		c.panel.name(), c.border.name(), c.secondary.name(), c.error.name(), c.primary.darker(115).name())
		.arg(blend(c.secondary, c.text, 0.07).name(), c.primary.name(),
			c.primary.darker(109).name(), c.primary.darker(120).name()));
}

void Theme::setAnimationsEnabled(bool enabled)
{
	animate = enabled;
}

bool Theme::animationsEnabled()
{
	return animate;
}

void Theme::fadeIn(QWidget *content)
{
	if (!animate)
		return;

	auto *effect = new QGraphicsOpacityEffect(content);
	effect->setOpacity(0);
	content->setGraphicsEffect(effect);
	auto *animation = new QPropertyAnimation(effect, "opacity", content);
	animation->setStartValue(0.0);
	animation->setEndValue(1.0);
	animation->setDuration(150);
	QObject::connect(animation, &QPropertyAnimation::finished, content, [content]()
	{
		content->setGraphicsEffect(nullptr);
	});
	animation->start(QAbstractAnimation::DeleteWhenStopped);
}

ActionButton::ActionButton(const QString &text, Theme::Icon icon, Kind kind, QWidget *parent,
	const QString &description)
	: QPushButton(text, parent), m_glyph(icon), m_kind(kind), m_description(description),
	  m_transition(new QVariantAnimation(this))
{
	setCursor(Qt::PointingHandCursor);
	setAttribute(Qt::WA_Hover);
	setAccessibleDescription(description);
	if (kind == Kind::Navigation)
	{
		setCheckable(true);
		m_selectionTransition = new QVariantAnimation(this);
		m_selectionTransition->setDuration(145);
		m_selectionTransition->setEasingCurve(QEasingCurve::OutCubic);
		connect(m_selectionTransition, &QVariantAnimation::valueChanged, this, [this](const QVariant &value)
		{
			m_selectionProgress = value.toReal();
			update();
		});
		connect(this, &QPushButton::toggled, this, [this](bool checked)
		{
			m_selectionTransition->stop();
			const qreal target = checked ? 1 : 0;
			if (Theme::animationsEnabled())
			{
				m_selectionTransition->setStartValue(m_selectionProgress);
				m_selectionTransition->setEndValue(target);
				m_selectionTransition->start();
			}
			else
			{
				m_selectionProgress = target;
				update();
			}
		});
	}
	m_transition->setDuration(145);
	m_transition->setEasingCurve(QEasingCurve::OutCubic);
	connect(m_transition, &QVariantAnimation::valueChanged, this, [this](const QVariant &value)
	{
		m_progress = value.toReal();
		update();
	});
}

void ActionButton::setGlyph(Theme::Icon glyph)
{
	m_glyph = glyph;
	update();
}

QSize ActionButton::sizeHint() const
{
	if (m_kind == Kind::Card)
		return QSize(360, 106);
	QFont labelFont = font();
	labelFont.setBold(m_kind == Kind::Navigation || m_kind == Kind::Primary);
	return QSize(QFontMetrics(labelFont).horizontalAdvance(text()) + 52, 40);
}

QSize ActionButton::minimumSizeHint() const
{
	return m_kind == Kind::Card ? QSize(240, 106) : sizeHint();
}

bool ActionButton::event(QEvent *event)
{
	if (event->type() == QEvent::Enter || event->type() == QEvent::Leave)
	{
		const qreal target = event->type() == QEvent::Enter ? 1 : 0;
		m_transition->stop();
		if (Theme::animationsEnabled())
		{
			m_transition->setStartValue(m_progress);
			m_transition->setEndValue(target);
			m_transition->start();
		}
		else
		{
			m_progress = target;
			update();
		}
	}
	return QPushButton::event(event);
}

void ActionButton::paintEvent(QPaintEvent *)
{
	const auto &c = Theme::colors();
	const bool card = m_kind == Kind::Card;
	const bool nav = m_kind == Kind::Navigation;
	const bool primary = m_kind == Kind::Primary;
	const bool selected = nav && isChecked();
	const qreal hover = Theme::animationsEnabled() ? m_progress : (underMouse() ? 1 : 0);
	const qreal selection = Theme::animationsEnabled() ? m_selectionProgress : (selected ? 1 : 0);

	QColor fill = nav ? blend(c.panel, c.secondary, selection) : c.secondary;
	QColor border = nav ? blend(c.panel, c.border, selection) : c.border;
	QColor ink = nav ? blend(c.muted, c.text, selection) : c.text;
	if (card)
		fill = c.panel;
	if (primary)
	{
		fill = c.primary;
		border = c.primary;
		ink = Qt::white;
	}
	fill = blend(fill, primary ? c.primary.darker(111) : c.secondary, hover);
	border = blend(border, c.accent, hover * (nav ? 0.25 : 0.35));
	if (isDown())
		fill = blend(fill, c.background, 0.5);
	if (!isEnabled())
		ink = c.muted;

	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	p.setPen(hasFocus() ? QPen(c.accent, 1.6) : QPen(border));
	p.setBrush(fill);
	const qreal radius = card ? 14 : 10;
	p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), radius, radius);

	if (selection > 0)
	{
		p.setPen(Qt::NoPen);
		p.setBrush(blend(fill, c.accent, selection));
		p.drawRoundedRect(QRectF(1, 12, 3, height() - 24), 1.5, 1.5);
	}

	if (card)
	{
		p.setPen(Qt::NoPen);
		p.setBrush(c.secondary);
		p.drawRoundedRect(QRectF(16, (height() - 46) / 2, 46, 46), 10, 10);
		drawIcon(p, m_glyph, QRectF(27, (height() - 24) / 2, 24, 24), c.accent);
		const int textWidth = width() - 118;
		const int flags = Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap | Qt::TextDontClip;
		QFont titleFont = font();
		titleFont.setPixelSize(17);
		titleFont.setBold(true);
		p.setFont(titleFont);
		const int titleHeight = p.fontMetrics().boundingRect(QRect(0, 0, textWidth, height()), flags, text()).height();
		p.setFont(font());
		const int descHeight = p.fontMetrics().boundingRect(QRect(0, 0, textWidth, height()), flags, m_description).height();
		const int y = (height() - titleHeight - 4 - descHeight) / 2;
		p.setPen(ink);
		p.setFont(titleFont);
		p.drawText(QRect(76, y, textWidth, titleHeight), flags, text());
		p.setPen(c.muted);
		p.setFont(font());
		p.drawText(QRect(76, y + titleHeight + 4, textWidth, descHeight), flags, m_description);
		drawIcon(p, Theme::Icon::Arrow, QRectF(width() - 29, (height() - 16) / 2, 16, 16), c.accent);
		return;
	}

	drawIcon(p, m_glyph, QRectF(12, (height() - 18) / 2, 18, 18), selected ? c.accent : ink);
	QFont labelFont = font();
	labelFont.setBold(primary || selected);
	p.setFont(labelFont);
	p.setPen(ink);
	p.drawText(QRect(39, 0, width() - 47, height()), Qt::AlignVCenter | Qt::AlignLeft,
		p.fontMetrics().elidedText(text(), Qt::ElideRight, width() - 47));
}
