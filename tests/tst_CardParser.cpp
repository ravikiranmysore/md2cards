#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QTextStream>

#include "CardParser.h"

class tst_CardParser : public QObject {
    Q_OBJECT

private slots:
    void testBasicParsing_data();
    void testBasicParsing();

    void testHeadingAndAnswerBoundaries_data();
    void testHeadingAndAnswerBoundaries();

    void testTrimming_data();
    void testTrimming();

    void testEmptyAnswerSkipping_data();
    void testEmptyAnswerSkipping();

    void testDeduplication_data();
    void testDeduplication();

    void testJsonSerialization_data();
    void testJsonSerialization();

    void testDirectoryScan();
    void testSaveToJsonFile();
};

void tst_CardParser::testBasicParsing_data() {
    QTest::addColumn<QString>("markdown");
    QTest::addColumn<QStringList>("expectedQuestions");
    QTest::addColumn<QStringList>("expectedAnswers");

    QTest::newRow("single_card")
        << QStringLiteral("## What is Qt?\nQt is a cross-platform C++ application framework.")
        << QStringList{QStringLiteral("What is Qt?")}
        << QStringList{QStringLiteral("Qt is a cross-platform C++ application framework.")};

    QTest::newRow("multiple_cards")
        << QStringLiteral("## Question 1\nAnswer 1\n\n## Question 2\nAnswer 2\n\n## Question 3\nAnswer 3")
        << QStringList{QStringLiteral("Question 1"), QStringLiteral("Question 2"), QStringLiteral("Question 3")}
        << QStringList{QStringLiteral("Answer 1"), QStringLiteral("Answer 2"), QStringLiteral("Answer 3")};

    QTest::newRow("multiline_answer")
        << QStringLiteral("## C++20 Features\nConcepts\nRanges\nCoroutines\nModules")
        << QStringList{QStringLiteral("C++20 Features")}
        << QStringList{QStringLiteral("Concepts\nRanges\nCoroutines\nModules")};

    QTest::newRow("empty_content")
        << QStringLiteral("")
        << QStringList{}
        << QStringList{};

    QTest::newRow("plain_text_without_headings")
        << QStringLiteral("This is just regular text.\nNo flashcards here.")
        << QStringList{}
        << QStringList{};

    QTest::newRow("crlf_line_endings")
        << QStringLiteral("## Windows Line Ending\r\nAnswer with CRLF line ending\r\n## Second CRLF\r\nSecond Answer")
        << QStringList{QStringLiteral("Windows Line Ending"), QStringLiteral("Second CRLF")}
        << QStringList{QStringLiteral("Answer with CRLF line ending"), QStringLiteral("Second Answer")};
}

void tst_CardParser::testBasicParsing() {
    QFETCH(QString, markdown);
    QFETCH(QStringList, expectedQuestions);
    QFETCH(QStringList, expectedAnswers);

    const QList<Card> cards = CardParser::parseMarkdown(markdown);
    QCOMPARE(cards.size(), expectedQuestions.size());
    for (qsizetype i = 0; i < cards.size(); ++i) {
        QCOMPARE(cards.at(i).question, expectedQuestions.at(i));
        QCOMPARE(cards.at(i).answer, expectedAnswers.at(i));
    }
}

void tst_CardParser::testHeadingAndAnswerBoundaries_data() {
    QTest::addColumn<QString>("markdown");
    QTest::addColumn<QStringList>("expectedQuestions");
    QTest::addColumn<QStringList>("expectedAnswers");

    QTest::newRow("subheadings_inside_answer")
        << QStringLiteral(
               "## Design Patterns\n"
               "Here are categories:\n"
               "### Creational\n"
               "- Factory\n"
               "### Structural\n"
               "- Adapter"
           )
        << QStringList{QStringLiteral("Design Patterns")}
        << QStringList{QStringLiteral(
               "Here are categories:\n"
               "### Creational\n"
               "- Factory\n"
               "### Structural\n"
               "- Adapter"
           )};

    QTest::newRow("leading_text_and_h1_ignored")
        << QStringLiteral(
               "# Flashcard Deck: Computer Science\n"
               "Author: Dev\n"
               "Created: 2026\n\n"
               "## What is a Thread?\n"
               "A basic unit of CPU utilization."
           )
        << QStringList{QStringLiteral("What is a Thread?")}
        << QStringList{QStringLiteral("A basic unit of CPU utilization.")};

    QTest::newRow("card_at_eof_without_trailing_newline")
        << QStringLiteral("## Last Card\nThis card ends right at EOF")
        << QStringList{QStringLiteral("Last Card")}
        << QStringList{QStringLiteral("This card ends right at EOF")};

    QTest::newRow("tab_after_hashes")
        << QStringLiteral("##\tTabbed Heading\nAnswer text for tabbed heading")
        << QStringList{QStringLiteral("Tabbed Heading")}
        << QStringList{QStringLiteral("Answer text for tabbed heading")};
}

