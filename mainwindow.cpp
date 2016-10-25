#include <QFileDialog>
#include <QFileSystemWatcher>
#include <QTextCodec>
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
    mWatcher = new QFileSystemWatcher;
    mIsCloseFromMenu = false;
    ui->setupUi(this);


    QSettings s("settings.txt");
    ui->checkOverwrite->setChecked(s.value("overwrite").toBool());

    mDirStr = s.value("dir").toString();
    ui->editDir->setText(mDirStr);

    if( !mDirStr.isEmpty())
    {
        mWatcher->addPath(mDirStr);
        makeFilesList(mDirStr, mFiles);
    }
    else
    {
        mIconSysTray.showMessage( "Липсват настройки", QString("Моля задайте директория, от която ще се конвертират файловете."), QSystemTrayIcon::Warning);
        show();
    }

    // load codecs
    QString codecName = s.value("codec").toString();

    // set default codec name
    if( codecName.isEmpty())
        codecName = "CP866";

    QList<QByteArray> codecs = QTextCodec::availableCodecs();
    int i = 0, itemIndex = -1;
    foreach (QByteArray ba, codecs)
    {
        QString item = QString::fromLatin1(ba, ba.size());
        if( codecName == item )
            itemIndex = i;
        ui->comboCodecs->addItem( item);
        i ++;
    }

    if( itemIndex > 0 )
        ui->comboCodecs->setCurrentIndex(itemIndex);

    mIconSysTray.setIcon(QIcon(":/icon.png"));
    mIconSysTray.show();
    mIconSysTray.showMessage("Здрасти", QString("Авто-конвертора \"Маймунки\" работи в директория\n%1").arg(mDirStr));
    mIconSysTray.setContextMenu(ui->menu);

    // set fixed size
    setMinimumSize(size());
    setMaximumSize(size());

    // connect signals
    connect(&mIconSysTray, SIGNAL(activated(QSystemTrayIcon::ActivationReason)), this, SLOT(on_iconSysTray_clicked(QSystemTrayIcon::ActivationReason)) );
    connect(mWatcher, SIGNAL(fileChanged(QString)), this, SLOT(on_File_Changed(QString)) );
    connect(mWatcher, SIGNAL(directoryChanged(QString)), this, SLOT(on_Dir_Changed(QString)) );

}

MainWindow::~MainWindow()
{
     QSettings s("settings.txt");
    s.setValue("overwrite", ui->checkOverwrite->isChecked());

    disconnect( this, SLOT(on_iconSysTray_clicked(QSystemTrayIcon::ActivationReason)) );
    disconnect( this, SLOT(on_File_Changed(const QString &)) );
    disconnect( this, SLOT(on_Dir_Changed(const QString &)) );

    delete mWatcher;
    mWatcher = nullptr;

    mIconSysTray.deleteLater();
    delete ui;
}


void MainWindow::closeEvent(QCloseEvent *event)
{
    if( mIsCloseFromMenu )
    {
        // , QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes
        bool isYes = QMessageBox::question(this, "Изход от Маймунки?",
                                           "Честно ли искате да деактивирате автоматичния конвертор?",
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
    QString result = QFileDialog::getExistingDirectory(this, "Изберете директория, в която експортирате/копирате TXT файлове", mDirStr);
    if( result.isEmpty() )
        return;

    if( QDir(mDirStr) == QDir(result))
        return;

    mWatcher->removePath(mDirStr);

    mDirStr = result;
    ui->editDir->setText(mDirStr);
    QSettings s("settings.txt");
    s.setValue("dir", mDirStr);

    mWatcher->addPath(mDirStr);
    makeFilesList(mDirStr, mFiles);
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

bool MainWindow::makeFilesList(const QString& dirStr, QStringList& outFiles)
{
    outFiles.clear();

    QDir dir(dirStr);
    QStringList filters;
    filters << "*.*";

    QFileInfoList fiList = dir.entryInfoList(filters, QDir::Files|QDir::NoDotAndDotDot| QDir::Readable);
    foreach(QFileInfo fi, fiList)
    {
        if( fi.suffix().toUpper() == "TXT" && fi.baseName().right(5) != "_conv" )
            outFiles.append(fi.absoluteFilePath());
    }

    return true;
}

void MainWindow::on_Dir_Changed(const QString &path)
{
    QStringList newFiles, diffFiles;
    makeFilesList(path, newFiles);
    mWatcher->addPath

    foreach (QString fNew, newFiles)
    {
        bool isFinded = false;
        foreach (QString fOld, mFiles)
        {
            if( fOld == fNew )
            {
                isFinded = true;
                break;
            }
        }

        if(!isFinded)
            diffFiles.append(fNew);
    }


    foreach (QString fDiff, diffFiles)
    {
        convert(fDiff);
        mFiles.append(fDiff);
    }
}

void MainWindow::on_File_Changed(const QString &path)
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

    QByteArray src = f.readAll();
    if( src.size() != f.size() )
    {
        mIconSysTray.showMessage( fi.baseName(), QString("Грешка при четенето на файла!"), QSystemTrayIcon::Critical);
        return false;
    }
    f.close();

    // write it
    QString newFileName = ui->checkOverwrite->isChecked() ? fi.absoluteFilePath() :
            fi.absolutePath() + "/" + fi.baseName() + "_conv" + "." + fi.suffix();
    f.setFileName(newFileName);
    if( !f.open(QIODevice::WriteOnly) )
    {
        mIconSysTray.showMessage( newFileName, QString("Файлът не може да бъде отворен за писане!"), QSystemTrayIcon::Critical);
        return false;
    }


    // convert it
    QByteArray utfConv = mCodec->toUnicode(src).toUtf8();
    if( f.write(utfConv) != utfConv.size() )
    {
        mIconSysTray.showMessage( newFileName, QString("Грешка при записа на файл!"), QSystemTrayIcon::Critical);
        return false;
    }

    mIconSysTray.showMessage( fi.baseName(), QString("Конвертиран успешно!"), QSystemTrayIcon::Information);

    return true;
}

void MainWindow::on_comboCodecs_currentIndexChanged(const QString &codecName)
{
    mCodec = QTextCodec::codecForName(codecName.toLatin1());
    QSettings s("settings.txt");
    s.setValue("codec", codecName);
}

void MainWindow::on_action_triggered()
{
    QMessageBox::information(this, "Относно Маймунки", "Маймуки представлява автоматичен конвертор на текстови файлове, който преработва файл, копиран в селектираната директория (папка) до UTF-8 кодировка, която се разчита успешно от 99% от съвременните текстови редактори.\nАвтор: Иван Цънцаров");
}
