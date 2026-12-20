#ifndef CARDPARSER_H
#define CARDPARSER_H

#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QMetaType>
#include <QString>

struct Card {
    QString question;
    QString answer;

    bool operator==(const Card &other) const = default;
};

inline QDebug operator<<(QDebug dbg, const Card &card) {
    QDebugStateSaver saver(dbg);
    dbg.nospace() << "Card(question=" << card.question << ", answer=" << card.answer << ")";
    return dbg;
}

Q_DECLARE_METATYPE(Card)
Q_DECLARE_METATYPE(QList<Card>)

class CardParser {
public:
    CardParser() = default;

    // Parses raw markdown content into flashcards according to the spec:
    // Every '## Question' starts a card; text until next '## ' or EOF is the answer.
    // Cards with empty answers are skipped, and duplicate questions are deduplicated (case-insensitive).
    static QList<Card> parseMarkdown(const QString &content);

    // Parses a single markdown file into a list of cards.
    static QList<Card> parseFile(const QString &filePath);

    // Recursively scans a directory for *.md files using QDirIterator,
    // parses cards, and deduplicates questions (case-insensitive) across all files.
    static QList<Card> parseDirectory(const QString &folderPath);

    // Deduplicates a list of cards case-insensitively, preserving the first occurrence.
    static QList<Card> deduplicate(const QList<Card> &cards);

    // Converts cards to a QJsonArray of {"question": "...", "answer": "..."} objects.
    static QJsonArray toJsonArray(const QList<Card> &cards);

    // Converts cards to formatted JSON bytes using QJsonDocument.
    static QByteArray toJson(const QList<Card> &cards,
                             QJsonDocument::JsonFormat format = QJsonDocument::Indented);

    // Writes cards to a formatted JSON file.
    static bool saveToJsonFile(const QList<Card> &cards,
                               const QString &filePath,
                               QJsonDocument::JsonFormat format = QJsonDocument::Indented);
};

#endif // CARDPARSER_H
