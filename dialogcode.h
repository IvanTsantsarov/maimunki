#ifndef DIALOGCODE_H
#define DIALOGCODE_H

#include <QDialog>

#define CODE_TYPE quint32
#define CODE_TYPE_SIZE sizeof(CODE_TYPE)

namespace Ui {
class DialogCode;
}

class DialogCode : public QDialog
{
    Q_OBJECT

    bool mResult = false;
    CODE_TYPE mCode = 0;
    CODE_TYPE mAnswer = 0;

public:
    explicit DialogCode(QWidget *parent = 0);
    ~DialogCode();

    bool test();
    static CODE_TYPE generate(CODE_TYPE code);
    static CODE_TYPE generateRandom();


private slots:
    void on_buttonBox_accepted();


private:
    Ui::DialogCode *ui;
};

#endif // DIALOGCODE_H
