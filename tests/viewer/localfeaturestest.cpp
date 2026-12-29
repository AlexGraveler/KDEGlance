// SPDX-License-Identifier: GPL-3.0-or-later
#include "settings.h"
#include "viewerapp.h"
#include "previewwindow.h"
#include "settingsdialog.h"
#include <QKeySequenceEdit>
#include "views/pdfview.h"
#include "views/officeview.h"
#include "views/textview.h"
#include "../testutils.h"
#include <QApplication>
#include <QAbstractScrollArea>
#include <QClipboard>
#include <QFile>
#include <QPainter>
#include <QPdfWriter>
#include <QPageLayout>
#include <QScrollBar>
#include <QPlainTextEdit>
#include <QTextBrowser>
#include <QSignalSpy>
#include <QSlider>
#include <QTemporaryDir>
#include <QTest>
using namespace KDEGlance;
using namespace KDEGlanceTest;
using namespace Qt::StringLiterals;
class LocalFeaturesTest:public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QString path(const QString &name){return dir.filePath(name);}
    PreviewItem item(const QString &name){return ViewerApp::makeItem(QUrl::fromLocalFile(path(name)));}
private Q_SLOTS:
    void initTestCase() {
        QFile file(path(u"sample.md"_s));QVERIFY(file.open(QIODevice::WriteOnly));file.write("# Alpha heading\n\nSelectable **Markdown** body.\n");file.close();
        QPdfWriter writer(path(u"selection.pdf"_s));writer.setResolution(72);
        QPainter p(&writer);p.drawText(30,60,u"Alpha selectable first page"_s);p.drawText(30,90,u"ℝ ① ﬁ selectable"_s);writer.newPage();p.drawText(30,60,u"Beta selectable second page"_s);
    }
    void settingsAndNavigation() {
        Settings s(path(u"settings.json"_s));QVERIFY(s.modulePlaying(SizeCategory::Audio));QVERIFY(s.modulePlaying(SizeCategory::Video));
        s.setModulePlaying(SizeCategory::Audio,false);s.setModuleVolume(SizeCategory::Audio,.37);s.setSavedSize(SizeCategory::Audio,QSize(600,500));
        s.clearSavedSize(SizeCategory::Audio);QVERIFY(!s.savedSize(SizeCategory::Audio));QVERIFY(!s.modulePlaying(SizeCategory::Audio));QCOMPARE(s.moduleVolume(SizeCategory::Audio),.37);
        QVERIFY(!s.setNavigationKeys(QKeySequence(u"Ctrl+C"_s),QKeySequence(u"J"_s)).isEmpty());
        QVERIFY(!s.setNavigationKeys(QKeySequence(u"J"_s),QKeySequence(u"J"_s)).isEmpty());
        QVERIFY(!s.setNavigationKeys(QKeySequence(u"Ctrl++"_s),QKeySequence(u"J"_s)).isEmpty());
        QVERIFY(!s.setNavigationKeys(QKeySequence(u"1"_s),QKeySequence(u"J"_s)).isEmpty());
        QVERIFY(!s.setNavigationKeys(QKeySequence(u"Ctrl+Esc"_s),QKeySequence(u"J"_s)).isEmpty());
        QVERIFY(!s.setNavigationKeys(QKeySequence(u"Ctrl+R"_s),QKeySequence(u"J"_s)).isEmpty());
        QVERIFY(s.setNavigationKeys(QKeySequence(u"Ctrl+Alt+J"_s),QKeySequence(u"Ctrl+Alt+K"_s)).isEmpty());
        s.setPdfScrollMultiplier(7);QVERIFY(s.save());Settings again(s.filePath());again.load();
        QCOMPARE(again.previousFileKey(),QKeySequence(u"Ctrl+Alt+J"_s));QCOMPARE(again.pdfScrollMultiplier(),7.0);QVERIFY(!again.modulePlaying(SizeCategory::Audio));
        PreviewWindow w(&again);w.setWorkArea(QRect(0,0,1200,900));w.showItem(item(u"sample.md"_s),true);QVERIFY(waitFor([&]{return w.isVisible();}));
        QSignalSpy navigation(&w,&PreviewWindow::navigateRequested);QTest::keyClick(&w,Qt::Key_K,Qt::ControlModifier|Qt::AltModifier);QCOMPARE(navigation.size(),1);QCOMPARE(navigation.first().first().toInt(),1);
        QTest::keyClick(&w,Qt::Key_Right);QCOMPARE(navigation.size(),1);w.closePreview();
    }
    void invalidNavigationCannotPartiallyChangeQuickLook() {
        Settings s(path(u"atomic-keys.json"_s));
        QVERIFY(s.setNavigationKeys(QKeySequence(u"Ctrl+Alt+J"_s),QKeySequence(u"Ctrl+Alt+K"_s)).isEmpty());
        SettingsDialog dialog(&s);
        auto *previous=dialog.findChild<QKeySequenceEdit*>(u"previousFileKey"_s);
        auto *next=dialog.findChild<QKeySequenceEdit*>(u"nextFileKey"_s);QVERIFY(previous);QVERIFY(next);
        QKeySequenceEdit *quick=nullptr;
        for(auto *edit:dialog.findChildren<QKeySequenceEdit*>())if(edit!=previous && edit!=next)quick=edit;
        QVERIFY(quick);previous->setKeySequence(QKeySequence(u"F"_s));quick->setKeySequence(QKeySequence(u"Ctrl+Alt+J"_s));
        QVERIFY(QMetaObject::invokeMethod(previous,"editingFinished",Qt::DirectConnection));
        QCOMPARE(s.shortcut(),QKeySequence(Qt::Key_Space));QCOMPARE(s.previousFileKey(),QKeySequence(u"Ctrl+Alt+J"_s));
        previous->setKeySequence(QKeySequence(u"Ctrl+Alt+H"_s));
        QVERIFY(QMetaObject::invokeMethod(previous,"editingFinished",Qt::DirectConnection));
        QCOMPARE(s.shortcut(),QKeySequence(u"Ctrl+Alt+J"_s));QCOMPARE(s.previousFileKey(),QKeySequence(u"Ctrl+Alt+H"_s));
    }
    void officeScrollAndFormats() {
        OfficeView office;PdfView pdf;QCOMPARE(office.pdfView()->scrollMultiplier(),pdf.scrollMultiplier());
        for(const auto &suffix:{u"xls"_s,u"xlsx"_s,u"xlsm"_s,u"ods"_s,u"ots"_s,u"fods"_s,u"ppt"_s,u"pptx"_s,u"pptm"_s,u"pps"_s,u"ppsx"_s,u"odp"_s,u"otp"_s,u"fodp"_s}) {
            QFile file(path(u"document."_s+suffix));QVERIFY(file.open(QIODevice::WriteOnly));file.write("fixture");file.close();
            QCOMPARE(detectFileType(file.fileName()).kind,ContentKind::Office);
        }
    }
    void pdfCopyOriginalTextLayer() {
        PdfView view;view.resize(600,700);view.show();view.load(item(u"selection.pdf"_s));QVERIFY(waitFor([&]{return view.pageCount()==2;}));
        QApplication::clipboard()->clear();QKeyEvent all(QEvent::KeyPress,Qt::Key_A,Qt::ControlModifier);QVERIFY(view.handleKey(&all));QKeyEvent copy(QEvent::KeyPress,Qt::Key_C,Qt::ControlModifier);QVERIFY(view.handleKey(&copy));
        const bool copied=waitFor([&]{return QApplication::clipboard()->text().contains(u"Alpha selectable first page"_s) && QApplication::clipboard()->text().contains(u"Beta selectable second page"_s);});
        QVERIFY2(copied,qPrintable(QApplication::clipboard()->text()));
        QVERIFY2(QApplication::clipboard()->text().contains(u"ℝ ① fi selectable"_s),qPrintable(QApplication::clipboard()->text()));
        auto *area=view.findChild<QAbstractScrollArea*>(u"pdfCanvas"_s);QVERIFY(area);
        // Native mouse selection of the first PDF line, not just Select All.
        // QPdfWriter's 72-dpi page layout provides exact document coordinates.
        QPdfWriter layout(path(u"layout.pdf"_s));layout.setResolution(72);
        const auto page=layout.pageLayout().fullRectPoints();
        const auto margins=layout.pageLayout().marginsPoints();
        const double scale=qreal(area->viewport()->width()-32)/page.width();
        const QPoint begin(qRound(16+(30+margins.left()-2)*scale),qRound(16+(60+margins.top()-5)*scale));
        const QPoint end(qRound(begin.x()+260*scale),begin.y());
        QApplication::clipboard()->clear();
        QTest::mousePress(area->viewport(),Qt::LeftButton,{},begin);
        QMouseEvent drag(QEvent::MouseMove,QPointF(end),area->viewport()->mapToGlobal(end),Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(area->viewport(),&drag);
        QTest::mouseRelease(area->viewport(),Qt::LeftButton,{},end);view.handleKey(&copy);
        QVERIFY2(waitFor([&]{return QApplication::clipboard()->text().contains(u"Alpha selectable first page"_s);}),qPrintable(QApplication::clipboard()->text()));
        QVERIFY(!QApplication::clipboard()->text().contains(u"Beta"_s));
        QSignalSpy moves(&view,&ContentView::systemMoveRequested);
        auto *viewport=area->viewport();QTest::mousePress(viewport,Qt::LeftButton,Qt::AltModifier,QPoint(50,60));
        QMouseEvent motion(QEvent::MouseMove,QPointF(100,110),viewport->mapToGlobal(QPoint(100,110)),Qt::NoButton,Qt::LeftButton,Qt::AltModifier);QApplication::sendEvent(viewport,&motion);QTest::mouseRelease(viewport,Qt::LeftButton,Qt::AltModifier,QPoint(100,110));QCOMPARE(moves.size(),1);
    }
    void textAndRenderedMarkdownCopy() {
        TextView view;view.resize(600,400);view.show();view.load(item(u"sample.md"_s));QVERIFY(waitFor([&]{return view.editor()->toPlainText().contains(u"Alpha"_s);}));
        auto *editor=view.editor();auto *viewport=editor->viewport();
        QTest::mousePress(viewport,Qt::LeftButton,{},QPoint(5,10));
        QMouseEvent motion(QEvent::MouseMove,QPointF(110,10),viewport->mapToGlobal(QPoint(110,10)),Qt::NoButton,Qt::LeftButton,Qt::NoModifier);QApplication::sendEvent(viewport,&motion);QTest::mouseRelease(viewport,Qt::LeftButton,{},QPoint(110,10));QVERIFY(editor->textCursor().hasSelection());
        QKeyEvent copy(QEvent::KeyPress,Qt::Key_C,Qt::ControlModifier);view.handleKey(&copy);QCOMPARE(QApplication::clipboard()->text(),editor->textCursor().selectedText());
        view.toggleMarkdown();QVERIFY(view.renderedMarkdown());QKeyEvent all(QEvent::KeyPress,Qt::Key_A,Qt::ControlModifier);view.handleKey(&all);view.handleKey(&copy);QVERIFY(QApplication::clipboard()->text().contains(u"Alpha heading"_s));QVERIFY(!QApplication::clipboard()->text().startsWith(u"#"_s));
        auto *browser=view.findChild<QTextBrowser*>();QVERIFY(browser);
        QTest::qWait(50);browser->verticalScrollBar()->setValue(0);
        QTextCursor start(browser->document());start.setPosition(0);browser->setTextCursor(start);
        const auto line=browser->cursorRect(QTextCursor(browser->document())).center();
        auto *rendered=browser->viewport();
        QTest::mousePress(rendered,Qt::LeftButton,{},line);
        const auto stop=line+QPoint(140,0);
        QMouseEvent dragRendered(QEvent::MouseMove,QPointF(stop),rendered->mapToGlobal(stop),Qt::NoButton,Qt::LeftButton,Qt::NoModifier);QApplication::sendEvent(rendered,&dragRendered);
        QTest::mouseRelease(rendered,Qt::LeftButton,{},stop);QVERIFY(browser->textCursor().hasSelection());view.handleKey(&copy);
        QVERIFY(!QApplication::clipboard()->text().isEmpty());
    }
    void prototypePersistsAndDoesNotResetOtherSettings() {
        Settings s(path(u"prototype.json"_s));s.setModuleVolume(SizeCategory::Audio,.29);PreviewWindow w(&s);w.setWorkArea(QRect(0,0,1200,900));w.showItem(item(u"selection.pdf"_s),true);QVERIFY(waitFor([&]{return w.pdfView()->pageCount()==2;}));
        QTest::keyClick(&w,Qt::Key_S,Qt::ControlModifier|Qt::ShiftModifier);QVERIFY(w.pdfView()->tuningMode());
        auto *area=w.pdfView()->findChild<QAbstractScrollArea*>(u"pdfCanvas"_s);QTest::mouseClick(area->viewport(),Qt::LeftButton,{},QPoint(80,90));
        auto *slider=w.pdfView()->findChild<QSlider*>(u"pdfScrollMultiplier"_s);QVERIFY(slider);QVERIFY(slider->isVisible());slider->setValue(9);QCOMPARE(s.pdfScrollMultiplier(),9.0);QVERIFY(w.isVisible());QCOMPARE(s.moduleVolume(SizeCategory::Audio),.29);
        auto *reset=w.pdfView()->findChild<QAbstractButton*>(u"pdfScrollReset"_s);QVERIFY(reset);QTest::mouseClick(reset,Qt::LeftButton);QCOMPARE(s.pdfScrollMultiplier(),54.0);
        w.pdfView()->setTuningMode(false);w.closePreview();
    }
};
QTEST_MAIN(LocalFeaturesTest)
#include "localfeaturestest.moc"
