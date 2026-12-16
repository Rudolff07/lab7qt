#pragma once
#include <QWidget>
class DigitFilter;
class QLineEdit;
class QPlainTextEdit;
class QLabel;

class Workshop final : public QWidget {
public:
    explicit Workshop(QWidget *parent=nullptr);
    ~Workshop() override;
    bool save();
    void reset();
    bool find(const QString &query);
protected:
    bool event(QEvent *) override;
    bool eventFilter(QObject *, QEvent *) override;
    void closeEvent(QCloseEvent *) override;
private:
    void log(const QString &s);
    void promptFind();
    DigitFilter *filter;
    QLineEdit *number, *note;
    QPlainTextEdit *journal;
    QLabel *status;
    int count=0;
};
