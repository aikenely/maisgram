#include "extera/exd_radar.h"

#include "data/data_user.h"
#include "extera/extera_config.h"
#include "history/history.h"
#include "history/history_item.h"
#include "main/main_session.h"

#include <QtCore/QRegularExpression>

#include <vector>

namespace Exd::Radar {
namespace {

[[nodiscard]] QChar Skeleton(QChar ch) {
	switch (ch.unicode()) {
	case 0x0430: return QChar('a');
	case 0x0435: case 0x0451: return QChar('e');
	case 0x043E: return QChar('o');
	case 0x0440: return QChar('p');
	case 0x0441: return QChar('c');
	case 0x0443: return QChar('y');
	case 0x0445: return QChar('x');
	case 0x043A: return QChar('k');
	case 0x043C: return QChar('m');
	case 0x0442: return QChar('t');
	case 0x043D: return QChar('h');
	case 0x0432: return QChar('b');
	case 0x0456: return QChar('i');
	case 0x0458: return QChar('j');
	case 0x0455: return QChar('s');
	case '0': return QChar('o');
	case '1': return QChar('l');
	case '3': return QChar('e');
	case '@': return QChar('a');
	}
	return ch;
}

[[nodiscard]] QString Normalize(const QString &text) {
	const auto decomposed = text.normalized(QString::NormalizationForm_KD);
	auto result = QString();
	result.reserve(decomposed.size());
	for (const auto ch : decomposed) {
		const auto category = ch.category();
		if (category == QChar::Mark_NonSpacing
			|| category == QChar::Mark_SpacingCombining
			|| category == QChar::Mark_Enclosing) {
			continue;
		}
		if (!ch.isLetterOrNumber() && ch != '@') {
			continue;
		}
		result.append(Skeleton(ch.toLower()));
	}
	return result;
}

[[nodiscard]] const QRegularExpression &WordSeparator() {
	static const auto result = QRegularExpression(u"[,;\\n]"_q);
	return result;
}

[[nodiscard]] const QRegularExpression &TokenSeparator() {
	static const auto result = QRegularExpression(
		u"[\\s,.!?;:()\\[\\]{}\"'«»]+"_q);
	return result;
}

// Parsed keyword and name lists are cached between calls and rebuilt only
// when their raw inputs (config values or the current user's names) change.
struct Cache {
	QString wordsRaw;
	QStringList words;

	const Main::Session *session = nullptr;
	QString firstName;
	QString lastName;
	QString username;
	QString name;
	std::vector<QString> usernames;
	QStringList names;
};

[[nodiscard]] Cache &Cached() {
	static auto result = Cache();
	return result;
}

[[nodiscard]] const QStringList &Words() {
	auto &cache = Cached();
	const auto raw = Extera::String(u"exd_radar_words"_q);
	if (cache.wordsRaw != raw) {
		cache.wordsRaw = raw;
		cache.words.clear();
		for (auto word : raw.split(WordSeparator())) {
			word = Normalize(word);
			if (word.size() >= 3) {
				cache.words.push_back(word);
			}
		}
	}
	return cache.words;
}

[[nodiscard]] const QStringList &Names(not_null<Main::Session*> session) {
	static const auto empty = QStringList();
	if (!Extera::Bool(u"exd_radar_name"_q)) {
		return empty;
	}
	auto &cache = Cached();
	const auto self = session->user();
	const auto username = self->username();
	const auto &name = self->name();
	const auto &usernames = self->usernames();
	if (cache.session != session.get()
		|| cache.firstName != self->firstName
		|| cache.lastName != self->lastName
		|| cache.username != username
		|| cache.name != name
		|| cache.usernames != usernames) {
		cache.session = session.get();
		cache.firstName = self->firstName;
		cache.lastName = self->lastName;
		cache.username = username;
		cache.name = name;
		cache.usernames = usernames;
		auto parts = QStringList{
			self->firstName,
			self->lastName,
			username,
			name,
		};
		for (const auto &entry : usernames) {
			parts.push_back(entry);
		}
		cache.names.clear();
		for (const auto &part : parts) {
			const auto normalized = Normalize(part);
			if (normalized.size() >= 3) {
				cache.names.push_back(normalized);
			}
		}
		cache.names.removeDuplicates();
	}
	return cache.names;
}

[[nodiscard]] QStringList Tokens(const QString &text) {
	auto result = QStringList();
	for (const auto &part : text.split(
			TokenSeparator(),
			Qt::SkipEmptyParts)) {
		const auto normalized = Normalize(part);
		if (!normalized.isEmpty()) {
			result.push_back(normalized);
		}
	}
	return result;
}

} // namespace

bool Matches(not_null<HistoryItem*> item) {
	if (!Extera::Bool(u"exd_keyword_radar"_q)
		|| item->out()
		|| item->history()->peer->isSelf()) {
		return false;
	}
	const auto text = item->originalText().text;
	if (text.isEmpty()) {
		return false;
	}
	const auto normalized = Normalize(text);
	for (const auto &word : Words()) {
		if (normalized.contains(word)) {
			return true;
		}
	}
	const auto &names = Names(&item->history()->session());
	if (names.isEmpty()) {
		return false;
	}
	for (const auto &name : names) {
		if (normalized.contains(name)) {
			return true;
		}
	}
	for (const auto &token : Tokens(text)) {
		if (token.size() < 4) {
			continue;
		}
		for (const auto &name : names) {
			if (name.size() >= 4
				&& (name.startsWith(token) || token.startsWith(name))
				&& token.size() * 5 >= name.size() * 3) {
				return true;
			}
		}
	}
	return false;
}

} // namespace Exd::Radar
