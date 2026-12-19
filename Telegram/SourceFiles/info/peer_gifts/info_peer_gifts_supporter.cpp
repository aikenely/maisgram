#include "info/peer_gifts/info_peer_gifts_supporter.h"

#include "crl/crl_time.h"
#include "data/data_peer.h"
#include "data/data_peer_id.h"
#include "data/data_session.h"
#include "styles/style_boxes.h"
#include "styles/style_layers.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/labels.h"
#include "window/window_session_controller.h"

#include <QtCore/QDateTime>
#include <QtCore/QMargins>
#include <QtCore/QPointer>
#include <QtGui/QFontMetricsF>
#include <QtGui/QGuiApplication>
#include <QtGui/QHideEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QTransform>
#include <QtGui/QLinearGradient>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QPen>
#include <QtGui/QRadialGradient>
#include <QtGui/QShowEvent>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialog>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <utility>

namespace Info::PeerGifts {
namespace {

constexpr auto kCardHeight = 118;
constexpr auto kModalArtworkSize = 232;
constexpr auto kShimmerInterval = 40;
constexpr auto kShimmerPeriod = crl::time(4200);

[[nodiscard]] QString TierKey(const QString &artKey) {
	return (artKey == u"gold"_q || artKey == u"diamond"_q)
		? artKey
		: u"silver"_q;
}

[[nodiscard]] QString TierName(const QString &tier) {
	if (tier == u"gold"_q) {
		return u"Золотой Комару"_q;
	} else if (tier == u"diamond"_q) {
		return u"Алмазный Комару"_q;
	}
	return u"Серебряный Комару"_q;
}

[[nodiscard]] QLinearGradient CardGradient(
		const QRectF &r,
		const QString &tier) {
	auto gradient = QLinearGradient(r.topLeft(), r.bottomRight());
	if (tier == u"gold"_q) {
		gradient.setColorAt(0., QColor(64, 30, 104));
		gradient.setColorAt(0.52, QColor(148, 60, 62));
		gradient.setColorAt(1., QColor(198, 121, 42));
	} else if (tier == u"diamond"_q) {
		gradient.setColorAt(0., QColor(32, 28, 94));
		gradient.setColorAt(0.52, QColor(18, 96, 132));
		gradient.setColorAt(1., QColor(42, 168, 178));
	} else {
		gradient.setColorAt(0., QColor(35, 41, 62));
		gradient.setColorAt(0.52, QColor(72, 86, 116));
		gradient.setColorAt(1., QColor(126, 142, 172));
	}
	return gradient;
}

void PaintKomaru(QPainter &p, const QRectF &box, const QString &tier) {
	const auto scale = std::clamp(box.height() / 62., 0.4, 8.);
	p.save();
	p.setPen(Qt::NoPen);
	p.setBrush(QColor(255, 255, 255, 30));
	p.setPen(QPen(QColor(255, 255, 255, 48), 1. * scale));
	p.drawRoundedRect(box, 19. * scale, 19. * scale);
	p.setPen(Qt::NoPen);
	p.translate(box.center().x() - 31. * scale, box.top());
	p.scale(scale, scale);

	const auto cx = 31.;
	const auto top = 0.;
	QColor fur(215, 222, 232);
	QColor furLight(246, 249, 255);
	QColor accent(112, 126, 150);
	QColor innerEar(201, 174, 190);
	if (tier == u"gold"_q) {
		fur = QColor(244, 185, 64);
		furLight = QColor(255, 233, 158);
		accent = QColor(126, 78, 18);
		innerEar = QColor(255, 208, 180);
	} else if (tier == u"diamond"_q) {
		fur = QColor(122, 226, 242);
		furLight = QColor(215, 252, 255);
		accent = QColor(30, 88, 130);
		innerEar = QColor(186, 174, 244);
	}

	// Cat ears.
	auto leftEar = QPainterPath();
	leftEar.moveTo(cx - 21., top + 26.);
	leftEar.lineTo(cx - 19., top + 6.);
	leftEar.quadTo(cx - 18., top + 3., cx - 15., top + 6.);
	leftEar.lineTo(cx - 4., top + 17.);
	leftEar.closeSubpath();
	auto rightEar = QPainterPath(leftEar);
	auto flip = QTransform();
	flip.translate(2. * cx, 0.);
	flip.scale(-1., 1.);
	rightEar = flip.map(leftEar);
	p.setBrush(fur);
	p.drawPath(leftEar);
	p.drawPath(rightEar);
	p.setBrush(innerEar);
	auto inner = QPainterPath();
	inner.moveTo(cx - 17., top + 21.);
	inner.lineTo(cx - 16., top + 11.);
	inner.lineTo(cx - 8., top + 18.);
	inner.closeSubpath();
	p.drawPath(inner);
	auto innerRight = flip.map(inner);
	p.drawPath(innerRight);

	// Komaru's round cat face.
	p.setBrush(furLight);
	p.drawEllipse(QRectF(cx - 23., top + 17., 46., 38.));
	// Soft cheek spots.
	p.setBrush(QColor(255, 255, 255, 120));
	p.drawEllipse(QPointF(cx, top + 47.), 10., 6.);
	p.setBrush(fur);
	p.drawEllipse(QPointF(cx - 17., top + 28.), 5., 5.);
	p.drawEllipse(QPointF(cx + 17., top + 28.), 5., 5.);

	// Eyes and highlights.
	p.setBrush(accent);
	p.drawEllipse(QPointF(cx - 8.5, top + 33.5), 2.5, 3.4);
	p.drawEllipse(QPointF(cx + 8.5, top + 33.5), 2.5, 3.4);
	p.setBrush(Qt::white);
	p.drawEllipse(QPointF(cx - 9.3, top + 32.4), .85, .85);
	p.drawEllipse(QPointF(cx + 7.7, top + 32.4), .85, .85);
	// Tiny nose and mouth.
	auto nose = QPainterPath();
	nose.moveTo(cx - 2.2, top + 38.4);
	nose.lineTo(cx + 2.2, top + 38.4);
	nose.lineTo(cx, top + 40.7);
	nose.closeSubpath();
	p.setBrush(innerEar);
	p.drawPath(nose);
	auto mouthPen = QPen(accent, 1.15);
	mouthPen.setCapStyle(Qt::RoundCap);
	p.setPen(mouthPen);
	p.setBrush(Qt::NoBrush);
	p.drawArc(QRectF(cx - 4.8, top + 40., 4.8, 4.6), 180 * 16, 180 * 16);
	p.drawArc(QRectF(cx, top + 40., 4.8, 4.6), 180 * 16, 180 * 16);
	// Whiskers.
	auto whisker = QPen(accent, 1.0);
	whisker.setCapStyle(Qt::RoundCap);
	p.setPen(whisker);
	for (const auto sign : { -1., 1. }) {
		p.drawLine(QPointF(cx + sign * 14., top + 40.), QPointF(cx + sign * 23., top + 38.5));
		p.drawLine(QPointF(cx + sign * 14., top + 43.), QPointF(cx + sign * 23., top + 44.5));
	}
	p.restore();
}

class SupporterGiftArtwork final : public Ui::RpWidget {
public:
	SupporterGiftArtwork(QWidget *parent, const QString &tier, int number)
	: Ui::RpWidget(parent)
	, _tier(tier)
	, _number(number)
	, _logo(u":/gui/art/mawgram.png"_q) {
		setFixedSize(kModalArtworkSize + 44, kModalArtworkSize + 44);
		setMouseTracking(true);
		Extera::SupporterGifts::EnsureArtwork(_tier);
		Extera::SupporterGifts::Changes(
		) | rpl::on_next([this] {
			update();
		}, lifetime());
		_animTimer.setInterval(16);
		QObject::connect(&_animTimer, &QTimer::timeout, this, [this] {
			_tiltX += (_targetX - _tiltX) * 0.16;
			_tiltY += (_targetY - _tiltY) * 0.16;
			_phase += 0.02;
			update();
		});
		_animTimer.start();
	}

protected:
	void mouseMoveEvent(QMouseEvent *e) override {
		const auto c = QPointF(rect().center());
		const auto nx = std::clamp((e->position().x() - c.x()) / (width() * 0.5), -1., 1.);
		const auto ny = std::clamp((e->position().y() - c.y()) / (height() * 0.5), -1., 1.);
		_targetY = nx * 22.0;
		_targetX = -ny * 22.0;
		Ui::RpWidget::mouseMoveEvent(e);
	}

