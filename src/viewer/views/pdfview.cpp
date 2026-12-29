#include "l10n.h"
// SPDX-License-Identifier: GPL-3.0-or-later
#include "pdfview.h"
#include <QAbstractScrollArea>
#include <QApplication>
#include <QCache>
#include <QKeyEvent>
#include <QMutex>
#include <QMutexLocker>
#include <QPainter>
#include <QPlainTextEdit>
#include <QScrollBar>
#include <QScopedValueRollback>
#include <QSet>
#include <QThreadPool>
#include <QTextDocument>
#include <QVBoxLayout>
#include <QVariant>
#include <QWheelEvent>
#include <atomic>
#include <QClipboard>
#include <QMouseEvent>
#include <limits>
#include <type_traits>
#include <QFrame>
#include <QScreen>
#include <QSlider>
#include <QLabel>
#include "style.h"
#include <QHBoxLayout>
#include <cmath>
#include <poppler-qt6.h>

namespace KDEGlance {
struct PdfSession {
    std::unique_ptr<Poppler::Document> document;
    QList<QSizeF> sizes;
    QMutex mutex;
    std::atomic_bool cancelled { false };
    std::atomic<quint64> revision { 0 };
};
struct PdfRenderCancellation {
    const PdfSession* session;
    quint64 revision;
};
static bool abortPdfRender(const QVariant& payload)
{
    const auto* context = reinterpret_cast<const PdfRenderCancellation*>(payload.value<quintptr>());
    return context->session->cancelled || context->session->revision != context->revision;
}
struct PdfGlyph { int offset; QRectF box; int length; };
struct PdfTextLayer { QString text; QList<PdfGlyph> glyphs; };
struct PdfCursor { int page = -1; QPointF point; };
static PdfTextLayer extractText(Poppler::Page *page)
{
    PdfTextLayer layer;
    if (!page) return layer;
    auto boxes=page->textList();
    [&]<class Boxes>(Boxes &words) {
        Poppler::TextBox *previous=nullptr;
        for (auto &entry:words) {
            auto *word=[&]<class T>(const T &p)->Poppler::TextBox* {
                if constexpr(std::is_pointer_v<T>) return p; else return p.get();
            }(entry);
            if(previous) {
                const auto a=previous->boundingBox(),b=word->boundingBox();
                const bool sameLine=std::abs(a.center().y()-b.center().y())<std::max(a.height(),b.height())*0.5;
                if(!sameLine)layer.text+=QLatin1Char('\n');
                else if(previous->hasSpaceAfter() || std::abs(b.left()-a.right())>.3)layer.text+=QLatin1Char(' ');
            }
            const auto text=word->text();
            for(int i=0;i<text.size() && layer.text.size()<200000;++i) {
                auto box=word->charBoundingBox(i);
                if(box.isEmpty()) box=word->boundingBox();
                const auto code=text[i].unicode();
                // Expand Latin presentation ligatures, preserving mathematical
                // and circled symbols whose compatibility forms change meaning.
                const auto piece=code>=0xfb00 && code<=0xfb06
                    ? QString(text[i]).normalized(QString::NormalizationForm_KC) : QString(text[i]);
                layer.glyphs.append({int(layer.text.size()),box,int(piece.size())});layer.text+=piece;
            }
            previous=word;
            if(layer.text.size()>=200000)break;
        }
        if constexpr(std::is_pointer_v<typename Boxes::value_type>) qDeleteAll(words);
    }(boxes);
    return layer;
}
static int textOffset(const PdfTextLayer &layer,const QPointF &point)
{
    qreal best=std::numeric_limits<qreal>::max(); int offset=0;
    for(const auto &glyph:layer.glyphs) {
        const auto r=glyph.box;
        const qreal dy=std::max({r.top()-point.y(),point.y()-r.bottom(),0.0});
        const qreal dx=std::max({r.left()-point.x(),point.x()-r.right(),0.0});
        const qreal distance=dy*1000+dx;
        if(distance<best) {best=distance;offset=glyph.offset+(point.x()>=r.center().x()?glyph.length:0);}
    }
    return offset;
}

class PdfCanvas : public QAbstractScrollArea {
public:
    explicit PdfCanvas(QWidget* parent)
        : QAbstractScrollArea(parent)
        , cache(32768)
    {
        setObjectName(QStringLiteral("pdfCanvas"));
        setFocusPolicy(Qt::NoFocus);
        connect(verticalScrollBar(), &QScrollBar::valueChanged, viewport(), qOverload<>(&QWidget::update));
        connect(horizontalScrollBar(), &QScrollBar::valueChanged, viewport(), qOverload<>(&QWidget::update));
    }
    std::shared_ptr<PdfSession> session;
    QCache<int, QImage> cache;
    QSet<int> pending;
    QSet<int> failedPages;
    QList<QRectF> pages;
    qreal scale = 1;
    bool fit = true;
    QCache<int,PdfTextLayer> textCache{16384};
    QSet<int> textPending;
    PdfCursor anchor, cursor;
    bool selecting=false, selection=false, allSelected=false;
    quint64 selectionRevision=0;
    PdfCursor cursorAt(const QPointF &point) const {
        const QPointF location=point+QPointF(horizontalScrollBar()->value(),verticalScrollBar()->value());
        for(int i=0;i<pages.size();++i)
            if(location.y()<=pages[i].bottom() || i==pages.size()-1)
                return {i,(location-pages[i].topLeft())/scale};
        return {};
    }
    void requestText(int page) {
        if(!session || textCache.contains(page) || textPending.contains(page))return;
        textPending.insert(page); auto state=session;QPointer<PdfCanvas> guard(this);
        QThreadPool::globalInstance()->start([state,page,guard] {
            PdfTextLayer layer;
            {QMutexLocker lock(&state->mutex); if(!state->cancelled) {auto p=state->document->page(page);layer=extractText(p.get());}}
            QMetaObject::invokeMethod(qApp,[guard,state,page,layer=std::move(layer)]() mutable {
                if(!guard || guard->session!=state)return;
                guard->textPending.remove(page);
                const int cost=std::max<qsizetype>(1,(layer.text.size()*2+layer.glyphs.size()*sizeof(PdfGlyph))/1024);
                guard->textCache.insert(page,new PdfTextLayer(std::move(layer)),cost);guard->viewport()->update();
            },Qt::QueuedConnection);
        });
    }
    std::pair<PdfCursor,PdfCursor> orderedSelection() const {
        auto a=anchor,b=cursor;
        bool reverse=a.page>b.page;
        if(a.page==b.page) {
            if(const auto *layer=textCache.object(a.page))reverse=textOffset(*layer,a.point)>textOffset(*layer,b.point);
            else reverse=a.point.y()>b.point.y()+2 || (std::abs(a.point.y()-b.point.y())<=2 && a.point.x()>b.point.x());
        }
        if(reverse)std::swap(a,b);
        return {a,b};
    }
    void copySelection() {
        if(!selection || !session)return;
        const auto [a,b]=orderedSelection(); if(a.page<0 || b.page<0)return;
        auto state=session;const auto revision=selectionRevision;const bool all=allSelected;QPointer<PdfCanvas> guard(this);
        QThreadPool::globalInstance()->start([state,a,b,revision,all,guard] {
            QString text;
            for(int page=a.page;page<=b.page && text.size()<2*1024*1024 && !state->cancelled;++page) {
                PdfTextLayer layer;
                {QMutexLocker lock(&state->mutex);if(state->cancelled)break;auto p=state->document->page(page);layer=extractText(p.get());}
                const int begin=page==a.page && !all?textOffset(layer,a.point):0;
                const int end=page==b.page && !all?textOffset(layer,b.point):int(layer.text.size());
                if(!text.isEmpty())text+=QLatin1Char('\n');
                text+=layer.text.mid(std::min(begin,end),std::abs(end-begin)).left(2*1024*1024-text.size());
            }
            QMetaObject::invokeMethod(qApp,[guard,state,revision,text] {
                if(guard && guard->session==state && guard->selectionRevision==revision && !text.isEmpty())QApplication::clipboard()->setText(text);
            },Qt::QueuedConnection);
        });
    }
    void clearSelection() {selecting=false;selection=false;allSelected=false;anchor={};cursor={};++selectionRevision;viewport()->update();}
    void selectAll() {
        if(!session || pages.isEmpty())return;
        anchor={0,QPointF(-1,-1)};cursor={int(pages.size())-1,QPointF(session->sizes.last().width()+1,session->sizes.last().height()+1)};
        selection=true;allSelected=true;++selectionRevision;viewport()->update();
    }
    void recalc()
    {
        if (!session)
            return;
        qreal widest = 1;
        for (auto size : session->sizes)
            widest = std::max(widest, size.width());
        if (fit)
            scale = std::clamp((viewport()->width() - 32) / widest, 0.05, 4.0);
        ++session->revision;
        pending.clear();
        failedPages.clear();
        cache.clear();
        pages.clear();
        qreal y = 16, width = std::max<qreal>(viewport()->width(), widest * scale + 32);
        for (auto size : session->sizes) {
            const auto s = size * scale;
            pages.append(QRectF((width - s.width()) / 2, y, s.width(), s.height()));
            y += s.height() + 16;
        }
        verticalScrollBar()->setPageStep(viewport()->height());
        verticalScrollBar()->setRange(0, int(std::min<qreal>(y, INT_MAX / 2)) - viewport()->height());
        horizontalScrollBar()->setPageStep(viewport()->width());
        horizontalScrollBar()->setRange(0, int(width) - viewport()->width());
        viewport()->update();
    }
    void zoomTo(qreal value)
    {
        const qreal fraction = qreal(verticalScrollBar()->value()) / std::max(1, verticalScrollBar()->maximum());
        fit = false;
        scale = std::clamp(value, 0.05, 4.0);
        recalc();
        verticalScrollBar()->setValue(qRound(fraction * verticalScrollBar()->maximum()));
    }

protected:
    void mousePressEvent(QMouseEvent *e) override {
        if(e->button()==Qt::LeftButton && !(e->modifiers() & Qt::AltModifier) && session) {
            anchor=cursor=cursorAt(e->position());allSelected=false;selecting=selection=true;++selectionRevision;
            if(anchor.page>=0)requestText(anchor.page);
            viewport()->setCursor(Qt::IBeamCursor);viewport()->update();e->accept();return;
        }
        QAbstractScrollArea::mousePressEvent(e);
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if(selecting && (e->buttons() & Qt::LeftButton)) {
            cursor=cursorAt(e->position());++selectionRevision;
            if(cursor.page>=0)requestText(cursor.page);
            if(e->position().y()<0)verticalScrollBar()->setValue(verticalScrollBar()->value()-20);
            else if(e->position().y()>viewport()->height())verticalScrollBar()->setValue(verticalScrollBar()->value()+20);
            viewport()->update();e->accept();return;
        }
        QAbstractScrollArea::mouseMoveEvent(e);
    }
    void mouseReleaseEvent(QMouseEvent *e) override {
        if(e->button()==Qt::LeftButton && selecting) {cursor=cursorAt(e->position());selecting=false;++selectionRevision;viewport()->update();e->accept();return;}
        QAbstractScrollArea::mouseReleaseEvent(e);
    }
    void resizeEvent(QResizeEvent* e) override
    {
        QAbstractScrollArea::resizeEvent(e);
        if (fit)
            recalc();
    }
    void wheelEvent(QWheelEvent* e) override
    {
        if (e->modifiers() & Qt::ControlModifier) {
            zoomTo(scale * std::pow(1.2, (e->angleDelta().y() ? e->angleDelta().y() / 120.0 : e->pixelDelta().y() / 60.0)));
            e->accept();
        } else
            QAbstractScrollArea::wheelEvent(e);
    }
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(viewport());
        painter.fillRect(viewport()->rect(), QColor(75, 75, 75));
        if (!session)
            return;
        const QPointF scroll(horizontalScrollBar()->value(), verticalScrollBar()->value());
        const QRectF visible(scroll, QSizeF(viewport()->size()));
        for (int i = 0; i < pages.size(); ++i) {
            if (!pages[i].intersects(visible.adjusted(0, -80, 0, 80)))
                continue;
            const QRectF target = pages[i].translated(-scroll);
            painter.fillRect(target, Qt::white);
            if (failedPages.contains(i)) {
                painter.setPen(Qt::red);
                painter.drawText(target, Qt::AlignCenter, QStringLiteral("Cannot render this page"));
            } else if (const auto* image = cache.object(i))
                painter.drawImage(target, *image);
            else {
                painter.setPen(Qt::darkGray);
                painter.drawText(target, Qt::AlignCenter, QStringLiteral("%1…").arg(i + 1));
                requestPage(i);
            }
            if(selection && anchor.page>=0 && cursor.page>=0) {
                const auto [a,b]=orderedSelection();
                if(i>=a.page && i<=b.page) {
                    if(const auto *layer=textCache.object(i)) {
                        const int first=i==a.page && !allSelected?textOffset(*layer,a.point):0;
                        const int last=i==b.page && !allSelected?textOffset(*layer,b.point):int(layer->text.size());
                        painter.setPen(Qt::NoPen);painter.setBrush(QColor(48,140,225,95));
                        for(const auto &glyph:layer->glyphs) if(glyph.offset>=first && glyph.offset<last) {
                            const QRectF box(target.topLeft()+glyph.box.topLeft()*scale,glyph.box.size()*scale);
                            painter.drawRect(box);
                        }
                    } else requestText(i);
                }
            }
        }
    }

private:
    void requestPage(int page)
    {
        if (pending.contains(page) || !session)
            return;
        pending.insert(page);
        auto state = session;
        const auto revision = state->revision.load();
        const qreal resolution = 72 * scale * devicePixelRatioF();
        QPointer<PdfCanvas> guard(this);
        QThreadPool::globalInstance()->start([state, revision, page, resolution, guard] {
            QImage image;
            {
                QMutexLocker lock(&state->mutex);
                if (state->cancelled || state->revision != revision)
                    return;
                auto p = state->document->page(page);
                if (p) {
                    // Limit each raster to 16 MiB even for pathological page sizes.
                    const QSizeF size = p->pageSizeF();
                    const qreal factor = std::min(
                        1.0, std::sqrt((4.0 * 1024 * 1024) / (size.width() * size.height() * resolution * resolution / (72 * 72))));
                    const PdfRenderCancellation cancellation { state.get(), revision };
                    image = p->renderToImage(resolution * factor, resolution * factor, -1, -1, -1, -1, Poppler::Page::Rotate0, nullptr,
                        nullptr, abortPdfRender, QVariant::fromValue(reinterpret_cast<quintptr>(&cancellation)));
                }
            }
            QMetaObject::invokeMethod(
                qApp,
                [guard, state, revision, page, image] {
                    if (!guard || guard->session != state || state->revision != revision)
                        return;
                    guard->pending.remove(page);
                    if (!image.isNull())
                        guard->cache.insert(page, new QImage(image), std::max<qsizetype>(1, image.sizeInBytes() / 1024));
                    else
                        guard->failedPages.insert(page);
                    guard->viewport()->update();
                },
                Qt::QueuedConnection);
        });
    }
};
PdfView::PdfView(QWidget* parent, bool accelerateVerticalWheel)
    : ContentView(parent)
    , m_canvas(new PdfCanvas(this))
    , m_text(new QPlainTextEdit(this))
    , m_accelerateVerticalWheel(accelerateVerticalWheel)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_canvas);
    layout->addWidget(m_text);
    m_canvas->setFrameShape(QFrame::NoFrame);
    m_text->setFrameShape(QFrame::NoFrame);
    m_text->setContextMenuPolicy(Qt::NoContextMenu);
    m_text->setReadOnly(true);
    m_text->setFocusPolicy(Qt::NoFocus);
    m_text->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    m_text->hide();
    enableDocumentDragging(m_canvas->viewport());
    enableDocumentDragging(m_text->viewport());
    m_canvas->verticalScrollBar()->installEventFilter(this);
    m_text->verticalScrollBar()->installEventFilter(this);
}
PdfView::~PdfView() { unload(); }
bool PdfView::eventFilter(QObject* watched, QEvent* event)
{
    if(m_tuningMode && watched==m_canvas->viewport()
        && (event->type()==QEvent::MouseButtonPress || event->type()==QEvent::MouseButtonRelease)) {
        auto *mouse=static_cast<QMouseEvent*>(event);
        if(mouse->button()==Qt::LeftButton && !(mouse->modifiers() & Qt::AltModifier)) {
            // Open after release: a popup shown during press can consume the
            // matching release as an outside click and immediately disappear.
            if(event->type()==QEvent::MouseButtonRelease) {
                if(m_scrollPopup && m_scrollPopup->isVisible())m_scrollPopup->hide();
                else showScrollSettings();
            }
            return true;
        }
    }
    if (m_accelerateVerticalWheel && !m_forwardingWheel && event->type() == QEvent::Wheel
        && (watched == m_canvas->viewport() || watched == m_text->viewport()
            || watched == m_canvas->verticalScrollBar() || watched == m_text->verticalScrollBar())) {
        auto* wheel = static_cast<QWheelEvent*>(event);
        const QPoint angle = wheel->angleDelta();
        const QPoint pixels = wheel->pixelDelta();
        const QPoint direction = angle.isNull() ? pixels : angle;
        // Keep Qt's original axis selection and leave Ctrl-wheel zoom untouched.
        if (!(wheel->modifiers() & Qt::ControlModifier) && direction.y() != 0
            && std::abs(direction.y()) >= std::abs(direction.x())) {
            QScopedValueRollback<bool> forwarding(m_forwardingWheel, true);
            bool accepted = false;
            // Repeat the original vertical step: Qt caps a multiplied wheel
            // delta to one page. Forward the horizontal component only once.
            for (int step = 0; step < m_scrollMultiplier; ++step) {
                QWheelEvent accelerated(wheel->position(), wheel->globalPosition(),
                    QPoint(step ? 0 : pixels.x(), pixels.y()),
                    QPoint(step ? 0 : angle.x(), angle.y()),
                    wheel->buttons(), wheel->modifiers(), wheel->phase(), wheel->inverted(),
                    wheel->source(), wheel->pointingDevice());
                accelerated.setTimestamp(wheel->timestamp());
                QApplication::sendEvent(watched, &accelerated);
                accepted |= accelerated.isAccepted();
            }
            wheel->setAccepted(accepted);
            return true;
        }
    }
    return ContentView::eventFilter(watched, event);
}
void PdfView::resetPresentation()
{
    const auto font=QApplication::font("QPlainTextEdit");
    m_text->setFont(font); m_text->document()->setDefaultFont(font);
    setReflow(false); m_canvas->fit=true; m_canvas->recalc();
    m_canvas->verticalScrollBar()->setValue(0); m_canvas->horizontalScrollBar()->setValue(0);
}
void PdfView::unload()
{
    ++m_generation;
    if (m_session)
        m_session->cancelled = true;
    m_session.reset();
    m_canvas->session.reset();
    m_canvas->pages.clear();
    m_canvas->cache.clear();
    m_canvas->textCache.clear();m_canvas->textPending.clear();m_canvas->clearSelection();
    m_canvas->pending.clear();
    m_canvas->viewport()->update();
    m_text->clear();
    m_text->hide();
    m_canvas->show();
    setToolTip({});
    m_canvas->verticalScrollBar()->setValue(0);
    m_reflowRequested = false;
    setTuningMode(false);
}
void PdfView::load(const PreviewItem& item)
{
    unload();
    const auto generation = m_generation;
    auto session = std::make_shared<PdfSession>();
    m_session = session;
    QPointer<PdfView> guard(this);
    setToolTip(tr_("Loading…"));
    QThreadPool::globalInstance()->start([session, generation, guard, path = item.path] {
        if (session->cancelled)
            return;
        QString error;
        session->document = Poppler::Document::load(path);
        if (!session->document)
            error = tr_("The PDF is damaged or cannot be read");
        else if (session->document->isLocked())
            error = tr_("This PDF is password protected; unlock it in a PDF application first");
        else if (session->document->numPages() > 20000)
            error = tr_("PDF exceeds the preview limit of 20,000 pages");
        else {
            session->document->setRenderHint(Poppler::Document::Antialiasing);
            session->document->setRenderHint(Poppler::Document::TextAntialiasing);
            for (int i = 0; i < session->document->numPages() && !session->cancelled; ++i) {
                auto page = session->document->page(i);
                const QSizeF size = page ? page->pageSizeF() : QSizeF();
                if (size.isEmpty()) {
                    error = tr_("The PDF contains an invalid page");
                    break;
                }
                session->sizes.append(size);
            }
            if (session->sizes.isEmpty() && error.isEmpty())
                error = tr_("The PDF has no pages");
        }
        if (session->cancelled)
            return;
        QMetaObject::invokeMethod(
            qApp,
            [guard, session, generation, error] {
                if (!guard || guard->m_generation != generation)
                    return;
                if (!error.isEmpty()) {
                    Q_EMIT guard->failed(error);
                    return;
                }
                guard->m_canvas->session = session;
                guard->m_canvas->fit = true;
                guard->m_canvas->recalc();
                guard->setToolTip(tr_("%1 pages").arg(session->sizes.size()));
                Q_EMIT guard->ready();
            },
            Qt::QueuedConnection);
    });
}
int PdfView::pageCount() const { return m_canvas->session ? m_canvas->session->sizes.size() : 0; }
int PdfView::cachedPages() const { return m_canvas->cache.size(); }
qreal PdfView::zoom() const { return m_canvas->scale; }
void PdfView::setZoom(qreal value) { m_canvas->zoomTo(value); }
bool PdfView::isReflow() const { return !m_text->isHidden(); }
bool PdfView::handleKey(QKeyEvent* e)
{
    if (e->matches(QKeySequence::Copy)) { if(isReflow()) m_text->copy();else m_canvas->copySelection();return true; }
    if (e->matches(QKeySequence::SelectAll)) { if(isReflow()) m_text->selectAll();else m_canvas->selectAll();return true; }
    if (e->key() == Qt::Key_R && e->modifiers()==Qt::NoModifier) {
        setReflow(!m_reflowRequested); return true;
    }
    if ((e->key() == Qt::Key_0 || e->key() == Qt::Key_F) && e->modifiers()==Qt::NoModifier) {
        m_canvas->fit=true; m_canvas->recalc(); return true;
    }
    if (e->key() == Qt::Key_Plus || e->key() == Qt::Key_Equal) {
        setZoom(zoom() * 1.2);
        return true;
    }
    if (e->key() == Qt::Key_Minus) {
        setZoom(zoom() / 1.2);
        return true;
    }
    return false;
}
void PdfView::setReflow(bool enabled)
{
    m_reflowRequested = enabled;
    if (!enabled) {
        m_text->hide();
        m_canvas->show();
        return;
    }
    if (!m_canvas->session) {
        m_reflowRequested = false;
        return;
    }
    const auto state = m_session;
    const auto generation = m_generation;
    QPointer<PdfView> guard(this);
    setToolTip(tr_("Extracting text…"));
    QThreadPool::globalInstance()->start([state, generation, guard] {
        QString text;
        {
            QMutexLocker lock(&state->mutex);
            for (int i = 0; i < state->sizes.size() && !state->cancelled && text.size() < 2 * 1024 * 1024; ++i) {
                auto page = state->document->page(i);
                if (page)
                    text += page->text(QRectF()) + QLatin1Char('\n');
            }
        }
        QMetaObject::invokeMethod(
            qApp,
            [guard, state, generation, text] {
                if (!guard || guard->m_generation != generation || !guard->m_reflowRequested)
                    return;
                if (text.trimmed().isEmpty()) {
                    guard->setToolTip(tr_("No text layer; showing pages"));
                    guard->m_reflowRequested = false;
                    return;
                }
                guard->m_text->setPlainText(text);
                guard->m_canvas->hide();
                guard->m_text->show();
                guard->setToolTip(text.size() >= 2 * 1024 * 1024
                        ? tr_("Reflow: first 2 MiB of text (use pages for the full document)")
                        : tr_("Text reflow (layout simplified)"));
            },
            Qt::QueuedConnection);
    });
}
}

