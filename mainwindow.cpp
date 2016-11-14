#include <QFileDialog>
#include <QFileSystemWatcher>
#include <QTextCodec>
#include <QDebug>
#include <QTime>
#include <QFileInfo>
#include <QMessageBox>
#include <QCloseEvent>
#include <QSettings>
#include <QThread>
#include <QProcess>
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "dialogcode.h"

// Default empty spaces files:
// pokupki.txt
// prodagbi.txt

#define WINDOWS_REG_AUTOSTART "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"

#define MIK_CODEC_NAME "MIK (DOS Cyrillic)"



MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    mIconSysTray(this),
    ui(new Ui::MainWindow)
{

    DialogCode dc(this);
    if( !dc.test())
        exit(-2);

    mWatcher = new QFileSystemWatcher;
    mIsCloseFromMenu = false;
    ui->setupUi(this);

    mCodecTo = QTextCodec::codecForName("windows-1251");

    QSettings s("settings.txt");
    ui->checkOverwrite->setChecked(s.value("overwrite").toBool());

    mDirStr = s.value("dir").toString();
    ui->editDir->setText(mDirStr);

    if( !mDirStr.isEmpty())
    {
#ifndef QT_DEBUG // trash
        mWatcher->addPath(mDirStr);
#endif
    }
    else
    {
        mIconSysTray.showMessage( "Липсват настройки", QString("Моля задайте директория, от която ще се конвертират файловете."), QSystemTrayIcon::Warning);
        show();
    }

    // load codecs INPUT
    QString codecName = s.value("codec").toString();

    // set default codec name
    if( codecName.isEmpty())
        codecName = "CP866";

    QList<QByteArray> codecs = QTextCodec::availableCodecs();
    int i = 1, itemIndex = -1;
    ui->comboCodecs->addItem(MIK_CODEC_NAME);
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

    // set icon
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

    // hide watched files
    ui->listFiles->hide();

    // add all files that needed to be added spaces
    QString fileSpaces = s.value("filesSpaces/name0").toString();
    for( int i = 0; !fileSpaces.isEmpty(); i ++)
    {
        ui->comboFilesSpaces->addItem(fileSpaces);
        fileSpaces = s.value(QString("filesSpaces/name%1").arg(i)).toString();
    }

    if( !foundInFilesSpacesCombo("prodagbi.txt"))
        ui->comboFilesSpaces->addItem("prodagbi.txt");

    if( !foundInFilesSpacesCombo("pokupki.txt"))
        ui->comboFilesSpaces->addItem("pokupki.txt");


    // Autostart check
    ui->checkAutostart->setChecked(isAutostart());

    qDebug() << QDir::currentPath();
}

MainWindow::~MainWindow()
{
     QSettings s("settings.txt");
    s.setValue("overwrite", ui->checkOverwrite->isChecked());

    disconnect( this, SLOT(on_iconSysTray_clicked(QSystemTrayIcon::ActivationReason)) );
    disconnect( this, SLOT(on_File_Changed(QString)) );
    disconnect( this, SLOT(on_Dir_Changed(QString)) );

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
                                           "Наистина ли искате да изключите автоматичния конвертор?",
                                           "Нe", "Да!" ) == 1;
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

void MainWindow::udpateFilesList()
{
    QStringList filesList = mWatcher->files();
    ui->listFiles->clear();

    foreach (QString fileName, filesList) {
        ui->listFiles->addItem(fileName);
    }
}


void MainWindow::on_Dir_Changed(const QString &dirStr)
{
    QDir dir(dirStr);
    QStringList filters;
    filters << "*.txt"<<"*.TXT";

    QFileInfoList fiList = dir.entryInfoList(filters, QDir::Files|QDir::NoDotAndDotDot| QDir::Readable);
    bool isAppend = false;
    foreach(QFileInfo fi, fiList)
    {
        if( fi.baseName().right(5) != "_conv" )
        {
            QString path = fi.absoluteFilePath();
            if( mWatcher->addPath(path) )
            {
                isAppend = true;
                convert(path);
            }
        }
    }

    if(isAppend )
        udpateFilesList();
}

