#include "mainwindow.h"

#include <QApplication>
#include <QFile>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    XmlSettingsReader reader;
    QString settingsFile = app.applicationDirPath() + "/syntaxes.xml";
    if (!QFile::exists(settingsFile))
        settingsFile = ":/syntaxes.xml";
    MainWindow window(reader, settingsFile);
    window.show();
    return app.exec();
}