void tst_CardParser::testHeadingAndAnswerBoundaries() {
    QFETCH(QString, markdown);
    QFETCH(QStringList, expectedQuestions);
    QFETCH(QStringList, expectedAnswers);

    const QList<Card> cards = CardParser::parseMarkdown(markdown);
    QCOMPARE(cards.size(), expectedQuestions.size());
    for (qsizetype i = 0; i < cards.size(); ++i) {
        QCOMPARE(cards.at(i).question, expectedQuestions.at(i));
        QCOMPARE(cards.at(i).answer, expectedAnswers.at(i));
    }
}

void tst_CardParser::testTrimming_data() {
    QTest::addColumn<QString>("markdown");
    QTest::addColumn<QString>("expectedQuestion");
    QTest::addColumn<QString>("expectedAnswer");

    QTest::newRow("leading_and_trailing_blank_lines")
        << QStringLiteral("## Question 1\n\n\nAnswer paragraph\n\n\n")
        << QStringLiteral("Question 1")
        << QStringLiteral("Answer paragraph");

    QTest::newRow("whitespace_around_heading_text")
        << QStringLiteral("##    Padded Question Title    \nAnswer")
        << QStringLiteral("Padded Question Title")
        << QStringLiteral("Answer");

    QTest::newRow("leading_and_trailing_spaces_tabs_in_answer")
        << QStringLiteral("## Trimming Spaces\n  \t  \nAnswer on single line\n \t  ")
        << QStringLiteral("Trimming Spaces")
        << QStringLiteral("Answer on single line");

    QTest::newRow("internal_blank_lines_preserved")
        << QStringLiteral("## Architecture\nPart 1: Overview\n\nPart 2: Implementation\n\nPart 3: Conclusion")
        << QStringLiteral("Architecture")
        << QStringLiteral("Part 1: Overview\n\nPart 2: Implementation\n\nPart 3: Conclusion");
}

void tst_CardParser::testTrimming() {
    QFETCH(QString, markdown);
    QFETCH(QString, expectedQuestion);
    QFETCH(QString, expectedAnswer);

    const QList<Card> cards = CardParser::parseMarkdown(markdown);
    QCOMPARE(cards.size(), 1);
    QCOMPARE(cards.first().question, expectedQuestion);
    QCOMPARE(cards.first().answer, expectedAnswer);
}

void tst_CardParser::testEmptyAnswerSkipping_data() {
    QTest::addColumn<QString>("markdown");
    QTest::addColumn<QStringList>("expectedQuestions");
    QTest::addColumn<QStringList>("expectedAnswers");

    QTest::newRow("consecutive_empty_headings")
        << QStringLiteral("## Empty 1\n## Empty 2\n## Valid Question\nValid answer")
        << QStringList{QStringLiteral("Valid Question")}
        << QStringList{QStringLiteral("Valid answer")};

    QTest::newRow("whitespace_only_answer")
        << QStringLiteral("## Whitespace Only\n   \n\t  \n\n## Valid\nAnswer")
        << QStringList{QStringLiteral("Valid")}
        << QStringList{QStringLiteral("Answer")};

    QTest::newRow("heading_at_eof_without_answer")
        << QStringLiteral("## Valid Question\nValid answer\n## Empty at EOF")
        << QStringList{QStringLiteral("Valid Question")}
        << QStringList{QStringLiteral("Valid answer")};

    QTest::newRow("all_headings_empty")
        << QStringLiteral("## Empty 1\n## Empty 2\n   \n## Empty 3\n")
        << QStringList{}
        << QStringList{};

    QTest::newRow("heading_with_empty_title")
        << QStringLiteral("##  \nSome answer\n## Valid Question\nValid answer")
        << QStringList{QStringLiteral("Valid Question")}
        << QStringList{QStringLiteral("Valid answer")};
}