	void leaveEventHook(QEvent *e) override {
		_targetX = 0.;
		_targetY = 0.;
		Ui::RpWidget::leaveEventHook(e);
	}

	void paintEvent(QPaintEvent *e) override {
		(void)e;
		auto p = QPainter(this);
		p.setRenderHint(QPainter::Antialiasing, true);
		p.setRenderHint(QPainter::SmoothPixmapTransform, true);
		const auto full = QRectF(rect());
		const auto center = full.center();
		const auto r = QRectF(
			center.x() - kModalArtworkSize * 0.5,
			center.y() - kModalArtworkSize * 0.5,
			kModalArtworkSize,
			kModalArtworkSize);

		// Orbiting MawGram logos around Komaru with cursor parallax
		if (!_logo.isNull()) {
			constexpr auto kLogoCount = 6;
			const auto orbitR = kModalArtworkSize * 0.5 + 10.0;
			for (int i = 0; i < kLogoCount; ++i) {
				const auto angle = _phase + i * (2.0 * 3.14159265 / kLogoCount);
				const auto lx = center.x() + std::cos(angle) * orbitR - _tiltY * 0.55;
				const auto ly = center.y() + std::sin(angle) * orbitR + _tiltX * 0.55;
				const auto sz = 22.0 + 3.0 * std::sin(angle * 2.0);
				p.save();
				p.setOpacity(0.72 + 0.2 * std::sin(angle));
				p.drawImage(QRectF(lx - sz * 0.5, ly - sz * 0.5, sz, sz), _logo);
				p.restore();
			}
		}

		// 3D perspective tilt transform following the cursor
		QTransform tf;
		tf.translate(center.x(), center.y());
		tf.rotate(_tiltX, Qt::XAxis);
		tf.rotate(_tiltY, Qt::YAxis);
		tf.translate(-center.x(), -center.y());
		p.save();
		p.setTransform(tf, true);

		// Round Komaru medallion
		auto shape = QPainterPath();
		shape.addEllipse(r.adjusted(6., 6., -6., -6.));
		p.fillPath(shape, CardGradient(r, _tier));

		p.save();
		p.setClipPath(shape);
		const auto artwork = Extera::SupporterGifts::Artwork(_tier);
		if (artwork.isNull()) {
			const auto side = r.width() - 36.;
			PaintKomaru(p, QRectF(
				r.center().x() - side / 2.,
				r.center().y() - side / 2.,
				side,
				side), _tier);
		} else {
			const auto side = r.width() - 14.;
			p.drawImage(
				QRectF(
					r.center().x() - side / 2.,
					r.center().y() - side / 2.,
					side,
					side),
				artwork,
				QRectF(artwork.rect()));
		}
		// Dynamic cursor-following glare
		const auto glareCenter = QPointF(
			r.center().x() + _tiltY * 4.5,
			r.center().y() - _tiltX * 4.5);
		auto glare = QRadialGradient(glareCenter, r.width() * 0.65);
		glare.setColorAt(0., QColor(255, 255, 255, 76));
		glare.setColorAt(0.5, QColor(255, 255, 255, 18));
		glare.setColorAt(1., QColor(255, 255, 255, 0));
		p.fillRect(r, glare);
		p.restore();

		// Metallic rim
		QColor rim = (_tier == u"gold"_q)
			? QColor(255, 224, 130, 230)
			: (_tier == u"diamond"_q)
			? QColor(178, 248, 255, 230)
			: QColor(228, 236, 248, 220);
		p.setPen(QPen(rim, 3.5));
		p.setBrush(Qt::NoBrush);
		p.drawPath(shape);

		// Prominent #number pill at the bottom of the medallion
		if (_number > 0) {
			const auto pillText = u"#"_q + QString::number(_number);
			auto font = p.font();
			font.setPixelSize(15);
			font.setWeight(QFont::Bold);
			p.setFont(font);
			const auto pillW = std::max(58.0, QFontMetricsF(font).horizontalAdvance(pillText) + 24.0);
			const auto pillRect = QRectF(
				r.center().x() - pillW * 0.5,
				r.bottom() - 34.0,
				pillW,
				28.0);
			p.setPen(QPen(rim, 1.4));
			p.setBrush(QColor(12, 14, 24, 210));
			p.drawRoundedRect(pillRect, 14.0, 14.0);
			p.setPen(Qt::white);
			p.drawText(pillRect, Qt::AlignCenter, pillText);
		}

		p.restore();
	}

private:
	QString _tier;
	int _number = 0;
	QImage _logo;
	QTimer _animTimer;
	double _tiltX = 0.;
	double _tiltY = 0.;
	double _targetX = 0.;
	double _targetY = 0.;
	double _phase = 0.;
};

[[nodiscard]] QString IssuerLabel(not_null<PeerData*> peer, uint64 issuerId) {
	if (!issuerId) {
		return u"неизвестен"_q;
	}
	if (const auto issuer = peer->owner().peerLoaded(PeerId(issuerId))) {
		const auto name = issuer->name().trimmed();
		const auto username = issuer->username();
		const auto text = !name.isEmpty()
			? name
			: (!username.isEmpty() ? (u"@"_q + username) : QString());
		if (!text.isEmpty()) {
			return text + u" (ID "_q + QString::number(issuerId) + u")"_q;
		}
	}
	return u"ID "_q + QString::number(issuerId);
}

[[nodiscard]] QString PeerLabel(not_null<PeerData*> peer) {
	const auto name = peer->name().trimmed();
	const auto id = QString::number(peer->id.value);
	return name.isEmpty()
		? (u"ID "_q + id)
		: (name + u" (ID "_q + id + u")"_q);
}

} // namespace

SupporterGiftCard::SupporterGiftCard(QWidget *parent)
: Ui::AbstractButton(parent) {
	setFixedHeight(kCardHeight);
	_shimmerTimer.setInterval(kShimmerInterval);
	QObject::connect(&_shimmerTimer, &QTimer::timeout, this, [this] {
		if (!_gift) {
			_shimmerTimer.stop();
			return;
		}
		if (QGuiApplication::applicationState() == Qt::ApplicationActive) {
			update();
		}
	});
}

void SupporterGiftCard::setGift(const Extera::SupporterGifts::Gift &gift) {
	_gift = gift;
	if (_gift) {
		Extera::SupporterGifts::EnsureArtwork(TierKey(_gift.artKey));
		if (isVisible() && !_shimmerTimer.isActive()) {
			_shimmerStarted = crl::now();
			_shimmerTimer.start();
		}
	} else {
		_shimmerTimer.stop();
		_shimmerStarted = 0;
	}
	update();
}

void SupporterGiftCard::showEvent(QShowEvent *e) {
	Ui::AbstractButton::showEvent(e);
	if (_gift) {
		if (!_shimmerStarted) {
			_shimmerStarted = crl::now();
		}
		if (!_shimmerTimer.isActive()) {
			_shimmerTimer.start();
		}
	}
}

void SupporterGiftCard::hideEvent(QHideEvent *e) {
	_shimmerTimer.stop();
	_shimmerStarted = 0;
	Ui::AbstractButton::hideEvent(e);
}

void SupporterGiftCard::paintEvent(QPaintEvent *e) {
	(void)e;
	if (!_gift) {
		return;
	}
	auto p = QPainter(this);
	p.setRenderHint(QPainter::Antialiasing, true);
	const auto r = QRectF(rect()).adjusted(1., 1., -1., -1.);
	if (r.width() < 150. || r.height() < 60.) {
		return;
	}
	auto shape = QPainterPath();
	shape.addRoundedRect(r, 22., 22.);

	const auto tier = TierKey(_gift.artKey);
	const auto elapsed = _shimmerStarted
		? std::max(crl::now() - _shimmerStarted, crl::time(0))
		: crl::time(0);
	const auto phase = double(elapsed % kShimmerPeriod)
		/ double(kShimmerPeriod);

	p.fillPath(shape, CardGradient(r, tier));

	const auto icon = QRectF(r.left() + 17., r.center().y() - 31., 62., 62.);
	const auto textLeft = icon.right() + 15.;
	const auto pillWidth = 68.;
	const auto textRight = r.right() - 18. - pillWidth - 10.;

	p.save();
	p.setClipPath(shape);
	auto halo = QRadialGradient(
		QPointF(r.left() + r.width() * 0.72, r.top() + r.height() * 0.1),
		r.width() * 0.7);
	halo.setColorAt(0., QColor(255, 255, 255, 46));
	halo.setColorAt(1., QColor(255, 255, 255, 0));
	p.fillRect(r, halo);
	p.setPen(Qt::NoPen);
	p.setBrush(QColor(255, 255, 255, 30));
	p.drawEllipse(QPointF(r.right() - 54., r.top() + 22.), 56., 56.);
	p.setBrush(QColor(255, 255, 255, 22));
	p.drawEllipse(QPointF(r.right() - 6., r.bottom() + 2.), 78., 78.);

	// Keep the text side dark enough for white labels on every tier, in
	// both light and dark themes and independent of the accent color.
	auto scrim = QLinearGradient(textLeft - 18., 0., r.right(), 0.);
	scrim.setColorAt(0., QColor(7, 9, 20, 0));
	scrim.setColorAt(0.28, QColor(7, 9, 20, 118));
	scrim.setColorAt(0.7, QColor(7, 9, 20, 156));
	scrim.setColorAt(1., QColor(7, 9, 20, 168));
	p.fillRect(
		QRectF(textLeft - 18., r.top(), r.right() - textLeft + 18., r.height()),
		scrim);

	// Slow iridescent glint under the text, clipped to the card.
	const auto band = std::max(110., r.width() * 0.46);
	const auto fromX = r.left() - band + (r.width() + 2. * band) * phase;
	auto glint = QLinearGradient(fromX, r.top(), fromX + band, r.bottom());
	glint.setColorAt(0., QColor(255, 255, 255, 0));
	glint.setColorAt(0.28, QColor(255, 207, 140, 22));
	glint.setColorAt(0.5, QColor(255, 255, 255, 58));
	glint.setColorAt(0.72, QColor(150, 224, 255, 24));
	glint.setColorAt(1., QColor(255, 255, 255, 0));
	p.fillRect(r, glint);

	auto starIndex = 0;
	for (const auto &star : {
			std::pair<float, float>{0.52f, 0.19f},
			std::pair<float, float>{0.61f, 0.76f},
			std::pair<float, float>{0.84f, 0.31f} }) {
		const auto twinkle = 0.55
			+ 0.45 * std::sin(phase * 6.2831853 + starIndex * 2.1);
		p.setBrush(QColor(255, 255, 255, int(55 + 80 * twinkle)));
		p.drawEllipse(
			QPointF(
				r.left() + r.width() * star.first,
				r.top() + r.height() * star.second),
			1.8,
			1.8);
		++starIndex;
	}
	if (isOver() || isDown()) {
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(255, 255, 255, isDown() ? 22 : 14));
		p.drawPath(shape);
	}
	p.restore();

