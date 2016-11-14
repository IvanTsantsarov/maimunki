#include <QSettings>
#include <QTime>
#include <QMessageBox>
#include "dialogcode.h"
#include "ui_dialogcode.h"

DialogCode::DialogCode(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogCode)
{
    ui->setupUi(this);
}

DialogCode::~DialogCode()
{
    delete ui;
}

void DialogCode::on_buttonBox_accepted()
{
    CODE_TYPE answer = ui->editInput->text().toUInt();
    if( generate(mCode) != answer )
    {
        QMessageBox::critical(this, "Невалиден код", "Въвели сте невалиден код за активиране на Маймунки. Моля, свържете се с дистрибутора на софтуера!");
        close();
        return;
    }

    mResult = true;
    QSettings s("settings.txt");
    s.setValue("answer", answer);
    close();
}

bool DialogCode::test()
{
    QSettings s("settings.txt");
    CODE_TYPE code = s.value("code").toULongLong();
    CODE_TYPE answer = s.value("answer").toULongLong();

    if( code == 0)
    {
        code = generateRandom();
        s.setValue("code", code);
    }else
    if( generate(code) == answer)
        return true;

    mCode = code;
    ui->editCode->setText(QString("%1").arg(code));
    exec();

    return mResult;
}

CODE_TYPE DialogCode::generate(CODE_TYPE code)
{
    char c[4];

    char shift = 0;
    for( CODE_TYPE i = 0; i < CODE_TYPE_SIZE; i ++)
    {
        c[i] = (code >> shift) & 0xFF;
        shift += 8;
    }

    for( CODE_TYPE i = 0; i < CODE_TYPE_SIZE; i ++)
        c[i] += 7;


    CODE_TYPE result = 0;
    shift = 0;
    for( CODE_TYPE i = 0; i < CODE_TYPE_SIZE; i ++)
    {
        result |= c[i] >> shift;
        shift += 8;
    }


    return result;
}

CODE_TYPE DialogCode::generateRandom()
{
    qsrand((uint)QTime::currentTime().msec());

    CODE_TYPE result = 0;
    int shift = 0;
    for( CODE_TYPE i = 0; i < CODE_TYPE_SIZE; i ++)
    {
        result |= ((CODE_TYPE)(qrand() % 255)) << shift;
        shift += 8;
    }

    return result;
}
