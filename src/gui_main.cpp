#include "CardParser.h"

#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRandomGenerator>
#include <QShortcut>
#include <QTextEdit>
#include <QTextStream>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QWidget window;
    window.setWindowTitle("md2cards Study Viewer Pro");
    window.resize(740, 500);

    bool darkMode = true;
    auto applyTheme = [&]() {
        if (darkMode) {
            window.setStyleSheet(
                "QWidget { background-color: #1e1e2e; color: #cdd6f4; font-family: 'Segoe UI'; }"
                "QTextEdit, QPlainTextEdit, QLineEdit { background-color: #181825; color: #f5e0dc; border: 1px solid #45475a; border-radius: 8px; font-size: 16px; padding: 12px; }"
                "QPushButton { background-color: #313244; color: #cdd6f4; border: 1px solid #585b70; border-radius: 6px; padding: 8px 13px; font-size: 13px; }"
                "QPushButton:hover { background-color: #45475a; }"
                "QPushButton:disabled { color: #6c7086; border-color: #313244; }"
                );
        } else {
            window.setStyleSheet(
                "QTextEdit, QPlainTextEdit, QLineEdit { font-size: 16px; padding: 12px; border-radius: 8px; }"
                "QPushButton { padding: 8px 13px; font-size: 13px; }"
                );
        }
    };
    applyTheme();

    auto *layout = new QVBoxLayout(&window);

    // Top bar
    auto *topRow = new QHBoxLayout();
    auto *loadBtn = new QPushButton("Load Folder...");
    auto *addBtn = new QPushButton("+ Add Card (N)");
    auto *shuffleBtn = new QPushButton("Shuffle (S)");
    auto *resetBtn = new QPushButton("Reset Deck");
    auto *themeBtn = new QPushButton("Light/Dark");
    auto *statsLabel = new QLabel("No folder loaded");
    statsLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    addBtn->setStyleSheet("background-color: #89b4fa; color: #11111b; font-weight: bold;");

    topRow->addWidget(loadBtn);
    topRow->addWidget(addBtn);
    topRow->addWidget(shuffleBtn);
    topRow->addWidget(resetBtn);
    topRow->addWidget(themeBtn);
    topRow->addStretch();
    topRow->addWidget(statsLabel);
    layout->addLayout(topRow);

    // Markdown card display (using QTextEdit::setMarkdown)
    auto *cardBox = new QTextEdit();
    cardBox->setReadOnly(true);
    cardBox->setMarkdown(
        "### Welcome to md2cards Study Viewer\n"
        "Click **Load Folder...** to open Markdown notes, or **+ Add Card (N)** to create one right here.\n\n"
        "**Keyboard Shortcuts:**\n"
        "- `Space`: Flip card\n"
        "- `Left` / `Right`: Previous / Next\n"
        "- `1`: **Again** (re-queue card)  |  `2`: **Got It** (mark mastered)\n"
        "- `S`: Shuffle deck  |  `N`: Add new card"
        );
    layout->addWidget(cardBox);

    // Bottom navigation & self-grading bar
    auto *btnRow = new QHBoxLayout();
    auto *prevBtn = new QPushButton("< Prev");
    auto *flipBtn = new QPushButton("Show Answer (Space)");
    auto *againBtn = new QPushButton("Again (1)");
    auto *gotItBtn = new QPushButton("Got It (2)");
    auto *nextBtn = new QPushButton("Next >");

    againBtn->setStyleSheet("background-color: #f38ba8; color: #11111b; font-weight: bold;");
    gotItBtn->setStyleSheet("background-color: #a6e3a1; color: #11111b; font-weight: bold;");

    btnRow->addWidget(prevBtn);
    btnRow->addWidget(flipBtn);
    btnRow->addWidget(againBtn);
    btnRow->addWidget(gotItBtn);
    btnRow->addWidget(nextBtn);
    layout->addLayout(btnRow);

    QString currentDir;
    QList<Card> allCards;
    QList<Card> deck;
    int index = 0;
    bool showingAnswer = false;

    auto setControlsEnabled = [&](bool enabled) {
        shuffleBtn->setEnabled(enabled);
        resetBtn->setEnabled(enabled);
        flipBtn->setEnabled(enabled);
        againBtn->setEnabled(enabled);
        gotItBtn->setEnabled(enabled);
        prevBtn->setEnabled(enabled && index > 0);
        nextBtn->setEnabled(enabled && index + 1 < deck.size());
    };
    setControlsEnabled(false);

    auto refresh = [&]() {
        int mastered = allCards.size() - deck.size();
        if (allCards.isEmpty()) {
            statsLabel->setText("0 cards");
            cardBox->setMarkdown("No `## Question` flashcards found. Click **+ Add Card (N)** to create your first card!");
            setControlsEnabled(false);
            return;
        }
        if (deck.isEmpty()) {
            statsLabel->setText(QString("Mastered: %1 / %2 (Done!)").arg(mastered).arg(allCards.size()));
            cardBox->setMarkdown("### All cards mastered!\nClick **Reset Deck** to study again or **+ Add Card (N)** to add more.");
            setControlsEnabled(false);
            resetBtn->setEnabled(true);
            return;
        }
        statsLabel->setText(QString("Card %1 of %2  |  Mastered: %3/%4")
                                .arg(index + 1).arg(deck.size()).arg(mastered).arg(allCards.size()));
        const Card &c = deck[index];
        if (showingAnswer) {
            cardBox->setMarkdown(QString("### Q: %1\n\n---\n\n%2").arg(c.question, c.answer));
            flipBtn->setText("Hide Answer (Space)");
        } else {
            cardBox->setMarkdown(QString("### Q: %1").arg(c.question));
            flipBtn->setText("Show Answer (Space)");
        }
        setControlsEnabled(true);
    };

    QObject::connect(loadBtn, &QPushButton::clicked, [&]() {
        QString dir = QFileDialog::getExistingDirectory(&window, "Select Markdown Folder", currentDir.isEmpty() ? "." : currentDir);
        if (dir.isEmpty()) return;
        currentDir = dir;
        allCards = CardParser::parseDirectory(currentDir);
        deck = allCards;
        index = 0;
        showingAnswer = false;
        refresh();
    });

    QObject::connect(addBtn, &QPushButton::clicked, [&]() {
        if (currentDir.isEmpty()) {
            QString dir = QFileDialog::getExistingDirectory(&window, "Choose Folder to Save New Card", ".");
            if (dir.isEmpty()) return;
            currentDir = dir;
        }

        QDialog dlg(&window);
        dlg.setWindowTitle("Add New Flashcard");
        dlg.resize(500, 340);

        auto *dlgLayout = new QVBoxLayout(&dlg);
        dlgLayout->addWidget(new QLabel("Question (saved as ## Heading):"));
        auto *qEdit = new QLineEdit();
        qEdit->setPlaceholderText("e.g., What does QTextEdit::setMarkdown() do?");
        dlgLayout->addWidget(qEdit);

        dlgLayout->addWidget(new QLabel("Answer (supports Markdown & ```code``` blocks):"));
        auto *aEdit = new QPlainTextEdit();
        aEdit->setPlaceholderText("Write your answer here...");
        dlgLayout->addWidget(aEdit);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
        dlgLayout->addWidget(buttons);

        QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, [&]() {
            if (qEdit->text().trimmed().isEmpty() || aEdit->toPlainText().trimmed().isEmpty()) {
                QMessageBox::warning(&dlg, "Missing Fields", "Please enter both a question and an answer.");
                return;
            }
            dlg.accept();
        });
        QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

        if (dlg.exec() == QDialog::Accepted) {
            Card newCard{qEdit->text().trimmed(), aEdit->toPlainText().trimmed()};

            QString targetFile = QDir(currentDir).filePath("custom_cards.md");
            QFile file(targetFile);
            if (file.open(QIODevice::Append | QIODevice::Text)) {
                QTextStream out(&file);
                out << "\n## " << newCard.question << "\n" << newCard.answer << "\n";
                file.close();
            }

            allCards.append(newCard);
            deck.append(newCard);
            index = deck.size() - 1;
            showingAnswer = false;
            refresh();
        }
    });

    QObject::connect(shuffleBtn, &QPushButton::clicked, [&]() {
        if (deck.size() < 2) return;
        std::shuffle(deck.begin(), deck.end(), *QRandomGenerator::global());
        index = 0;
        showingAnswer = false;
        refresh();
    });

    QObject::connect(resetBtn, &QPushButton::clicked, [&]() {
        deck = allCards;
        index = 0;
        showingAnswer = false;
        refresh();
    });

    QObject::connect(themeBtn, &QPushButton::clicked, [&]() {
        darkMode = !darkMode;
        applyTheme();
    });

    QObject::connect(flipBtn, &QPushButton::clicked, [&]() {
        if (deck.isEmpty()) return;
        showingAnswer = !showingAnswer;
        refresh();
    });

    QObject::connect(prevBtn, &QPushButton::clicked, [&]() {
        if (index > 0) { --index; showingAnswer = false; refresh(); }
    });

    QObject::connect(nextBtn, &QPushButton::clicked, [&]() {
        if (index + 1 < deck.size()) { ++index; showingAnswer = false; refresh(); }
    });

    QObject::connect(againBtn, &QPushButton::clicked, [&]() {
        if (deck.isEmpty()) return;
        Card missed = deck.takeAt(index);
        deck.append(missed);
        if (index >= deck.size()) index = 0;
        showingAnswer = false;
        refresh();
    });

    QObject::connect(gotItBtn, &QPushButton::clicked, [&]() {
        if (deck.isEmpty()) return;
        deck.removeAt(index);
        if (index >= deck.size()) index = 0;
        showingAnswer = false;
        refresh();
    });

    new QShortcut(QKeySequence(Qt::Key_Space), &window, [&]() { flipBtn->click(); });
    new QShortcut(QKeySequence(Qt::Key_Left), &window, [&]() { prevBtn->click(); });
    new QShortcut(QKeySequence(Qt::Key_Right), &window, [&]() { nextBtn->click(); });
    new QShortcut(QKeySequence(Qt::Key_1), &window, [&]() { againBtn->click(); });
    new QShortcut(QKeySequence(Qt::Key_2), &window, [&]() { gotItBtn->click(); });
    new QShortcut(QKeySequence(Qt::Key_S), &window, [&]() { shuffleBtn->click(); });
    new QShortcut(QKeySequence(Qt::Key_N), &window, [&]() { addBtn->click(); });

    window.show();
    return app.exec();
}
