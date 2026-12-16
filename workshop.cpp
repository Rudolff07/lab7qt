#include "workshop.h"
#include "digitfilter.h"
#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QDebug>
#include <QFormLayout>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QShortcut>
#include <QTextStream>
#include <QVBoxLayout>

Workshop::Workshop(QWidget *parent) : QWidget(parent, Qt::Window),
    filter(new DigitFilter(this)), number(new QLineEdit(this)), note(new QLineEdit(this)),
    journal(new QPlainTextEdit(this)), status(new QLabel(this)) {
    setWindowTitle(tr("ЛР №7 · Фильтр событий"));
    resize(690, 480);
    number->setObjectName("number"); note->setObjectName("note");
    number->setPlaceholderText(tr("Например, 123"));
    journal->setObjectName("journal"); journal->setReadOnly(true);
    status->setObjectName("status");
    auto *root = new QVBoxLayout(this);
    auto *title = new QLabel(tr("<h2>Проверка цифрового ввода</h2>"));
    root->addWidget(title);
    auto *form = new QFormLayout;
    form->addRow(tr("Только цифры:"), number);
    form->addRow(tr("Обычный текст:"), note);
    root->addLayout(form);
    auto *toggle = new QCheckBox(tr("Фильтр включён"));
    toggle->setObjectName("filterToggle");
    toggle->setChecked(true);
    root->addWidget(toggle);
    number->installEventFilter(filter);
    qApp->installEventFilter(this);
    connect(toggle, &QCheckBox::toggled, this, [this](bool on) {
        if (on) number->installEventFilter(filter); else number->removeEventFilter(filter);
        log(on ? "[FILTER] установлен" : "[FILTER] снят");
    });
    connect(filter, &DigitFilter::blocked, this, [this](const QString &reason) {
        status->setText(tr("Заблокировано: %1. Всего: %2").arg(reason).arg(++count));
        log("[BLOCK] " + reason);
    });
    connect(filter, &DigitFilter::clicked, this, [this] { log("[MOUSE] Клик в цифровом поле"); });
    auto *actions = new QHBoxLayout;
    auto button = [this, actions](const QString &name, auto action) {
        auto *b = new QPushButton(name, this);
        actions->addWidget(b);
        connect(b, &QPushButton::clicked, this, action);
    };
    button(tr("Сохранить"), [this] { save(); });
    button(tr("Новая сессия"), [this] { reset(); });
    button(tr("Найти в журнале"), [this] { promptFind(); });
    actions->addStretch();
    root->addLayout(actions);
    root->addWidget(journal, 1);
    root->addWidget(status);
    auto shortcut = [this](QKeySequence::StandardKey key, auto action) {
        auto *sc = new QShortcut(QKeySequence(key), this);
        sc->setContext(Qt::ApplicationShortcut);
        connect(sc, &QShortcut::activated, this, action);
    };
    shortcut(QKeySequence::Save, [this] { if (isActiveWindow()) { log("[HOTKEY] Save"); save(); } });
    shortcut(QKeySequence::New, [this] { if (isActiveWindow()) { reset(); log("[HOTKEY] New"); } });
    log(tr("Фильтр включён. Сохранение, новая сессия и поиск работают при любом фокусе окна."));
}
Workshop::~Workshop() { qApp->removeEventFilter(this); }
void Workshop::log(const QString &s) { journal->appendPlainText(s); }
bool Workshop::save() {
    QSaveFile file("session.txt");
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        log("[SAVE] " + file.errorString()); return false;
    }
    QTextStream out(&file);
    out << "digits: " << number->text() << '\n' << "plain: " << note->text()
        << '\n' << "blocked: " << count << "\n--- journal ---\n" << journal->toPlainText() << '\n';
    out.flush();
    const bool ok = out.status() == QTextStream::Ok && file.commit();
    log(ok ? "[SAVE] session.txt" : "[SAVE] " + file.errorString());
    return ok;
}
void Workshop::reset() {
    number->clear(); note->clear(); journal->clear(); status->clear(); count=0;
    log("[NEW] Новая сессия");
}
bool Workshop::find(const QString &query) {
    if (query.isEmpty()) return false;
    const auto at = journal->toPlainText().indexOf(query, 0, Qt::CaseInsensitive);
    log(at < 0 ? "[FIND] Не найдено: " + query : "[FIND] Найдено: " + query);
    if (at < 0) return false;
    auto cursor = journal->textCursor();
    cursor.setPosition(int(at)); cursor.setPosition(int(at + query.size()), QTextCursor::KeepAnchor);
    journal->setTextCursor(cursor);
    return true;
}
void Workshop::promptFind() {
    bool ok = false;
    const auto value = QInputDialog::getText(this, tr("Поиск"), tr("Текст в журнале:"),
        QLineEdit::Normal, QString(), &ok);
    if (ok) find(value);
}
bool Workshop::event(QEvent *e) {
    if (e->type() == QEvent::WindowActivate || e->type() == QEvent::WindowDeactivate)
        qInfo() << "[EVENT]" << (e->type() == QEvent::WindowActivate ? "active" : "inactive");
    return QWidget::event(e);
}
bool Workshop::eventFilter(QObject *watched, QEvent *e) {
    if (e->type() == QEvent::KeyPress && QApplication::activeWindow() == this) {
        const auto *key = static_cast<QKeyEvent *>(e);
        if (key->matches(QKeySequence::Find)) {
            if (!key->isAutoRepeat()) { log("[HOTKEY] Find"); promptFind(); }
            return true;
        }
    }
    return QWidget::eventFilter(watched,e);
}
void Workshop::closeEvent(QCloseEvent *e) {
    const auto result = QMessageBox::question(this, tr("Выход"), tr("Сохранить сессию перед выходом?"),
        QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel, QMessageBox::Cancel);
    if (result == QMessageBox::Cancel || (result == QMessageBox::Yes && !save())) e->ignore();
    else e->accept();
}
