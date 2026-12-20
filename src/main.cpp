#include "CardParser.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QTextStream>

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("md2cards"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0.0"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Convert Markdown flashcard headings into a formatted JSON deck.")
    );
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption inputOption(
        QStringList{QStringLiteral("input"), QStringLiteral("i")},
        QStringLiteral("Path to folder containing markdown (*.md) files."),
        QStringLiteral("folder")
    );
    parser.addOption(inputOption);

    const QCommandLineOption outputOption(
        QStringList{QStringLiteral("output"), QStringLiteral("o")},
        QStringLiteral("Path to output JSON file."),
        QStringLiteral("file.json")
    );
    parser.addOption(outputOption);

    parser.process(app);

    if (!parser.isSet(inputOption) || !parser.isSet(outputOption)) {
        QTextStream(stderr) << "Error: Both --input and --output arguments are required.\n\n";
        parser.showHelp(1);
    }

    const QString inputFolder = parser.value(inputOption);
    const QString outputFile = parser.value(outputOption);

    if (!QDir(inputFolder).exists()) {
        QTextStream(stderr) << "Error: Input folder does not exist: " << inputFolder << "\n";
        return 1;
    }

    const QList<Card> cards = CardParser::parseDirectory(inputFolder);

    if (!CardParser::saveToJsonFile(cards, outputFile)) {
        QTextStream(stderr) << "Error: Failed to write output JSON to: " << outputFile << "\n";
        return 1;
    }

    QTextStream(stdout) << "Parsed " << cards.size()
                        << " card(s) and wrote to " << outputFile << "\n";
    return 0;
}
