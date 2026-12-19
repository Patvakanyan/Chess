#include "SettingsPage.hpp"
#include "theme/Theme.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStyleOption>
#include <QVBoxLayout>

namespace
{
	void drawChevron(QPainter &painter, const QRect &control, bool up, bool enabled)
	{
		const auto &colors = Theme::colors();
		painter.setRenderHint(QPainter::Antialiasing);
		painter.setPen(QPen(enabled ? colors.muted : colors.border, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		const QPointF center = QRectF(control).center();
		const qreal direction = up ? -1 : 1;
		painter.drawPolyline(QPolygonF{
			center + QPointF(-3.5, -1.75 * direction),
			center + QPointF(0, 1.75 * direction),
			center + QPointF(3.5, -1.75 * direction)});
	}

	class SettingsComboBox : public QComboBox
	{
	public:
		using QComboBox::QComboBox;

	protected:
		void paintEvent(QPaintEvent *event) override
		{
			QComboBox::paintEvent(event);
			QStyleOptionComboBox option;
			initStyleOption(&option);
			const QRect arrow = style()->subControlRect(QStyle::CC_ComboBox, &option, QStyle::SC_ComboBoxArrow, this);
			QPainter painter(this);
			drawChevron(painter, arrow, false, isEnabled());
		}
	};

	class DepthSpinBox : public QSpinBox
	{
	public:
		using QSpinBox::QSpinBox;

	protected:
		void paintEvent(QPaintEvent *event) override
		{
			QSpinBox::paintEvent(event);
			QStyleOptionSpinBox option;
			initStyleOption(&option);
			const QRect up = style()->subControlRect(QStyle::CC_SpinBox, &option, QStyle::SC_SpinBoxUp, this);
			const QRect down = style()->subControlRect(QStyle::CC_SpinBox, &option, QStyle::SC_SpinBoxDown, this);
			QPainter painter(this);
			drawChevron(painter, up, true, isEnabled() && option.stepEnabled.testFlag(StepUpEnabled));
			drawChevron(painter, down, false, isEnabled() && option.stepEnabled.testFlag(StepDownEnabled));
		}
	};

	QVBoxLayout *section(QVBoxLayout *layout, const QString &title)
	{
		auto *panel = new QFrame;
		panel->setProperty("panel", true);
		auto *body = new QVBoxLayout(panel);
		body->setContentsMargins(17, 14, 17, 14);
		body->setSpacing(10);
		auto *label = new QLabel(title, panel);
		label->setProperty("role", "heading");
		body->addWidget(label);
		layout->addWidget(panel);
		return body;
	}
}

ComputerOptions::ComputerOptions(QWidget *parent) : QWidget(parent)
{
	m_depth = new DepthSpinBox(this);
	m_depth->setRange(1, 20);
	m_depth->setMinimumWidth(118);
	m_depth->setToolTip(tr("Higher depth generally makes Stockfish stronger and slower."));
	m_color = new SettingsComboBox(this);
	m_color->addItems({tr("White"), tr("Black")});
	m_color->setMinimumWidth(138);

	auto *layout = new QFormLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setHorizontalSpacing(24);
	layout->setVerticalSpacing(9);
	layout->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
	layout->addRow(tr("&Your side"), m_color);
	layout->addRow(tr("Search &depth"), m_depth);
}

void ComputerOptions::setOptions(int depth, Color color)
{
	m_depth->setValue(depth);
	m_color->setCurrentIndex(color == Color::Black ? 1 : 0);
}

int ComputerOptions::depth() const
{
	return m_depth->value();
}

Color ComputerOptions::color() const
{
	return m_color->currentIndex() == 1 ? Color::Black : Color::White;
}

SettingsPage::SettingsPage(QWidget *parent) : QWidget(parent)
{
	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(26, 22, 26, 22);
	auto *scroll = new QScrollArea(this);
	scroll->setWidgetResizable(true);
	scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	layout->addWidget(scroll);

	auto *viewportContent = new QWidget;
	auto *wrapper = new QHBoxLayout(viewportContent);
	wrapper->setContentsMargins(0, 0, 0, 0);
	auto *content = new QWidget(viewportContent);
	content->setMaximumWidth(700);
	wrapper->addWidget(content, 1);
	auto *sections = new QVBoxLayout(content);
	sections->setContentsMargins(0, 0, 0, 0);
	sections->setSpacing(13);
	auto *title = new QLabel(tr("Settings"), content);
	title->setProperty("role", "pageTitle");
	sections->addWidget(title);

	auto *appearance = section(sections, tr("Appearance"));
	m_theme = new SettingsComboBox;
	m_theme->addItems({tr("Dark"), tr("Light")});
	m_theme->setMinimumWidth(138);
	auto *form = new QFormLayout;
	form->setHorizontalSpacing(24);
	form->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
	form->addRow(tr("&Theme"), m_theme);
	appearance->addLayout(form);
	m_animations = new QCheckBox(tr("Animate moves and interface transitions"));
	appearance->addWidget(m_animations);

	auto *audio = section(sections, tr("Audio"));
	m_sound = new QCheckBox(tr("Play a sound after each move"));
	audio->addWidget(m_sound);

	auto *computer = section(sections, tr("Computer opponent"));
	m_computer = new ComputerOptions;
	computer->addWidget(m_computer);
	auto *computerHint = new QLabel(tr("Defaults for new Stockfish games."));
	computerHint->setProperty("role", "muted");
	computer->addWidget(computerHint);

	auto *buttons = new QHBoxLayout;
	auto *back = new QPushButton(tr("Back"), content);
	auto *save = new QPushButton(tr("Save settings"), content);
	save->setProperty("primary", true);
	back->setCursor(Qt::PointingHandCursor);
	save->setCursor(Qt::PointingHandCursor);
	buttons->addWidget(back);
	buttons->addStretch();
	buttons->addWidget(save);
	sections->addLayout(buttons);
	sections->addStretch();
	scroll->setWidget(viewportContent);

	connect(back, &QPushButton::clicked, this, &SettingsPage::backRequested);
	connect(save, &QPushButton::clicked, this, [this]
	{
		emit settingsSaved(m_computer->depth(), m_sound->isChecked(), m_computer->color());
	});
	connect(m_theme, &QComboBox::currentIndexChanged, this, [this](int index)
	{
		emit themeChanged(index == 0);
	});
	connect(m_animations, &QCheckBox::toggled, this, &SettingsPage::animationsChanged);
}

void SettingsPage::setSettings(int depth, bool sound, Color color, bool dark, bool animations)
{
	m_computer->setOptions(depth, color);
	m_sound->setChecked(sound);
	const QSignalBlocker block(m_animations);
	m_animations->setChecked(animations);
	setDarkTheme(dark);
}

void SettingsPage::setDarkTheme(bool dark)
{
	const QSignalBlocker block(m_theme);
	m_theme->setCurrentIndex(dark ? 0 : 1);
}
