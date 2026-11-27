#include "obs/login-secret.hpp"

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>

namespace langlive::obsplugin::obs {

std::string EncodeLoginSecret(const SavedSession &session)
{
	const QJsonObject object{
		{QStringLiteral("token"), QString::fromStdString(session.token)},
		{QStringLiteral("refresh_token"), QString::fromStdString(session.refreshToken)},
		{QStringLiteral("issued_at"), static_cast<double>(session.issuedAt)},
	};
	return QJsonDocument(object).toJson(QJsonDocument::Compact).toStdString();
}

bool DecodeLoginSecret(const std::string &secret, SavedSession *session)
{
	session->token.clear();
	session->refreshToken.clear();
	session->issuedAt = 0;
	if (secret.empty())
		return false;
	// A token never starts with "{": anything else is a bare token.
	if (secret.front() != '{') {
		session->token = secret;
		return true;
	}
	const QJsonDocument document = QJsonDocument::fromJson(QByteArray::fromStdString(secret));
	if (!document.isObject())
		return false;
	const QJsonObject object = document.object();
	session->token = object.value(QStringLiteral("token")).toString().toStdString();
	session->refreshToken = object.value(QStringLiteral("refresh_token")).toString().toStdString();
	session->issuedAt = static_cast<long long>(object.value(QStringLiteral("issued_at")).toDouble());
	return !session->token.empty();
}

} // namespace langlive::obsplugin::obs