	p.setPen(QPen(QColor(255, 255, 255, isOver() ? 96 : 58), 1.2));
	p.setBrush(Qt::NoBrush);
	p.drawPath(shape);

	const auto artwork = Extera::SupporterGifts::Artwork(tier);
	if (artwork.isNull()) {
		// The vector is shown only while the server-hosted PNG is loading.
		PaintKomaru(p, icon, tier);
	} else {
		p.setPen(QPen(QColor(255, 255, 255, 48), 1.));
		p.setBrush(QColor(255, 255, 255, 30));
		p.drawRoundedRect(icon, 19., 19.);
		p.setRenderHint(QPainter::SmoothPixmapTransform, true);
		p.drawImage(icon.adjusted(3., 3., -3., -3.), artwork);
	}

	auto font = p.font();
	font.setFamily(u"Segoe UI"_q);
	font.setPixelSize(11);
	font.setWeight(QFont::DemiBold);
	font.setLetterSpacing(QFont::AbsoluteSpacing, 1.15);
	p.setFont(font);
	p.setPen(QColor(255, 255, 255, 232));
	const auto capsWidth = std::max(10., textRight - textLeft);
	const auto caps = QFontMetricsF(font).elidedText(
		u"MAWGRAM SUPPORTER GIFT"_q,
		Qt::ElideRight,
		capsWidth);
	p.drawText(
		QRectF(textLeft, r.top() + 12., capsWidth, 17.),
		Qt::AlignLeft | Qt::AlignVCenter,
		caps);

