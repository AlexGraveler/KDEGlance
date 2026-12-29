// SPDX-License-Identifier: GPL-3.0-or-later
// Headless, same-process benchmark. No cache dropping or desktop interaction.
#include "viewerapp.h"
#include "previewwindow.h"
#include "views/pdfview.h"
#include "views/officeview.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QTextStream>
#include <QThread>
#include <QEventLoop>
#include <QTimer>
#include <QTemporaryDir>
#include <QFileInfo>
#include <sys/resource.h>
using namespace KDEGlance;
static double cpu() {rusage a{},b{};getrusage(RUSAGE_SELF,&a);getrusage(RUSAGE_CHILDREN,&b);return a.ru_utime.tv_sec+a.ru_stime.tv_sec+b.ru_utime.tv_sec+b.ru_stime.tv_sec+(a.ru_utime.tv_usec+a.ru_stime.tv_usec+b.ru_utime.tv_usec+b.ru_stime.tv_usec)/1e6;}
static qint64 rss() {QFile f(QStringLiteral("/proc/self/status"));f.open(QIODevice::ReadOnly);for(const auto &line:f.readAll().split('\n'))if(line.startsWith("VmRSS:"))return line.simplified().split(' ')[1].toLongLong();return 0;}
int main(int argc,char **argv) {
 QElapsedTimer startup;startup.start();QApplication app(argc,argv);app.setQuitOnLastWindowClosed(false);if(argc!=2)return 2;
 ViewerApp viewer;viewer.settings()->setCloseOnFocusLoss(false);
 const auto first=QUrl::fromLocalFile(QString::fromLocal8Bit(argv[1]));
 QTemporaryDir directory;const auto secondPath=directory.filePath(QStringLiteral("next.")+QFileInfo(first.toLocalFile()).suffix());
 if(!QFile::copy(first.toLocalFile(),secondPath))return 5;
 const auto second=QUrl::fromLocalFile(secondPath);
 QJsonObject report{{QStringLiteral("startup_ms"),startup.nsecsElapsed()/1e6},{QStringLiteral("file"),first.toLocalFile()}};
 QJsonArray rows;
 for(int i=0;i<5;++i) {
  bool ready=false;const auto connection=QObject::connect(viewer.window(),&PreviewWindow::currentContentReady,&app,[&]{ready=true;});
  QElapsedTimer clock;clock.start();const double beginCpu=cpu();
  viewer.open({first,second},0,{{QStringLiteral("session"),QStringLiteral("benchmark")}},false);
  while(clock.elapsed()<60000) {
   app.processEvents(QEventLoop::AllEvents,5);
   auto *w=viewer.window();auto *pdf=w->currentView()==w->pdfView()?w->pdfView():w->currentView()==w->officeView()?w->officeView()->pdfView():nullptr;
   if(ready && w->isVisible() && (!pdf || pdf->cachedPages()>0))break;
   QThread::usleep(500);
  }
  if(clock.elapsed()>=60000)return 3;
  QJsonObject row{{QStringLiteral("open_ms"),clock.nsecsElapsed()/1e6},{QStringLiteral("rss_kib"),rss()}};
  ready=false;clock.restart();viewer.Navigate(1);
  while(!ready && clock.elapsed()<60000){app.processEvents(QEventLoop::AllEvents,5);QThread::usleep(500);}
  if(!ready)return 4;
  row.insert(QStringLiteral("navigate_ms"),clock.nsecsElapsed()/1e6);
  clock.restart();viewer.Close();app.processEvents();row.insert(QStringLiteral("close_ms"),clock.nsecsElapsed()/1e6);
  row.insert(QStringLiteral("cpu_ms"),(cpu()-beginCpu)*1000);rows.append(row);QObject::disconnect(connection);
 }
 QEventLoop idle;QTimer::singleShot(2000,&idle,&QEventLoop::quit);double start=cpu();idle.exec();
 report.insert(QStringLiteral("idle_cpu_ms_2s"),(cpu()-start)*1000);report.insert(QStringLiteral("closed_rss_kib"),rss());report.insert(QStringLiteral("runs"),rows);
 QTextStream(stdout)<<QJsonDocument(report).toJson(QJsonDocument::Compact)<<'\n';
 return 0;
}
