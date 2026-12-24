#include "mainwindow.h"
#include "configreader.h"

#include <QtWidgets>
#include <algorithm>
#include <cmath>
#include <format>
#include <numbers>

class ResultsModel final : public QAbstractTableModel {
public:
    using QAbstractTableModel::QAbstractTableModel;

    void setRows(const QStringList& rows, const QStringList& definitions)
    {
        Q_ASSERT(definitions.isEmpty() || definitions.size() == rows.size());
        beginResetModel();
        labels = rows;
        meanings = definitions;
        endResetModel();
    }

    int rowCount(const QModelIndex& parent = {}) const override
    {
        return parent.isValid() ? 0 : labels.size();
    }

    int columnCount(const QModelIndex& parent = {}) const override
    {
        return parent.isValid() ? 0 : (meanings.isEmpty() ? 1 : 2);
    }

    QVariant data(const QModelIndex& index, int role) const override
    {
        if (!index.isValid() || role != Qt::DisplayRole) {
            return {};
        }
        return (index.column() == 0 ? labels : meanings).at(index.row());
    }

private:
    QStringList labels, meanings;
};

namespace {
QStringList strings(const std::vector<std::string>& values)
{
    QStringList rows;
    rows.reserve(values.size());
    for (const auto& value : values) {
        rows.append(QString::fromStdString(value));
    }
    return rows;
}

class LetterValidator final : public QRegularExpressionValidator {
public:
    LetterValidator(QLineEdit* edit, const QLineEdit* source = nullptr)
        : QRegularExpressionValidator(
              QRegularExpression(source ? "[a-zA-Z./]*" : "[a-zA-Z]*"),
              edit)
        , search(source)
    {
    }

    State validate(QString& input, int& pos) const override
    {
        if (QRegularExpressionValidator::validate(input, pos) != Acceptable) {
            return Invalid;
        }
        // Also protect the slot count for paste, cut and context-menu edits.
        if (search && !search->text().isEmpty()
            && input.size() - input.count('/') != search->text().size()) {
            return Invalid;
        }
        input = input.toUpper();
        return Acceptable;
    }

private:
    const QLineEdit* search;
};

class SearchEdit : public QLineEdit {
public:
    explicit SearchEdit(const QString& hint)
    {
        setAccessibleDescription(hint);
    }

protected:
    void paintEvent(QPaintEvent* event) override
    {
        QLineEdit::paintEvent(event);
        if (!displayText().isEmpty()) {
            return;
        }

        QStyleOptionFrame frame;
        initStyleOption(&frame);
        const auto bounds = style()
                                ->subElementRect(QStyle::SE_LineEditContents, &frame, this)
                                .marginsRemoved(textMargins())
                                .adjusted(3, 0, -3, 0);
        QPainter painter(this);
        painter.setFont(QApplication::font());
        painter.setPen(palette().color(QPalette::PlaceholderText));
        const auto hint = painter.fontMetrics().elidedText(
            accessibleDescription(), Qt::ElideRight, bounds.width());
        painter.drawText(bounds, Qt::AlignLeading | Qt::AlignVCenter, hint);
    }
};

class PatternEdit final : public SearchEdit {
public:
    explicit PatternEdit(const QString& hint)
        : SearchEdit(hint)
    {
        connect(this, &QLineEdit::cursorPositionChanged, this, [this] { update(); });
        connect(this, &QLineEdit::selectionChanged, this, [this] { update(); });
    }

    bool constrained = false;

    void paintEvent(QPaintEvent* event) override
    {
        SearchEdit::paintEvent(event);
        if (!constrained || !hasFocus() || hasSelectedText() || isReadOnly()) {
            return;
        }

        // Qt pads the caret rectangle on both sides. The fixed-width font
        // gives each pattern character one cell.
        const auto caret = cursorRect();
        const int width = fontMetrics().horizontalAdvance('M');
        const auto pattern = displayText();
        const int pos = cursorPosition();
        const bool separator = pos < pattern.size() && pattern.at(pos) == '/';
        if (pos + int(separator) >= pattern.size()) {
            return;
        }
        const int x = caret.center().x() + (separator ? width : 0);
        auto color = palette().color(QPalette::Text);
        color.setAlphaF(0.35);
        QStyleOptionFrame frame;
        initStyleOption(&frame);
        QPainter painter(this);
        painter.setClipRect(style()->subElementRect(QStyle::SE_LineEditContents, &frame, this));
        painter.fillRect(x, caret.top(), width, caret.height(), color);
    }