void MainWindow::on_File_Changed(const QString &path)
{
    QFileInfo fi(path);

    // check if this is the last converted file
    QDateTime lastModified = fi.lastModified();
    foreach( ModifiedFile* mf, mModifiedFiles)
    {
        if( mf->mPath != path )
            continue;

        if( abs(lastModified.secsTo(mf->mDT)) < 1 )
            return;
    }


    if(!fi.exists())
    {
        mWatcher->removePath(fi.absoluteFilePath());
        udpateFilesList();
    }
    else
        convert(path);
}

bool MainWindow::convert(const QString &path, bool isAddSpaces)
{
    QFileInfo fi(path);

    QFile f(path);

    int openCount = 0;
    while(!f.open(QIODevice::ReadOnly))
    {
        QThread::msleep(500);
        openCount ++;
        if( openCount > 10)
        {
            showPopup( QString("\"%1\" не може да бъде отворен за четене!").arg(fi.fileName()), true);
            return false;
        }
    }

    QByteArray src = f.readAll();
    if( src.size() != f.size() )
    {
        showPopup( QString("\"%1\" при четенето на файла!").arg(fi.fileName()), true);
        return false;
    }
    f.close();

    // choose new file name
    QString newFileName = ui->checkOverwrite->isChecked() || isAddSpaces ? fi.absoluteFilePath() :
            fi.absolutePath() + "/" + fi.baseName() + "_conv" + "." + fi.suffix();

    QFileInfo fiNew(newFileName);

    // open new file for write only
    f.setFileName(newFileName);
    if( !f.open(QIODevice::WriteOnly) )
    {
        showPopup( QString("\"%1\" не може да бъде отворен за писане!").arg(fiNew.fileName()), true);
        return false;
    }

    QByteArray dst;

    if( isAddSpaces )
    {
        dst = src;

        if( dst.count() < 2)
        {
            dst.resize(2);
            dst[0] = 0x20;
            dst[1] = 0x20;
        }else
        {
            bool isNewLine = false;
            for( int i = 0; i < (dst.count()-1); i ++ )
            {
                if( dst[i] == '\r' && dst[i+1] == '\n' )
                {
                    isNewLine = true;
                    if( (i < 1) || (dst[i-1] != (char)0x20) )
                        dst.insert(i, (char)0x20);
                    if( (i < 2) || (dst[i-1] != (char)0x20))
                        dst.insert(i, (char)0x20);
                }
            }

            if( !isNewLine )
            {
                if( dst[dst.count()-1] != (char)0x20 )
                {
                    if( dst[dst.count()-2] != (char)0x20)
                    {
                        dst.append(0x20);
                        dst.append(0x20);
                    }else
                        dst.append(0x20);
                }
            }
        }

    }else
    {
        if( mIsMIK )
            convertMIKto866(src);

        // change code page
        if( ui->checkToLocal->isChecked())
        {
            dst = mCodecTo->fromUnicode(mCodec->toUnicode(src));
        }
        else
            dst = mCodec->toUnicode(src).toUtf8();
    }


    if( f.write(dst) != dst.size() )
    {
        showPopup( QString("\"%1\" при запис!").arg(fiNew.fileName()), true);
        return false;
    }

    // flush and close dst file
    f.flush();
    f.close();


    QDateTime dt = QDateTime::currentDateTime();
    showPopup( QString("\"%1\" %2").arg(fiNew.fileName())
               .arg(isAddSpaces ? "добавени 2 празни символа" : "конвертиран"));

    // set change in modified files
    bool isFound = false;
    foreach( ModifiedFile* mf, mModifiedFiles)
    {
        if( mf->mPath != newFileName )
            continue;
        mf->mDT = dt;
        isFound = true;
        break;
    }

    if( !isFound)
        mModifiedFiles.append(new ModifiedFile(newFileName, dt));

    if( isAddSpaces )
        return true;


    QString newName = fiNew.fileName().toUpper();
    if( !foundInFilesSpacesCombo(newName) )
        return true;

    // call recursive this function to add spaces
    return convert(newFileName, true);
}


