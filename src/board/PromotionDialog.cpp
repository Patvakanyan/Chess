#include "PromotionDialog.hpp"
#include "ChessScene.hpp"
#include "theme/Theme.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

PromotionDialog::PromotionDialog(bool white, QWidget *parent) : QDialog(parent)
{
	setWindowTitle(tr("Pawn promotion"));
	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(18, 18, 18, 18);
	auto *body = new QWidget(this);
	layout->addWidget(body);

	auto *content = new QVBoxLayout(body);
	content->setContentsMargins(0, 0, 0, 0);
	content->setSpacing(12);
	auto *title = new QLabel(tr("Promote pawn"), body);
	title->setProperty("role", "pageTitle");
	content->addWidget(title);

	struct Choice { PieceType type; PieceKind kind; QString name; };
	const Choice choices[] = {
		{PieceType::QUEEN, PieceKind::Queen, tr("Queen")},
		{PieceType::ROOK, PieceKind::Rook, tr("Rook")},
		{PieceType::BISHOP, PieceKind::Bishop, tr("Bishop")},
		{PieceType::KNIGHT, PieceKind::Knight, tr("Knight")}};

	auto *row = new QHBoxLayout;
	row->setSpacing(8);
	for (const Choice &choice : choices)
	{
		auto *button = new QPushButton(body);
		button->setAccessibleName(choice.name);
		button->setToolTip(choice.name);
		button->setIcon(QIcon(ChessScene::pieceIcon(choice.kind, white, 128)));
		button->setIconSize(QSize(46, 46));
		button->setFixedSize(64, 64);
		button->setCursor(Qt::PointingHandCursor);
		connect(button, &QPushButton::clicked, this, [this, type = choice.type]
		{
			m_selected = type;
			accept();
		});
		row->addWidget(button);
	}
	content->addLayout(row);
	Theme::fadeIn(body);
}