	font = p.font();
	font.setPixelSize(21);
	font.setLetterSpacing(QFont::AbsoluteSpacing, 0.);
	font.setWeight(QFont::DemiBold);
	p.setFont(font);
	const auto titleWidth = std::max(10., textRight - textLeft);
	const auto title = QFontMetricsF(font).elidedText(
		u"MawGram Supporter Gift"_q,
		Qt::ElideRight,
		titleWidth);
	const auto titleRect = QRectF(
		textLeft,
		r.top() + 33.,
		titleWidth,
		32.);
	p.setPen(QColor(0, 0, 0, 96));
	p.drawText(
		titleRect.translated(0., 1.),
		Qt::AlignLeft | Qt::AlignVCenter,
		title);
	p.setPen(Qt::white);
	p.drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter, title);

	font = p.font();
	font.setPixelSize(13);
	font.setWeight(QFont::Normal);
	p.setFont(font);
	p.setPen(QColor(255, 255, 255, 236));
	auto note = _gift.message.isEmpty()
		? u"Котик Комару • подарок от команды MawGram"_q
		: _gift.message;
	note.replace(u'\n', u' ').replace(u'\r', u' ');
	const auto noteWidth = std::max(10., r.right() - 18. - textLeft);
	const auto elidedNote = QFontMetricsF(font).elidedText(
		note,
		Qt::ElideRight,
		noteWidth);
	p.drawText(
		QRectF(textLeft, r.top() + 71., noteWidth, 22.),
		Qt::AlignLeft | Qt::AlignVCenter,
		elidedNote);

	const auto pill = QRectF(
		r.right() - 18. - pillWidth,
		r.top() + 26.,
		pillWidth,
		33.);
	p.setPen(QPen(QColor(255, 235, 190, 204), 1.2));
	p.setBrush(QColor(8, 10, 22, 168));
	p.drawRoundedRect(pill, 16.5, 16.5);
	font = p.font();
	font.setPixelSize(16);
	font.setWeight(QFont::DemiBold);
	p.setFont(font);
	p.setPen(QColor(255, 248, 224));
	p.drawText(
		pill,
		Qt::AlignCenter,
		u"#"_q + QString::number(_gift.number).rightJustified(4, u'0'));

	font = p.font();
	font.setPixelSize(10);
	font.setWeight(QFont::DemiBold);
	font.setLetterSpacing(QFont::AbsoluteSpacing, 1.0);
	p.setFont(font);
	p.setPen(QColor(255, 255, 255, 222));
	p.drawText(
		QRectF(pill.left(), r.top() + 70., pill.width(), 16.),
		Qt::AlignCenter,
		tier.toUpper());
}

