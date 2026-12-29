// SPDX-License-Identifier: GPL-3.0-or-later
// Validate actual converted pages and text, not just the converter exit code.
#include "views/officeview.h"
#include "views/pdfview.h"
#include "viewerapp.h"
#include "../testutils.h"
#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QKeyEvent>
#include <QTextStream>
using namespace KDEGlance;
int main(int argc,char **argv) {
    QApplication app(argc,argv);app.setQuitOnLastWindowClosed(false);
    if(argc!=2)return 2;
    OfficeView view;view.resize(1000,700);view.show();
    const QDir folder(QString::fromLocal8Bit(argv[1]));
    for(const auto &name:folder.entryList(QDir::Files,QDir::Name)) {
        const bool sheet=name.startsWith(QStringLiteral("wide."));
        if(!sheet && !name.startsWith(QStringLiteral("slides.")))continue;
        QString error;const auto connection=QObject::connect(&view,&ContentView::failed,&view,[&](const QString &e){error=e;});
        view.load(ViewerApp::makeItem(QUrl::fromLocalFile(folder.filePath(name))));
        if(!KDEGlanceTest::waitFor([&]{return !error.isEmpty() || view.pdfView()->cachedPages()>0;},60000) || !error.isEmpty()) {
            qCritical().noquote()<<name<<error;return 3;
        }
        if(view.pdfView()->pageCount()!=(sheet?2:3)) {QTextStream(stderr)<<name<<" wrong page count "<<view.pdfView()->pageCount()<<"\n";return 4;}
        QApplication::clipboard()->clear();
        QKeyEvent all(QEvent::KeyPress,Qt::Key_A,Qt::ControlModifier),copy(QEvent::KeyPress,Qt::Key_C,Qt::ControlModifier);
        view.pdfView()->handleKey(&all);view.pdfView()->handleKey(&copy);
        const auto first=sheet?QStringLiteral("Sheet1R1C1"):QStringLiteral("Slide1 selectable presentation text");
        const auto last=sheet?QStringLiteral("Sheet2R24C32"):QStringLiteral("Slide3 selectable presentation text");
        if(!KDEGlanceTest::waitFor([&]{const auto t=QApplication::clipboard()->text();return t.contains(first) && t.contains(last);},10000)) {
            QTextStream(stderr)<<name<<" missing text: "<<QApplication::clipboard()->text()<<"\n";return 5;
        }
        QTextStream(stdout)<<"PASS "<<name<<": "<<view.pdfView()->pageCount()<<" pages; first/last text copied\n";
        QObject::disconnect(connection);view.unload();
    }
    return 0;
}
