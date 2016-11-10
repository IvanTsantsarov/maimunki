#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QDateTime>
#include <QMainWindow>
#include <QSystemTrayIcon>

class QFileSystemWatcher;

namespace Ui {
class MainWindow;
}

struct ModifiedFile
{
    QString mPath;
    QDateTime mDT;
    ModifiedFile(QString path, QDateTime dt) { mPath = path; mDT = dt; }
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

    QFileSystemWatcher* mWatcher;
    QString mDirStr;
    QSystemTrayIcon mIconSysTray;
    bool mIsCloseFromMenu;
    QList<ModifiedFile*> mModifiedFiles;

    void closeEvent(QCloseEvent *event);

    QTextCodec* mCodec = nullptr, * mCodecTo = nullptr;

    void udpateFilesList();
    void addSpacesToFile(const QString& path);

    bool foundInFilesSpacesCombo(const QString& name);

    QTime mTimePopup;
    ulong mDurPopup = 0ul;
    QString mStrPopup;
    void showPopup(const QString& str, bool isError = false);

    QByteArray &convertMIKto866(QByteArray &ba);
    bool mIsMIK = false;


public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();

    bool convert(const QString& path, bool isAddSpaces = false);

    void autostart(bool isChecked);
    bool isAutostart();
public slots:

    void on_File_Changed(const QString &path);
    void on_Dir_Changed(const QString &dirStr);

private slots:
    void on_btnChooseDir_clicked();
    void on_iconSysTray_clicked(QSystemTrayIcon::ActivationReason reason);

    void on_Settings_triggered();

    void on_Exit_triggered();


    void on_comboCodecs_currentIndexChanged(const QString &codecName);

    void on_action_triggered();

    void on_btnChooseFiles_clicked();

    void on_btnAddFilesSpaces_clicked();

    void on_checkAutostart_toggled(bool checked);

private:
    Ui::MainWindow *ui;
};

#endif // MAINWINDOW_H