void tst_CardParser::testEmptyAnswerSkipping() {
    QFETCH(QString, markdown);
    QFETCH(QStringList, expectedQuestions);
    QFETCH(QStringList, expectedAnswers);

    const QList<Card> cards = CardParser::parseMarkdown(markdown);
    QCOMPARE(cards.size(), expectedQuestions.size());
    for (qsizetype i = 0; i < cards.size(); ++i) {
        QCOMPARE(cards.at(i).question, expectedQuestions.at(i));
        QCOMPARE(cards.at(i).answer, expectedAnswers.at(i));
    }
}

void tst_CardParser::testDeduplication_data() {
    QTest::addColumn<QString>("markdown");
    QTest::addColumn<QStringList>("expectedQuestions");
    QTest::addColumn<QStringList>("expectedAnswers");

    QTest::newRow("exact_duplicate_question")
        << QStringLiteral("## What is Qt?\nFirst answer\n## What is Qt?\nSecond duplicate answer")
        << QStringList{QStringLiteral("What is Qt?")}
        << QStringList{QStringLiteral("First answer")};

    QTest::newRow("case_insensitive_duplicate")
        << QStringLiteral(
               "## Capital of France\nParis\n"
               "## capital of france\nDuplicate lowercase\n"
               "## CAPITAL OF FRANCE\nDuplicate uppercase"
           )
        << QStringList{QStringLiteral("Capital of France")}
        << QStringList{QStringLiteral("Paris")};

    QTest::newRow("first_empty_second_valid")
        << QStringLiteral(
               "## What is RAII?\n"
               "## what is raii?\n"
               "Resource Acquisition Is Initialization."
           )
        << QStringList{QStringLiteral("what is raii?")}
        << QStringList{QStringLiteral("Resource Acquisition Is Initialization.")};

    QTest::newRow("duplicate_with_differing_whitespace")
        << QStringLiteral(
               "## What is C++?  \nFirst answer\n"
               "##   What is C++?\nSecond answer"
           )
        << QStringList{QStringLiteral("What is C++?")}
        << QStringList{QStringLiteral("First answer")};

    QTest::newRow("distinct_questions_same_answer")
        << QStringLiteral("## Question A\nSame Answer\n## Question B\nSame Answer")
        << QStringList{QStringLiteral("Question A"), QStringLiteral("Question B")}
        << QStringList{QStringLiteral("Same Answer"), QStringLiteral("Same Answer")};
}

void tst_CardParser::testDeduplication() {
    QFETCH(QString, markdown);
    QFETCH(QStringList, expectedQuestions);
    QFETCH(QStringList, expectedAnswers);

    const QList<Card> cards = CardParser::parseMarkdown(markdown);
    QCOMPARE(cards.size(), expectedQuestions.size());
    for (qsizetype i = 0; i < cards.size(); ++i) {
        QCOMPARE(cards.at(i).question, expectedQuestions.at(i));
        QCOMPARE(cards.at(i).answer, expectedAnswers.at(i));
    }
}

void tst_CardParser::testJsonSerialization_data() {
    QTest::addColumn<QList<Card>>("cards");
    QTest::addColumn<int>("expectedCount");

    QTest::newRow("empty_cards_list")
        << QList<Card>{}
        << 0;

    QTest::newRow("single_card")
        << QList<Card>{Card{QStringLiteral("Question 1"), QStringLiteral("Answer 1")}}
        << 1;

    QTest::newRow("multiple_cards_with_special_characters")
        << QList<Card>{
               Card{QStringLiteral("What is \"JSON\"?"), QStringLiteral("JavaScript Object Notation")},
               Card{QStringLiteral("Unicode & Emojis"), QStringLiteral("Supports café, naïve, and 🚀 rocket!")},
               Card{QStringLiteral("Escapes"), QStringLiteral("Path: C:\\tools\\qt\nLine 2\tTabbed")}
           }
        << 3;
}