namespace KDEGlance {
void PdfView::setScrollMultiplier(int value) {m_scrollMultiplier=std::clamp(value,1,100);}
void PdfView::setTuningMode(bool enabled) {
    m_tuningMode=enabled;
    if(!enabled && !m_tuningBadge)return;
    if(!m_tuningBadge) {
        m_tuningBadge=new QLabel(this);m_tuningBadge->setObjectName(QStringLiteral("pdfTuningBadge"));
        m_tuningBadge->setFixedSize(6,6);m_tuningBadge->move(12,12);
        m_tuningBadge->setStyleSheet(QStringLiteral("background:#78b5d6;border-radius:3px;"));
        m_tuningBadge->setToolTip(tr_("PDF tuning · Ctrl+Shift+S"));
        m_tuningBadge->setAccessibleName(tr_("PDF tuning · Ctrl+Shift+S"));
    }
    m_tuningBadge->setVisible(enabled);m_tuningBadge->raise();
    if(!enabled && m_scrollPopup)m_scrollPopup->hide();
}
void PdfView::resizeEvent(QResizeEvent *event)
{
    ContentView::resizeEvent(event);
    if (m_scrollPopup && !m_scrollPopup->isHidden())
        positionScrollSettings();
}

void PdfView::positionScrollSettings()
{
    auto *panel = m_scrollPopup;
    panel->resize(std::min(278, std::max(0, width() - 16)),
                  panel->sizeHint().height());
    panel->move((width() - panel->width()) / 2, std::max(0, height() - panel->height() - 22));
}

void PdfView::showScrollSettings() {
    if(!m_scrollPopup) {
        // Keep the panel inside the preview. Native popup grabs require a
        // compositor input serial and can steal focus on Wayland.
        auto *popup=new QFrame(this);m_scrollPopup=popup;popup->setObjectName(QStringLiteral("pdfScrollSettings"));
        popup->setStyleSheet(QStringLiteral("QFrame#pdfScrollSettings{background:rgba(17,21,28,218);border:1px solid rgba(255,255,255,35);border-radius:16px;}"));
        auto *layout=new QHBoxLayout(popup);layout->setContentsMargins(18,8,10,8);layout->setSpacing(12);
        auto *slider=new QSlider(Qt::Horizontal,popup);slider->setObjectName(QStringLiteral("pdfScrollMultiplier"));
        slider->setRange(1,100);slider->setValue(m_scrollMultiplier);slider->setMaximumWidth(166);slider->setFixedHeight(28);slider->setToolTip(tr_("PDF scroll speed"));
        slider->setStyleSheet(QStringLiteral(
            "QSlider{background:transparent;}"
            "QSlider::groove:horizontal{height:4px;background:rgba(255,255,255,78);border-radius:2px;}"
            "QSlider::sub-page:horizontal{background:palette(highlight);border-radius:2px;}"
            "QSlider::handle:horizontal{width:12px;margin:-4px 0;background:white;border-radius:6px;}"
        ));
        layout->addWidget(slider, 1);
        auto *value=new QLabel(popup);value->setObjectName(QStringLiteral("pdfScrollValue"));
        value->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
        value->setStyleSheet(QStringLiteral("color:white;background:transparent;font-weight:600;"));
        value->ensurePolished();
        value->setFixedWidth(value->fontMetrics().horizontalAdvance(QStringLiteral("188%")) + 2);
        layout->addWidget(value);
        auto update=[value](int speed){value->setText(QStringLiteral("%1%").arg(qRound(speed*100.0/54)));};update(m_scrollMultiplier);
        connect(slider,&QSlider::valueChanged,this,[this,update](int speed){setScrollMultiplier(speed);update(speed);Q_EMIT scrollMultiplierChanged(speed);});
        auto *reset=new OverlayButton(int(Style::Glyph::RotateLeft),popup);reset->setObjectName(QStringLiteral("pdfScrollReset"));
        reset->setFixedSize(28,28);reset->setBackdrop(false);reset->setToolTip(tr_("Default"));layout->addWidget(reset);
        connect(reset,&QAbstractButton::clicked,slider,[slider]{slider->setValue(54);});
    }
    positionScrollSettings();
    m_scrollPopup->show();m_scrollPopup->raise();
}
}
