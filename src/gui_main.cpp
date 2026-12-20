#include "CardParser.h"

#include <QApplication>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QWidget>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QWidget window;
    window.setWindowTitle("md2cards Study Viewer");
    window.resize(620, 420);

    auto *layout = new QVBoxLayout(&window);

    auto *topRow = new QHBoxLayout();
    auto *loadBtn = new QPushButton("Load Markdown Folder...");
    auto *counterLabel = new QLabel("No folder loaded");
    counterLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    topRow->addWidget(loadBtn);
    topRow->addWidget(counterLabel);
    layout->addLayout(topRow);

    auto *cardBox = new QTextEdit();
    cardBox->setReadOnly(true);
    cardBox->setStyleSheet("font-size: 16px; padding: 12px;");
    cardBox->setPlainText("Click 'Load Markdown Folder...' and pick your notes folder.");
    layout->addWidget(cardBox);

    auto *btnRow = new QHBoxLayout();
    auto *prevBtn = new QPushButton("Previous");
    auto *flipBtn = new QPushButton("Show Answer");
    auto *nextBtn = new QPushButton("Next");
    prevBtn->setEnabled(false);
    flipBtn->setEnabled(false);
    nextBtn->setEnabled(false);
    btnRow->addWidget(prevBtn);
    btnRow->addWidget(flipBtn);
    btnRow->addWidget(nextBtn);
    layout->addLayout(btnRow);

    QList<Card> cards;
    int index = 0;
    bool showingAnswer = false;

    auto refresh = [&]() {
        if (cards.isEmpty()) {
            counterLabel->setText("0 cards");
            cardBox->setPlainText("No '## Question' flashcards found in that folder.");
            prevBtn->setEnabled(false);
            flipBtn->setEnabled(false);
            nextBtn->setEnabled(false);
            return;
        }
        counterLabel->setText(QString("Card %1 of %2").arg(index + 1).arg(cards.size()));
        const Card &c = cards[index];
        if (showingAnswer) {
            cardBox->setPlainText("Q: " + c.question + "\n\n---\n\nA: " + c.answer);
            flipBtn->setText("Hide Answer");
        } else {
            cardBox->setPlainText("Q: " + c.question);
            flipBtn->setText("Show Answer");
        }
        prevBtn->setEnabled(index > 0);
        flipBtn->setEnabled(true);
        nextBtn->setEnabled(index + 1 < cards.size());
    };

    QObject::connect(loadBtn, &QPushButton::clicked, [&]() {
        QString dir = QFileDialog::getExistingDirectory(&window, "Select Markdown Folder", ".");
        if (dir.isEmpty()) return;
        cards = CardParser::parseDirectory(dir);
        index = 0;
        showingAnswer = false;
        refresh();
    });

    QObject::connect(flipBtn, &QPushButton::clicked, [&]() {
        showingAnswer = !showingAnswer;
        refresh();
    });

    QObject::connect(prevBtn, &QPushButton::clicked, [&]() {
        if (index > 0) { --index; showingAnswer = false; refresh(); }
    });

    QObject::connect(nextBtn, &QPushButton::clicked, [&]() {
        if (index + 1 < cards.size()) { ++index; showingAnswer = false; refresh(); }
    });

    window.show();
    return app.exec();
}