void ShowSupporterGiftBox(
		not_null<Window::SessionController*> controller,
		not_null<PeerData*> peer,
		const Extera::SupporterGifts::Gift &gift) {
	const auto tier = TierKey(gift.artKey);
	const auto issuer = IssuerLabel(peer, gift.issuerId);
	const auto recipient = PeerLabel(peer);
	const auto message = gift.message.isEmpty()
		? u"Котик Комару • подарок от команды MawGram"_q
		: gift.message;
	auto meta = u"Подарок #"_q
		+ QString::number(gift.number).rightJustified(4, u'0')
		+ u" · "_q
		+ TierName(tier);
	if (gift.issuedAt > 0) {
		meta += u"\nВыдан "_q
			+ QDateTime::fromSecsSinceEpoch(gift.issuedAt).toString(
				u"dd.MM.yyyy HH:mm"_q);
	}
	meta += u"\nПолучатель: "_q + recipient;

	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		box->setWidth(st::boxWideWidth);
		box->setTitle(rpl::single(u"MawGram Supporter Gift"_q));
		box->addRow(
			object_ptr<SupporterGiftArtwork>(box, tier, gift.number),
			st::boxRowPadding + QMargins(0, 0, 0, 6),
			style::al_center);
		const auto text = box->addRow(
			object_ptr<Ui::FlatLabel>(
				box,
				rpl::single(message),
				st::boxLabel),
			st::boxRowPadding + QMargins(18, 0, 18, 6),
			style::al_center);
		text->setSelectable(true);
		const auto sender = box->addRow(
			object_ptr<Ui::FlatLabel>(
				box,
				rpl::single(u"Отправитель: "_q + issuer),
				st::boxLabel),
			st::boxRowPadding + QMargins(18, 0, 18, 2),
			style::al_center);
		sender->setSelectable(true);
		box->addRow(
			object_ptr<Ui::FlatLabel>(
				box,
				rpl::single(meta),
				st::boxLabel),
			st::boxRowPadding + QMargins(18, 0, 18, 8),
			style::al_center);
		box->addButton(rpl::single(u"Закрыть"_q), [=] {
			box->closeBox();
		});
	}));
}