    void focusInEvent(QFocusEvent* event) override
    {
        QLineEdit::focusInEvent(event);
        if (constrained
            && (event->reason() == Qt::TabFocusReason
                || event->reason() == Qt::BacktabFocusReason)) {
            home(false);
        }
    }

    void keyPressEvent(QKeyEvent* event) override
    {
        const int key = event->key();
        if (event->modifiers() & (Qt::ControlModifier | Qt::MetaModifier | Qt::AltModifier)) {
            return QLineEdit::keyPressEvent(event);
        }

        if (!constrained && key >= Qt::Key_0 && key <= Qt::Key_9) {
            return insert(QString(key - Qt::Key_0, '.'));
        }

        if (constrained) {
            int pos = hasSelectedText() ? selectionStart() : cursorPosition();
            if (key == Qt::Key_Backspace || key == Qt::Key_Delete) {
                if (hasSelectedText()) {
                    insert(QString(selectedText().remove('/').size(), '.'));
                    setCursorPosition(pos);
                    return;
                }
                if (key == Qt::Key_Backspace) {
                    --pos;
                }
                if (pos >= 0 && pos < text().size()) {
                    setSelection(pos, 1);
                    insert(text().at(pos) == '/' ? "" : ".");
                    setCursorPosition(pos);
                }
                return;
            }
            if (key == Qt::Key_Slash || key == Qt::Key_Space) {
                setCursorPosition(pos);
                if (key == Qt::Key_Slash) {
                    return insert("/");
                }
                return cursorForward(false);
            }
            if ((key >= Qt::Key_A && key <= Qt::Key_Z) || key == Qt::Key_Period) {
                if (pos < text().size() && text().at(pos) == '/') {
                    ++pos;
                }
                if (pos >= text().size()) {
                    return;
                }
                setSelection(pos, 1);
            }
        }
        if (key == Qt::Key_Space) {
            return insert(".");
        }
        QLineEdit::keyPressEvent(event);
    }
};
}

class JumbleView final : public QWidget {
public:
    QString letters, pattern;

    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setPen(palette().text().color());
        const int n = letters.size();
        const double radius = std::min(width(), height() - 48) * 0.4;
        QFont face = QFontDatabase::systemFont(QFontDatabase::FixedFont);
        face.setPixelSize(qBound(10, int(5 * radius / std::max(n, 1)), 32));
        painter.setFont(face);
        painter.translate(width() / 2.0, height() / 2.0 - 18);
        for (int i = 0; i < n; ++i) {
            double angle = 2 * std::numbers::pi * i / n;
            painter.drawText(
                QRectF(radius * std::sin(angle) - 24, -radius * std::cos(angle) - 24, 48, 48),
                Qt::AlignCenter,
                letters.mid(i, 1));
        }
        face.setPixelSize(16);
        face.setLetterSpacing(QFont::AbsoluteSpacing, 4);
        painter.setFont(face);
        painter.drawText(
            QRect(-width() / 2, height() / 2 - 20, width(), 32),
            Qt::AlignCenter,
            QString(pattern).replace('.', '_'));
    }
};

