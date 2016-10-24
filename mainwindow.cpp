#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QCloseEvent>
#include <QSettings>
#include "mainwindow.h"
#include "ui_mainwindow.h"


MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    mIconSysTray(this),
    ui(new Ui::MainWindow)
{
    mIsCloseFromMenu = false;
    ui->setupUi(this);

    QSettings s("settings.txt");
    mDirStr = s.value("dir").toString();
    ui->editDir->setText(mDirStr);

    if( !mDirStr.isEmpty())
        mChanger.addPath(mDirStr);

    connect(&mIconSysTray, SIGNAL(activated(QSystemTrayIcon::ActivationReason)), this, SLOT(on_iconSysTray_clicked(QSystemTrayIcon::ActivationReason)) );
    connect(&mChanger, SIGNAL(fileChanged(const QString &)), this, SLOT(on_File_Changed(const QString &)) );
    connect(&mChanger, SIGNAL(directoryChanged(const QString &)), this, SLOT(on_Dir_Changed(const QString &)) );

    mIconSysTray.setIcon(QIcon(":/icon.png"));
    mIconSysTray.show();
    mIconSysTray.showMessage("Здрасти", QString("Авто-конвертора \"Маймунки\" работи в директория\n%1").arg(mDirStr));
    mIconSysTray.setContextMenu(ui->menu);
}

MainWindow::~MainWindow()
{
    disconnect( this, SLOT(on_iconSysTray_clicked(QSystemTrayIcon::ActivationReason)) );
    disconnect( this, SLOT(on_File_Changed(const QString &)) );
    disconnect( this, SLOT(on_Dir_Changed(const QString &)) );

    mIconSysTray.deleteLater();
    delete ui;
}


void MainWindow::closeEvent(QCloseEvent *event)
{
    if( mIsCloseFromMenu )
    {
        // , QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes
        bool isYes = QMessageBox::question(this, "Изход от Маймунки?",
                                           "Честно ли искате да деактивирате автоматичния супер хипер мега конвертор?",
                                           "Не бе, шегувах се", "Да, наистина!" ) == 1;
        event->setAccepted(isYes);
    }else
    {
        setVisible(false);
        event->setAccepted(false);
    }

    mIsCloseFromMenu = false;
}


void MainWindow::on_btnChooseDir_clicked()
{
    QString result = QFileDialog::getExistingDirectory(this, "Изберете директория, в която експортирате TXT файлове", mDirStr);
    if( result.isEmpty() )
        return;

    if( QDir(mDirStr) == QDir(result))
        return;

    mChanger.removePath(mDirStr);

    mDirStr = result;
    ui->editDir->setText(mDirStr);
    QSettings s("settings.txt");
    s.setValue("dir", mDirStr);

    mChanger.addPath(mDirStr);
}

void MainWindow::on_iconSysTray_clicked(QSystemTrayIcon::ActivationReason reason)
{
    if( reason == QSystemTrayIcon::Trigger)
    {
        show();
        setFocus();
    }
}

void MainWindow::on_Settings_triggered()
{
    show();
}

void MainWindow::on_Exit_triggered()
{
    mIsCloseFromMenu = true;
    close();
}

void MainWindow::on_File_Changed(const QString &path)
{
    convert(path);
}

void MainWindow::on_Dir_Changed(const QString &path)
{
    convert(path);
}

bool MainWindow::convert(const QString &path)
{
    QFileInfo fi(path);
    if( !fi.exists())
    {
        return false;
    }

    if( fi.suffix().toUpper() != "TXT" )
    {
        mIconSysTray.showMessage( fi.baseName(), QString("Файлът не е с txt разширение!"), QSystemTrayIcon::Critical);
        return false;
    }

    if( !fi.isReadable() )
    {
        mIconSysTray.showMessage( fi.baseName(), QString("Файлът е забранен за четене!"), QSystemTrayIcon::Critical);
        return false;
    }

    QFile f(path);
    if( !f.open(QIODevice::ReadOnly) )
    {
        mIconSysTray.showMessage( fi.baseName(), QString("Файлът не може да бъде отворен за четене!"), QSystemTrayIcon::Critical);
        return false;
    }

    QByteArray b = f.readAll();
    if( b.size() != f.size() )
    {
        mIconSysTray.showMessage( fi.baseName(), QString("Грешка при четенето на файла!"), QSystemTrayIcon::Critical);
        return false;
    }


    return true;
}