void ShowSupporterModerationDialog(
	QWidget *parent,
	uint64 issuerId,
	uint64 targetUserId) {
	auto dialog = QDialog(parent);
	dialog.setWindowTitle(u"Модерация MawGram"_q);
	dialog.setMinimumWidth(420);
	auto layout = new QVBoxLayout(&dialog);
	layout->setSpacing(10);
	layout->addWidget(new QLabel(u"Telegram ID пользователя:"_q, &dialog));
	auto target = new QLineEdit(QString::number(targetUserId), &dialog);
	target->setPlaceholderText(u"Например, 123456789"_q);
	layout->addWidget(target);
	layout->addWidget(new QLabel(u"Действие:"_q, &dialog));
	auto action = new QComboBox(&dialog);
	action->addItem(u"Забанить в клиенте MawGram"_q, true);
	action->addItem(u"Разбанить в клиенте MawGram"_q, false);
	layout->addWidget(action);
	layout->addWidget(new QLabel(u"Причина (необязательно):"_q, &dialog));
	auto reason = new QLineEdit(&dialog);
	reason->setMaxLength(200);
	reason->setPlaceholderText(u"Например: нарушение правил"_q);
	layout->addWidget(reason);
	layout->addWidget(new QLabel(
		u"Это бан только в клиенте MawGram, не блокировка Telegram."_q,
		&dialog));
	auto buttons = new QDialogButtonBox(
		QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
		&dialog);
	QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	layout->addWidget(buttons);

	while (dialog.exec() == QDialog::Accepted) {
		auto ok = false;
		const auto userId = target->text().trimmed().toULongLong(&ok);
		if (!ok || !userId) {
			QMessageBox::warning(
				&dialog,
				u"Неверный ID"_q,
				u"Введите числовой Telegram ID пользователя."_q);
			continue;
		}
		const auto banned = action->currentData().toBool();
		const auto note = reason->text().trimmed();
		auto guard = QPointer<QWidget>(parent);
		Extera::SupporterGifts::SetBanned(
			issuerId,
			userId,
			banned,
			note,
			[guard](bool success, const QString &result) {
				if (!guard) {
					return;
				}
				if (success) {
					QMessageBox::information(
						guard,
						u"Модерация MawGram"_q,
						result);
				} else {
					QMessageBox::warning(
						guard,
						u"Не удалось изменить статус"_q,
						result);
				}
			});
		return;
	}
}

} // namespace Info::PeerGifts
