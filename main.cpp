#include "workshop.h"
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QFile>
#include <QKeyEvent>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QTemporaryDir>
#include <QDir>
#include <QDebug>

static void key(QLineEdit *edit, int code, const QString &t={}, Qt::KeyboardModifiers m=Qt::NoModifier) {
    QKeyEvent e(QEvent::KeyPress,code,m,t); QApplication::sendEvent(edit,&e);
}
static bool smoke(Workshop &window, const QString &screenshot) {
    auto *number=window.findChild<QLineEdit*>("number");
    const auto *journal=window.findChild<QPlainTextEdit*>("journal");
    auto *toggle=window.findChild<QCheckBox*>("filterToggle");
    for (QChar ch : QStringLiteral("abc123")) key(number,ch.toUpper().unicode(),QString(ch));
    if (number->text()!="123") return false;
    key(number,Qt::Key_Left); key(number,Qt::Key_Backspace);
    if (number->text()!="13") return false;
    const auto paste=QKeySequence(QKeySequence::Paste)[0];
    QApplication::clipboard()->setText("bad");
    key(number,paste.key(),QString(),paste.keyboardModifiers());
    if (number->text()!="13") return false;
    QApplication::clipboard()->setText("42");
    key(number,paste.key(),QString(),paste.keyboardModifiers());
    if (number->text()!="1423") return false;
    QContextMenuEvent menu(QContextMenuEvent::Mouse,QPoint(0,0),QPoint(0,0)); QApplication::sendEvent(number,&menu);
    toggle->setChecked(false); key(number,Qt::Key_A,"a");
    if (!number->text().contains("a")) return false;
    toggle->setChecked(true);
    const auto snapshot=number->text(); key(number,Qt::Key_B,"b");
    if (snapshot != number->text() || !journal->toPlainText().contains("[BLOCK]")) return false;
    if (!window.find("[BLOCK]") || window.find("unfindable-text")) return false;
    const auto old=QDir::currentPath(); QTemporaryDir tmp;
    if (!tmp.isValid() || !QDir::setCurrent(tmp.path())) return false;
    const bool saved=window.save() && QFile::exists("session.txt");
    QDir::setCurrent(old);
    if (!saved) return false;
    window.reset();
    for (QChar ch : QStringLiteral("ab123")) key(number,ch.toUpper().unicode(),QString(ch));
    qApp->processEvents();
    if (!screenshot.isEmpty() && !window.grab().save(screenshot)) return false;
    return number->text()=="123";
}
int main(int argc, char **argv) {
    QApplication app(argc,argv); Workshop window; window.show();
    const auto args=app.arguments();
    if (args.contains("--smoke")) {
        const bool ok=smoke(window,args.value(args.indexOf("--smoke")+1));
        qInfo() << (ok ? "lab07 smoke PASS" : "lab07 smoke FAIL");
        return ok ? 0 : 1;
    }
    return app.exec();
}