bool MainWindow::foundInFilesSpacesCombo(const QString &name)
{
    for( int i = 0; i < ui->comboFilesSpaces->count(); i ++)
    {
        QString itemName = ui->comboFilesSpaces->itemText(i).toUpper();
        if( itemName == name)
            return true;
    }

    return false;
}

void MainWindow::showPopup(const QString &str, bool isError)
{
    QTime ct = QTime::currentTime();

    if( mDurPopup && mTimePopup.isValid() && mTimePopup.msecsTo(ct) < 5000 )
    {
        mStrPopup += "\n";
        if( isError) mStrPopup += "ГРЕШКА! ";
        mStrPopup += str;
    }else
    {
        mTimePopup = ct;

        if( isError)
        {
            mStrPopup = "ГРЕШКА! ";
            mStrPopup += str;
        }else
            mStrPopup = str;
    }

    mDurPopup = mStrPopup.length() > 200 ? 10000 : 5000;
    mIconSysTray.showMessage("Маймунки", mStrPopup,
                             isError ? QSystemTrayIcon::Critical : QSystemTrayIcon::Information, mDurPopup);
}


void MainWindow::on_comboCodecs_currentIndexChanged(const QString &codecName)
{
    mIsMIK = codecName == MIK_CODEC_NAME;
    mCodec = QTextCodec::codecForName(mIsMIK ? "CP866" : codecName.toLatin1());
    QSettings s("settings.txt");
    s.setValue("codec", codecName);
}

void MainWindow::on_action_triggered()
{
    QMessageBox::information(this, "Относно Маймунки версия 1.4", "Маймунки представлява автоматичен конвертор на текстови файлове, който преработва файл, копиран в селектираната директория (папка) до UTF-8 кодировка, която се разчита успешно от 99% от съвременните текстови редактори.\nАвтор: Иван Цънцаров");
}



void MainWindow::on_btnChooseFiles_clicked()
{

    QStringList selectedFiles = QFileDialog::getOpenFileNames(this, "Изберете TXT файлове за добавяне на празни символи", mDirStr, "Текстови файлове (*.txt)");
    if( selectedFiles.isEmpty() )
        return;

    foreach (QString fileName, selectedFiles)
    {
        convert(fileName, true);
    }

}

void MainWindow::on_btnAddFilesSpaces_clicked()
{
    QString name = ui->comboFilesSpaces->currentText();

    for( int i = 0; i < ui->comboFilesSpaces->count(); i ++)
    {
        QString comboName = ui->comboFilesSpaces->itemText(i);
        if(comboName.toUpper() == name.toUpper() )
        {
            QMessageBox::critical(this, "Грешка!", QString("Файл с име %1 вече съществува в списъка.").arg(name));
            return;
        }
    }

    ui->comboFilesSpaces->addItem(name);

    QSettings s("settings.txt");
    s.setValue( QString("filesSpaces/name%1").arg(ui->comboFilesSpaces->count()-1), name);

    QMessageBox::information(this, "Готово!", QString("Файл с име %1 е добавен в списъка за автоматично добавяне на два празни реда.").arg(name));
}

void MainWindow::autostart(bool isChecked)
{
#ifndef  QT_DEBUG
    QSettings s(WINDOWS_REG_AUTOSTART, QSettings::NativeFormat);
    QString path = QCoreApplication::applicationFilePath().replace('/', '\\');

    if (isChecked)
    {
        s.setValue("Majmunki", path );
    }
    else
    {
        s.remove("Majmunki");
    }
#endif
}


bool MainWindow::isAutostart()
{
    QSettings s(WINDOWS_REG_AUTOSTART);
    QString path = QCoreApplication::applicationFilePath();
    return !s.value("Majmunki").toString().isEmpty();
}

void MainWindow::on_checkAutostart_toggled(bool checked)
{
    autostart(checked);
}


QByteArray& MainWindow::convertMIKto866(QByteArray &ba)
{
    // fuck you IBM
    for( int i = 0; i < ba.count(); i ++ )
    {
        char ch = ba[i];
        if(ch >= (char)176 &&  ch <= (char)191 )
            ba[i] = ch + (char)(224 - 176);
    }
    return ba;
}
