#include "CardParser.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QTextStream>

QList<Card> CardParser::parseMarkdown(const QString &content) {
    QList<Card> cards;
    QSet<QString> seenQuestions;

    QString currentQuestion;
    QString currentAnswer;
    bool inCard = false;

    auto flushCard = [&]() {
        if (!inCard) {
            return;
        }
        const QString trimmedAnswer = currentAnswer.trimmed();
        const QString trimmedQuestion = currentQuestion.trimmed();
        if (!trimmedQuestion.isEmpty() && !trimmedAnswer.isEmpty()) {
            const QString key = trimmedQuestion.toLower();
            if (!seenQuestions.contains(key)) {
                seenQuestions.insert(key);
                cards.append(Card{trimmedQuestion, trimmedAnswer});
            }
        }
        currentQuestion.clear();
        currentAnswer.clear();
        inCard = false;
    };

    const QStringList lines = content.split(QRegularExpression(QStringLiteral(R"(\r\n|\r|\n)")));
    for (const QString &line : lines) {
        if (line.startsWith(u"## ") || line.startsWith(u"##\t")) {
            flushCard();
            currentQuestion = line.mid(2).trimmed();
            inCard = true;
        } else if (inCard) {
            currentAnswer.append(line);
            currentAnswer.append(u'\n');
        }
    }

    flushCard();
    return cards;
}

QList<Card> CardParser::parseFile(const QString &filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    QTextStream in(&file);
    return parseMarkdown(in.readAll());
}

QList<Card> CardParser::parseDirectory(const QString &folderPath) {
    const QDir dir(folderPath);
    if (!dir.exists()) {
        return {};
    }

    const QStringList filters{QStringLiteral("*.md")};
    QDirIterator it(folderPath, filters, QDir::Files, QDirIterator::Subdirectories);
    QStringList filePaths;
    while (it.hasNext()) {
        filePaths.append(it.next());
    }

    // Sort paths for deterministic ordering across filesystems
    filePaths.sort(Qt::CaseInsensitive);

    QList<Card> allCards;
    QSet<QString> seenQuestions;

    for (const QString &path : filePaths) {
        const QList<Card> cards = parseFile(path);
        for (const Card &card : cards) {
            const QString key = card.question.trimmed().toLower();
            if (!seenQuestions.contains(key)) {
                seenQuestions.insert(key);
                allCards.append(card);
            }
        }
    }

    return allCards;
}

QList<Card> CardParser::deduplicate(const QList<Card> &cards) {
    QList<Card> result;
    QSet<QString> seen;
    result.reserve(cards.size());

    for (const Card &card : cards) {
        const QString key = card.question.trimmed().toLower();
        if (!seen.contains(key)) {
            seen.insert(key);
            result.append(card);
        }
    }

    return result;
}

QJsonArray CardParser::toJsonArray(const QList<Card> &cards) {
    QJsonArray array;
    for (const Card &card : cards) {
        QJsonObject obj;
        obj.insert(QStringLiteral("question"), card.question);
        obj.insert(QStringLiteral("answer"), card.answer);
        array.append(obj);
    }
    return array;
}

QByteArray CardParser::toJson(const QList<Card> &cards, QJsonDocument::JsonFormat format) {
    const QJsonDocument doc(toJsonArray(cards));
    return doc.toJson(format);
}

bool CardParser::saveToJsonFile(const QList<Card> &cards,
                                const QString &filePath,
                                QJsonDocument::JsonFormat format) {
    const QFileInfo fileInfo(filePath);
    QDir dir = fileInfo.dir();
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return false;
    }

    const QByteArray data = toJson(cards, format);
    const qint64 written = file.write(data);
    file.close();
    return written == data.size();
}
