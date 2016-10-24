#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QFileSystemWatcher>
#include <QSystemTrayIcon>

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

    QFileSystemWatcher mChanger;
    QString mDirStr;
    QSystemTrayIcon mIconSysTray;
    bool mIsCloseFromMenu;

    void closeEvent(QCloseEvent *event);
    QStringList mFiles;

    bool makeFilesList(const QString& dirStr, QStringList &outFiles);

protected:

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();

    bool convert(const QString& path);

private slots:
    void on_btnChooseDir_clicked();
    void on_iconSysTray_clicked(QSystemTrayIcon::ActivationReason reason);

    void on_Settings_triggered();

    void on_Exit_triggered();

    void on_File_Changed(const QString &path);
    void on_Dir_Changed(const QString &path);

private:
    Ui::MainWindow *ui;
};

#endif // MAINWINDOW_H