MainWindow::MainWindow()
{
    const std::filesystem::path dir(LUI_DATA_DIR);
    mgo::ConfigReader config((dir / "lui.yaml").string());
    const int level = config.readDouble("wordComplexityLevel", 3);
    dictionary = std::make_unique<wordSearcher::WordSearcher>(
        dir / std::format("words_{}.txt", level),
        dir / "thesaurus.txt",
        dir / "definitions.txt",
        dir / "phrases.txt");

    setWindowTitle("Lui[*] — Cryptic crossword helper");
    resize(800, 590);
    auto* central = new QWidget;
    setCentralWidget(central);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(18, 16, 18, 16);
    auto* form = new QGridLayout;
    layout->addLayout(form);
    auto field
        = [&](QString name, QLineEdit* edit, int row, int column, int span, qreal fontScale = 1.0) {
              auto* label = new QLabel(name);
              if (fontScale != 1.0) {
                  auto face = label->font();
                  face.setPointSizeF(face.pointSizeF() * fontScale);
                  label->setFont(face);
              }
              label->setBuddy(edit);
              edit->setObjectName(name);
              form->addWidget(label, row, column);
              form->addWidget(edit, row, column + 1, 1, span);
              return edit;
          };
    constexpr qreal searchFontScale = 2.0;
    search = field("Search", new SearchEdit("Word or anagram letters"), 0, 0, 1, searchFontScale);
    auto* pattern = new PatternEdit("Use . for a letter and / between words");
    found = field("Found", pattern, 1, 0, 1, searchFontScale);
    comment = field("Comment", new QLineEdit, 2, 0, 3);
    number = field("Clue", new QLineEdit, 0, 2, 1);
    number->setMaximumWidth(90);
    counts = new QLabel;
    form->addWidget(counts, 1, 2, 1, 2);
    form->setColumnStretch(1, 1);
    number->setPlaceholderText("e.g. 12A");
    auto inputFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    inputFont.setPointSizeF(inputFont.pointSizeF() * searchFontScale);
    for (auto* edit : { search, found }) {
        edit->setFont(inputFont);
        edit->setValidator(new LetterValidator(edit, edit == found ? search : nullptr));
    }
    connect(search, &QLineEdit::textChanged, this, [this, pattern](QString text) {
        pattern->constrained = !text.isEmpty();
        pattern->update();
        if (!text.isEmpty() && found->text().remove('/').size() != text.size()) {
            found->setText(QString(text.size(), '.'));
            found->home(false);
        }
    });
    for (auto* edit : { search, found, number, comment }) {
        connect(edit, &QLineEdit::textChanged, this, &MainWindow::updateInputs);
    }
    connect(search, &QLineEdit::returnPressed, found, [this] {
        found->setFocus();
        found->home(false);
    });
    connect(found, &QLineEdit::returnPressed, this, &MainWindow::lookup);

    auto* bar = new QHBoxLayout;
    layout->addLayout(bar);
    heading = new QLabel;
    auto bold = heading->font();
    bold.setBold(true);
    heading->setFont(bold);
    heading->setTextFormat(Qt::PlainText);
    heading->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    bar->addWidget(heading, 1);
    filter = new QLineEdit;
    filter->setObjectName("Filter");
    filter->setPlaceholderText("Filter results");
    filter->setClearButtonEnabled(true);
    filter->setMaximumWidth(240);
    bar->addWidget(filter);
    pages = new QStackedWidget;
    layout->addWidget(pages, 1);
    results = new QTableView;
    results->setEditTriggers(QAbstractItemView::NoEditTriggers);
    results->setWordWrap(true);
    results->setShowGrid(false);
    results->setSelectionBehavior(QAbstractItemView::SelectRows);
    results->horizontalHeader()->hide();
    results->horizontalHeader()->setStretchLastSection(true);
    results->verticalHeader()->hide();
    results->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    results->setAlternatingRowColors(true);
    results->setSelectionMode(QAbstractItemView::ExtendedSelection);
    model = new ResultsModel(this);
    proxy = new QSortFilterProxyModel(this);
    proxy->setSourceModel(model);
    proxy->setFilterKeyColumn(-1);
    results->setModel(proxy);
    pages->addWidget(results);
    circle = new JumbleView;
    pages->addWidget(circle);
    connect(filter, &QLineEdit::textChanged, this, [this](QString text) {
        QRegularExpression re(
            text.replace('.', "[a-z]").replace('/', ' '),
            QRegularExpression::CaseInsensitiveOption);
        statusBar()->showMessage(re.isValid() ? QString() : re.errorString());
        if (re.isValid()) {
            proxy->setFilterRegularExpression(re);
        }
    });
    connect(results, &QTableView::activated, this, [this](QModelIndex index) {
        if (!wordResults) {
            return;
        }
        auto word = index.siblingAtColumn(0).data().toString();
        QMessageBox box(QMessageBox::Information, word, "", QMessageBox::Ok, this);
        box.setTextFormat(Qt::PlainText);
        box.setText(strings(dictionary->definitions(word.toStdString())).join("\n\n"));
        box.exec();
    });
    auto* copy = new QShortcut(QKeySequence::Copy, results);
    copy->setContext(Qt::WidgetShortcut);
    connect(copy, &QShortcut::activated, this, [this] {
        QStringList rows;
        for (auto index : results->selectionModel()->selectedRows()) {
            QString row = index.data().toString();
            if (proxy->columnCount() == 2) {
                row += '\t' + index.siblingAtColumn(1).data().toString();
            }
            rows << row;
        }
        QApplication::clipboard()->setText(rows.join('\n'));
    });

    auto* actions = new QGridLayout;
    layout->addLayout(actions);
    auto button = [&](QString title, QString shortcut, int row, int col, auto run) {
        auto* b = new QPushButton(title);
        actions->addWidget(b, row, col);
        b->setShortcut(QKeySequence(shortcut));
        b->setToolTip(QKeySequence(shortcut).toString(QKeySequence::NativeText));
        connect(b, &QPushButton::clicked, this, run);
        return b;
    };
    button("Jumble", "Ctrl+J", 0, 0, &MainWindow::jumble);
    button("Reverse", "Ctrl+R", 0, 1, [this] {
        auto text = search->text();
        std::reverse(text.begin(), text.end());
        showRows("Reverse", { text });
    });
    button("Regular", "Ctrl+G", 0, 2, &MainWindow::regular);
    button("Thesaurus", "Ctrl+T", 0, 3, [this] {
        showRows(
            "Thesaurus",
            strings(dictionary->thesaurus(search->text().toLower().toStdString())),
            true);
    });
    button("Lookup", "Ctrl+L", 0, 4, &MainWindow::lookup);
    button("Define", "Ctrl+E", 0, 5, &MainWindow::define);
    button("New", "Ctrl+N", 1, 0, [this] {
        if (canDiscard()) {
            setClue({});
        }
    });
    button("Save", "Ctrl+S", 1, 1, &MainWindow::save);
    loadButton = button("Load", "Ctrl+O", 1, 2, &MainWindow::load);
    button("Done", "Ctrl+D", 1, 3, [this] {
        saved.remove(clue().number);
        setClue({});
    });
    button("Filter", "Ctrl+F", 1, 4, [this] {
        filter->setFocus();
        filter->selectAll();
    });
    button("Quit", "Ctrl+Q", 1, 5, [this] { close(); });
    setClue({});
}

