#pragma once

#include "word_searcher.h"
#include <QMainWindow>
#include <QMap>
#include <memory>

class QLabel;
class QLineEdit;
class QTableView;
class QPushButton;
class QSortFilterProxyModel;
class QStackedWidget;
class ResultsModel;
class JumbleView;

class MainWindow final : public QMainWindow {
public:
    MainWindow();

private:
    struct Clue {
        QString search, found, number, comment;
        bool operator==(const Clue&) const = default;
    };

    Clue clue() const;
    bool canDiscard();
    void setClue(const Clue& value);
    void save();
    void load();
    void closeEvent(QCloseEvent* event) override;
    void updateInputs();
    void showRows(
        const QString& title,
        const QStringList& rows,
        bool words = false,
        const QStringList& definitions = {});
    void lookup();
    void define();
    void regular();
    void jumble();

    std::unique_ptr<wordSearcher::WordSearcher> dictionary;
    QMap<QString, Clue> saved;
    Clue original;
    QLineEdit *search, *found, *number, *comment, *filter;
    QLabel *counts, *heading;
    QPushButton* loadButton;
    QTableView* results;
    ResultsModel* model;
    QSortFilterProxyModel* proxy;
    QStackedWidget* pages;
    JumbleView* circle;
    bool jumbleActive = false;
    bool wordResults = false;
};
