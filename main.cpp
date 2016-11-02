#include "mainwindow.h"
#include <QApplication>
#include <QProcess>
#include <QMessageBox>

bool isRunning(const QString &process) {
  QProcess tasklist;
  tasklist.start(
        "tasklist",
        QStringList() << "/NH"
                      << "/FO" << "CSV"
                      << "/FI" << QString("IMAGENAME eq %1").arg(process));
  tasklist.waitForFinished();
  QString output = tasklist.readAllStandardOutput();
  return output.startsWith(QString("\"%1").arg(process));
}

int main(int argc, char *argv[])
{
    if( isRunning(QCoreApplication::applicationFilePath()) )
    {
        QMessageBox::information(NULL, "Маймунки", "Програмата е вече стартирана! Моля, проверете за иконката й.");
        return -1;
    }


    QApplication a(argc, argv);
    MainWindow w;
    w.show();

    return a.exec();
}