MainWindow::Clue MainWindow::clue() const
{
    return { search->text(), found->text(), number->text().trimmed().toUpper(), comment->text() };
}

bool MainWindow::canDiscard()
{
    return clue() == original
        || QMessageBox::question(
               this,
               "Unsaved clue",
               "Discard the current changes?",
               QMessageBox::Discard | QMessageBox::Cancel,
               QMessageBox::Cancel)
        == QMessageBox::Discard;
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (!saved.isEmpty()) {
        if (QMessageBox::question(
                this,
                "End session",
                "Quit and discard all session clues and current edits?",
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No)
            == QMessageBox::Yes) {
            return;
        }
    } else if (canDiscard()) {
        return;
    }
    event->ignore();
}

void MainWindow::setClue(const Clue& value)
{
    original = value;
    search->setText(value.search);
    found->setText(value.found);
    number->setText(value.number);
    comment->setText(value.comment);
    showRows("Results", {});
    updateInputs();
    search->setFocus();
}

void MainWindow::updateInputs()
{
    setWindowModified(clue() != original);
    loadButton->setEnabled(!saved.isEmpty());
    auto pattern = found->text().remove('/');
    counts->setText(
        QString("%1 of %2 found").arg(pattern.size() - pattern.count('.')).arg(pattern.size()));
    if (sender() == search || sender() == found) {
        if (jumbleActive) {
            jumble();
        } else if (wordResults) {
            showRows("Results", {});
        }
    }
}