void tst_CardParser::testJsonSerialization() {
    QFETCH(QList<Card>, cards);
    QFETCH(int, expectedCount);

    const QJsonArray array = CardParser::toJsonArray(cards);
    QCOMPARE(array.size(), expectedCount);

    const QByteArray jsonBytes = CardParser::toJson(cards);
    QVERIFY(!jsonBytes.isEmpty());

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(jsonBytes, &parseError);
    QCOMPARE(parseError.error, QJsonParseError::NoError);
    QVERIFY(doc.isArray());

    const QJsonArray parsedArray = doc.array();
    QCOMPARE(parsedArray.size(), expectedCount);

    for (int i = 0; i < expectedCount; ++i) {
        const QJsonObject obj = parsedArray.at(i).toObject();
        QCOMPARE(obj.value(QStringLiteral("question")).toString(), cards.at(i).question);
        QCOMPARE(obj.value(QStringLiteral("answer")).toString(), cards.at(i).answer);
    }
}

void tst_CardParser::testDirectoryScan() {
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString rootPath = tempDir.path();

    // Create nested subdirectories
    QDir dir(rootPath);
    QVERIFY(dir.mkpath(QStringLiteral("sub1/sub2")));
    QVERIFY(dir.mkpath(QStringLiteral("sub3")));

    // Write markdown file in root
    {
        QFile file(rootPath + QStringLiteral("/root.md"));
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream out(&file);
        out << "## Root Question\nRoot Answer\n\n## Shared Question\nAnswer from root\n";
    }

    // Write markdown file in sub1
    {
        QFile file(rootPath + QStringLiteral("/sub1/notes.md"));
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream out(&file);
        out << "## Sub1 Question\nSub1 Answer\n";
    }

    // Write markdown file in sub1/sub2 containing a case-insensitive duplicate of Shared Question
    {
        QFile file(rootPath + QStringLiteral("/sub1/sub2/nested.md"));
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream out(&file);
        out << "## SHARED QUESTION\nIgnored duplicate answer\n\n## Nested Question\nNested Answer\n";
    }

    // Write a non-markdown file (should be ignored)
    {
        QFile file(rootPath + QStringLiteral("/sub3/ignored.txt"));
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream out(&file);
        out << "## Ignored Question\nIgnored Answer\n";
    }

    // Parse directory recursively
    const QList<Card> cards = CardParser::parseDirectory(rootPath);

    // Expected cards: Root Question, Shared Question, Sub1 Question, Nested Question
    // Ignored: ignored.txt, and SHARED QUESTION duplicate
    QCOMPARE(cards.size(), 4);

    QStringList questions;
    for (const Card &card : cards) {
        questions.append(card.question.toLower());
    }

    QVERIFY(questions.contains(QStringLiteral("root question")));
    QVERIFY(questions.contains(QStringLiteral("shared question")));
    QVERIFY(questions.contains(QStringLiteral("sub1 question")));
    QVERIFY(questions.contains(QStringLiteral("nested question")));
    QVERIFY(!questions.contains(QStringLiteral("ignored question")));

    // Test non-existent directory returns empty
    const QList<Card> emptyCards = CardParser::parseDirectory(rootPath + QStringLiteral("/non_existent_path"));
    QVERIFY(emptyCards.isEmpty());
}

void tst_CardParser::testSaveToJsonFile() {
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString outputPath = tempDir.path() + QStringLiteral("/nested/output/cards.json");

    const QList<Card> cards{
        Card{QStringLiteral("What is Qt?"), QStringLiteral("A C++ application framework.")},
        Card{QStringLiteral("What is QTest?"), QStringLiteral("A unit testing framework in Qt.")}
    };

    const bool saved = CardParser::saveToJsonFile(cards, outputPath);
    QVERIFY(saved);

    QFile file(outputPath);
    QVERIFY(file.exists());
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));

    const QByteArray data = file.readAll();
    QVERIFY(!data.isEmpty());

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    QCOMPARE(parseError.error, QJsonParseError::NoError);
    QVERIFY(doc.isArray());

    const QJsonArray array = doc.array();
    QCOMPARE(array.size(), 2);
    QCOMPARE(array.at(0).toObject().value(QStringLiteral("question")).toString(), QStringLiteral("What is Qt?"));
    QCOMPARE(array.at(0).toObject().value(QStringLiteral("answer")).toString(), QStringLiteral("A C++ application framework."));
    QCOMPARE(array.at(1).toObject().value(QStringLiteral("question")).toString(), QStringLiteral("What is QTest?"));
    QCOMPARE(array.at(1).toObject().value(QStringLiteral("answer")).toString(), QStringLiteral("A unit testing framework in Qt."));
}

QTEST_MAIN(tst_CardParser)
#include "tst_CardParser.moc"
