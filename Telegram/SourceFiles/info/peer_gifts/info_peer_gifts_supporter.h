#pragma once

#include "extera/extera_supporter_gifts.h"
#include "ui/abstract_button.h"
#include "ui/rp_widget.h"

#include <QtCore/QTimer>

class PeerData;

namespace Window {
class SessionController;
} // namespace Window

namespace Info::PeerGifts {

class SupporterGiftCard final : public Ui::AbstractButton {
public:
	explicit SupporterGiftCard(QWidget *parent);

	void setGift(const Extera::SupporterGifts::Gift &gift);

protected:
	void paintEvent(QPaintEvent *e) override;
	void showEvent(QShowEvent *e) override;
	void hideEvent(QHideEvent *e) override;

private:
	Extera::SupporterGifts::Gift _gift;
	QTimer _shimmerTimer;
	qint64 _shimmerStarted = 0;
};

} // namespace Info::PeerGifts

namespace Info::PeerGifts {

void ShowSupporterGiftBox(
	not_null<Window::SessionController*> controller,
	not_null<PeerData*> peer,
	const Extera::SupporterGifts::Gift &gift);

void ShowSupporterModerationDialog(
	QWidget *parent,
	uint64 issuerId,
	uint64 targetUserId);

} // namespace Info::PeerGifts