void MainWindow::save()
{
    auto value = clue();
    if (value.number.isEmpty()) {
        number->setFocus();
        statusBar()->showMessage("Enter a clue number to save.", 4000);
        return;
    }
    saved[value.number] = original = value;
    updateInputs();
    statusBar()->showMessage("Saved " + value.number + " for this session.", 4000);
}

void MainWindow::load()
{
    QStringList labels;
    for (const auto& value : saved) {
        labels << QStringList { value.number, value.search, value.found, value.comment }.join(
            "   ");
    }
    auto selected
        = QInputDialog::getItem(this, "Load clue", "Saved this session", labels, 0, false);
    int index = labels.indexOf(selected);
    if (index >= 0 && canDiscard()) {
        setClue(saved.values().at(index));
    }
}

void MainWindow::showRows(
    const QString& title,
    const QStringList& rows,
    bool words,
    const QStringList& definitions)
{
    jumbleActive = false;
    pages->setCurrentWidget(results);
    wordResults = words && !rows.isEmpty();
    filter->clear();
    filter->setEnabled(wordResults);
    model->setRows(rows, definitions);
    if (!definitions.isEmpty()) {
        results->resizeColumnToContents(0);
    }
    results->scrollToTop();
    heading->setText(
        words ? title + (rows.isEmpty() ? " — No matches" : QString(" (%1)").arg(rows.size()))
              : title);
    statusBar()->showMessage(wordResults ? "Double-click a word for its full definition." : "");
}

void MainWindow::lookup()
{
    auto pattern = found->text().toLower();
    auto letters = search->text().toLower();
    if (pattern.isEmpty() || pattern.startsWith('/') || pattern.endsWith('/')
        || pattern.contains("//")
        || (!letters.isEmpty() && pattern.size() - pattern.count('/') != letters.size())) {
        statusBar()->showMessage("Check the answer length and word separators.");
        found->setFocus();
        return;
    }
    if (QMessageBox::question(this, "Lookup", "Reveal possible answers?") != QMessageBox::Yes) {
        return;
    }
    showRows(
        "Matches", strings(dictionary->lookup(pattern.toStdString(), letters.toStdString())), true);
}

void MainWindow::define()
{
    QStringList words;
    if (wordResults) {
        for (int i = 0; i < proxy->rowCount(); ++i) {
            words << proxy->index(i, 0).data().toString();
        }
    } else if (!search->text().isEmpty()) {
        words << search->text().toLower();
    }
    QStringList definitions;
    for (const auto& word : std::as_const(words)) {
        definitions << QString::fromStdString(dictionary->definitionSummary(word.toStdString()));
    }
    showRows("Definitions", words, true, definitions);
}

void MainWindow::regular()
{
    QStringList rows;
    auto text = search->text();
    for (auto direction : { "Forward", "Reversed" }) {
        for (int step : { 2, 3 }) {
            for (int start = 0; start < step; ++start) {
                QString part;
                for (int i = start; i < text.size(); i += step) {
                    part += text[i];
                }
                if (!part.isEmpty()) {
                    rows << QString("%1 · every %2 from %3     %4  (%5)")
                                .arg(direction)
                                .arg(step)
                                .arg(start + 1)
                                .arg(part)
                                .arg(part.size());
                }
            }
        }
        std::reverse(text.begin(), text.end());
    }
    showRows("Regular letters", rows);
}

void MainWindow::jumble()
{
    auto remaining = search->text().toUpper();
    circle->pattern = found->text().toUpper();
    for (auto ch : std::as_const(circle->pattern)) {
        if (ch == '.' || ch == '/') {
            continue;
        }
        auto pos = remaining.indexOf(ch);
        if (pos < 0) {
            showRows(
                "Check found letters",
                { "The search letters do not contain enough of " + QString(ch) });
            jumbleActive = true;
            return;
        }
        remaining.remove(pos, 1);
    }
    std::shuffle(remaining.begin(), remaining.end(), *QRandomGenerator::global());
    circle->letters = remaining;
    filter->clear();
    filter->setEnabled(false);
    jumbleActive = true;
    wordResults = false;
    heading->setText(QString("Jumble · %1 remaining").arg(remaining.size()));
    pages->setCurrentWidget(circle);
    circle->update();
    statusBar()->showMessage("Choose Jumble again to shuffle.");
}
