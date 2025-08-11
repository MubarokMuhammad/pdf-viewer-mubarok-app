#include "custompdfview.h"
#include <QDebug>
#include <QApplication>
#include <QPdfView>
#include <QPdfDocument>
#include <QPdfPageNavigator>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPointF>
#include <QRectF>
#include <QWidget>
#include <QSizeF>
#include <Qt>
#include <QtGlobal>
#include <QtMath>
#include <QRubberBand>
#include <QPalette>
#include <QBrush>
#include <QColor>
#include <QLabel>
#include <QScrollBar>
#include <QToolTip>

CustomPdfView::CustomPdfView(QWidget *parent)
    : QPdfView(parent)
    , m_isSelecting(false)
    , m_hasSelection(false)
    , m_rubberBand(nullptr)
    , m_highlightOverlay(nullptr)
{
    QWidget::setMouseTracking(true);
    QAbstractScrollArea::viewport()->setMouseTracking(true);
    
    // Initialize highlight overlay
    m_highlightOverlay = new QLabel(QAbstractScrollArea::viewport());
    m_highlightOverlay->setStyleSheet("background-color: rgba(0, 123, 255, 128);");
    m_highlightOverlay->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_highlightOverlay->setParent(QAbstractScrollArea::viewport());
    m_highlightOverlay->hide();
    m_highlightOverlay->raise();
}

// Helper to find page index at given widget point (considering MultiPage layout)
static int pageIndexAtPoint(QPdfView* view, const QPointF& widgetPoint, qreal* outTopOffsetPx = nullptr)
{
    if (!view || !view->document()) return -1;

    const int pageCount = view->document()->pageCount();
    if (pageCount <= 0) return -1;

    const qreal zoom = view->zoomFactor();
    const QMargins margins = view->documentMargins();
    const int spacing = view->pageMode() == QPdfView::PageMode::MultiPage ? view->pageSpacing() : 0;

    const QRectF viewportRect = view->viewport()->rect();
    const qreal scrollX = view->horizontalScrollBar() ? view->horizontalScrollBar()->value() : 0.0;
    const qreal scrollY = view->verticalScrollBar() ? view->verticalScrollBar()->value() : 0.0;

    // Effective point in content coordinates (viewport + scroll)
    const QPointF contentPt = widgetPoint + QPointF(scrollX, scrollY);

    // Pages are centered horizontally; compute content width per page to get horizontal offset
    // We'll scan vertically to find the page whose vertical band contains contentPt.y()
    qreal yCursor = margins.top();

    for (int i = 0; i < pageCount; ++i) {
        const QSizeF pagePts = view->document()->pagePointSize(i);
        const QSizeF pagePx = pagePts * zoom;

        // Each page is centered horizontally; compute its left offset within content width
        // But we don't actually need X to determine the page; just Y band check
        const qreal pageTop = yCursor;
        const qreal pageBottom = yCursor + pagePx.height();

        if (contentPt.y() >= pageTop && contentPt.y() <= pageBottom) {
            if (outTopOffsetPx) *outTopOffsetPx = pageTop;
            return i;
        }

        yCursor = pageBottom + spacing; // add spacing between pages
    }

    // If not found (e.g., below last page area), return last page as fallback
    if (outTopOffsetPx) *outTopOffsetPx = yCursor;
    return qMin(pageCount - 1, qMax(0, view->pageNavigator()->currentPage()));
}

void CustomPdfView::mousePressEvent(QMouseEvent *event) {
    qDebug() << "CustomPdfView::mousePressEvent called with button:" << event->button();
    
    if (event->button() == Qt::LeftButton) {
        QPointF widgetPoint = event->pos();
        m_selectionStart = widgetPoint;
        m_widgetSelectionStart = widgetPoint;
        
        // Determine which page was clicked in MultiPage mode and compute PDF coords relative to that page
        qreal pageTopOffsetPx = 0.0;
        int clickedPage = pageIndexAtPoint(this, widgetPoint, &pageTopOffsetPx);
        if (clickedPage >= 0) {
            QSizeF pageSizePts = QPdfView::document()->pagePointSize(clickedPage);
            qreal zoomFactor = QPdfView::zoomFactor();
            QRectF viewportRect = QAbstractScrollArea::viewport()->rect();
            
            // Calculate the actual displayed page size
            QSizeF displaySize = pageSizePts * zoomFactor;
            
            // Horizontal centering offset
            qreal offsetX = qMax(0.0, (viewportRect.width() - displaySize.width()) / 2.0);
            
            // Scroll position
            qreal scrollX = horizontalScrollBar() ? horizontalScrollBar()->value() : 0.0;
            qreal scrollY = verticalScrollBar() ? verticalScrollBar()->value() : 0.0;
            
            // Convert widget to page-relative PDF coordinates (points)
            const qreal xPts = (widgetPoint.x() - offsetX + scrollX) / zoomFactor;
            const qreal yPts = (widgetPoint.y() + scrollY - pageTopOffsetPx) / zoomFactor; // remove page's top offset
            QPointF pdfPoint(xPts, yPts);
            
            qDebug() << "mousePressEvent: widget point=" << widgetPoint << ", page=" << clickedPage << ", PDF point=" << pdfPoint;
            
            m_selectionStart = pdfPoint;
            m_selectionEnd = pdfPoint;
            m_widgetSelectionEnd = widgetPoint;
            
            m_isSelecting = true;
            
            if (m_highlightOverlay) {
                m_highlightOverlay->hide();
            }
        }
    }
    
    QPdfView::mousePressEvent(event);
}

void CustomPdfView::mouseReleaseEvent(QMouseEvent *event)
{
    qDebug() << "CustomPdfView::mouseReleaseEvent called with button:" << event->button();
    
    if (event->button() == Qt::LeftButton && m_isSelecting) {
        qDebug() << "Left button released, was selecting:" << m_isSelecting;
        
        m_isSelecting = false;
        
        // Create selection rectangles
        QRectF widgetSelection(m_widgetSelectionStart, m_widgetSelectionEnd);
        widgetSelection = widgetSelection.normalized();
        
        // Determine clicked page to map widget->PDF correctly
        qreal pageTopOffsetPx = 0.0;
        int pageIndex = pageIndexAtPoint(this, m_widgetSelectionStart, &pageTopOffsetPx);
        qreal zoomFactor = QPdfView::zoomFactor();
        QSizeF pageSize = QPdfView::document()->pagePointSize(pageIndex >= 0 ? pageIndex : 0);
        QRectF viewportRect = QAbstractScrollArea::viewport()->rect();
        
        // Calculate the actual displayed page size
        QSizeF displaySize = pageSize * zoomFactor;
        
        // Horizontal centering offset
        qreal offsetX = qMax(0.0, (viewportRect.width() - displaySize.width()) / 2.0);
        
        // Add scroll position to account for scrolling
        qreal scrollX = horizontalScrollBar() ? horizontalScrollBar()->value() : 0.0;
        qreal scrollY = verticalScrollBar() ? verticalScrollBar()->value() : 0.0;
        
        qDebug() << "Zoom factor:" << zoomFactor << "Page size:" << pageSize;
        qDebug() << "Viewport rect:" << viewportRect << "Display size:" << displaySize;
        qDebug() << "Offset X:" << offsetX << "Page top offset (px):" << pageTopOffsetPx;
        qDebug() << "Scroll X:" << scrollX << "Scroll Y:" << scrollY;
        qDebug() << "Widget coords - start:" << m_widgetSelectionStart << "end:" << m_widgetSelectionEnd;
        
        // Convert widget coordinates to page-relative PDF coordinates
        QPointF pdfStart((m_widgetSelectionStart.x() - offsetX + scrollX) / zoomFactor, (m_widgetSelectionStart.y() + scrollY - pageTopOffsetPx) / zoomFactor);
        QPointF pdfEnd((m_widgetSelectionEnd.x() - offsetX + scrollX) / zoomFactor, (m_widgetSelectionEnd.y() + scrollY - pageTopOffsetPx) / zoomFactor);
        
        qDebug() << "PDF coords - start:" << pdfStart << "end:" << pdfEnd;
        
        QRectF pdfSelection(pdfStart, pdfEnd);
        pdfSelection = pdfSelection.normalized();
        
        qDebug() << "Widget selection rectangle:" << widgetSelection << "width:" << widgetSelection.width() << "height:" << widgetSelection.height();
        
        if (widgetSelection.width() > 5 || widgetSelection.height() > 5) {
            m_currentSelection = pdfSelection;
            m_hasSelection = true;
            
            // Emit signal with PDF coordinates for text selection
            qDebug() << "Emitting selectionChanged signal with PDF coords:" << pdfSelection;
            emit selectionChanged(pdfSelection);
        } else {
            qDebug() << "Selection too small, emitting clicked signal instead";
            m_hasSelection = false;
            hideSelectionHighlight();
            
            // Emit both signals: with and without page index for backward compatibility
            QPointF clickPosition = pdfStart; // page-relative PDF coordinates
            qDebug() << "Emitting clickedWithPage (page, coords):" << pageIndex << clickPosition;
            emit clickedWithPage(pageIndex, clickPosition);
            emit clicked(clickPosition);
        }
    }
    
    QPdfView::mouseReleaseEvent(event);
}

void CustomPdfView::mouseMoveEvent(QMouseEvent *event)
{
    if (m_isSelecting && event->buttons() & Qt::LeftButton) {
        QPointF widgetPoint = event->pos();
        m_widgetSelectionEnd = widgetPoint;
        
        // Convert widget coordinates to PDF coordinates properly
        int currentPage = QPdfView::pageNavigator()->currentPage();
        if (currentPage >= 0) {
            QSizeF pageSize = QPdfView::document()->pagePointSize(currentPage);
            qreal zoomFactor = QPdfView::zoomFactor();
            QRectF viewportRect = QAbstractScrollArea::viewport()->rect();
            
            // Calculate the actual displayed page size
            QSizeF displaySize = pageSize * zoomFactor;
            
            // Calculate offset to center the page in viewport if needed
            qreal offsetX = qMax(0.0, (viewportRect.width() - displaySize.width()) / 2.0);
            qreal offsetY = qMax(0.0, (viewportRect.height() - displaySize.height()) / 2.0);
            
            // Add scroll position to account for scrolling
            qreal scrollX = horizontalScrollBar() ? horizontalScrollBar()->value() : 0.0;
            qreal scrollY = verticalScrollBar() ? verticalScrollBar()->value() : 0.0;
            
            QPointF pdfPoint = QPointF((widgetPoint.x() - offsetX + scrollX) / zoomFactor, (widgetPoint.y() - offsetY + scrollY) / zoomFactor);
            m_selectionEnd = pdfPoint;
            
            qDebug() << "CustomPdfView::mouseMoveEvent - selecting, position:" << QPoint(static_cast<int>(widgetPoint.x()), static_cast<int>(widgetPoint.y()));
        }
    }
    
    QPdfView::mouseMoveEvent(event);
}

void CustomPdfView::paintEvent(QPaintEvent *event)
{
    // Call parent implementation first to draw the PDF
    QPdfView::paintEvent(event);
    
    qDebug() << "paintEvent called, hasSelection:" << m_hasSelection;
    
    // Reposition any existing note overlays
    if (!m_noteOverlays.isEmpty() && document()) {
        const qreal zoom = zoomFactor();
        const QRect viewportRect = QAbstractScrollArea::viewport()->rect();
        const QMargins margins = documentMargins();
        const int spacing = pageMode() == QPdfView::PageMode::MultiPage ? pageSpacing() : 0;
        qreal scrollX = horizontalScrollBar() ? horizontalScrollBar()->value() : 0.0;
        qreal scrollY = verticalScrollBar() ? verticalScrollBar()->value() : 0.0;

        for (auto &ov : m_noteOverlays) {
            if (!ov.widget) continue;
            QSizeF pagePts = document()->pagePointSize(ov.pageIndex);
            QSizeF displaySize = pagePts * zoom;

            // compute page top Y
            qreal yCursor = margins.top();
            for (int i = 0; i < ov.pageIndex; ++i) {
                const QSizeF prevPts = document()->pagePointSize(i);
                yCursor += prevPts.height() * zoom + spacing;
            }
            qreal pageTopOffsetPx = yCursor;

            qreal offsetX = qMax(0.0, (viewportRect.width() - displaySize.width()) / 2.0);

            QPoint widgetPos(
                static_cast<int>(offsetX + ov.pdfPosition.x() * zoom - scrollX),
                static_cast<int>(pageTopOffsetPx + ov.pdfPosition.y() * zoom - scrollY)
            );

            ov.widget->move(widgetPos - QPoint(ov.widget->width() / 2, ov.widget->height() / 2));
        }
    }
}

void CustomPdfView::showSelectionHighlight(const QRectF& pdfSelection)
{
    qDebug() << "showSelectionHighlight called with:" << pdfSelection;
    
    if (!m_highlightOverlay) {
        qDebug() << "showSelectionHighlight: overlay is null";
        return;
    }
    
    int currentPage = QPdfView::pageNavigator()->currentPage();
    if (currentPage < 0 || !QPdfView::document()) {
        qDebug() << "showSelectionHighlight: invalid current page or no document";
        return;
    }
    
    // Get the page size in points
    QSizeF pageSize = QPdfView::document()->pagePointSize(currentPage);
    
    // Get the current zoom factor and viewport
    qreal zoom = QPdfView::zoomFactor();
    QRectF viewportRect = QAbstractScrollArea::viewport()->rect();
    
    // Calculate the actual displayed page size
    QSizeF displaySize = pageSize * zoom;
    
    // Calculate offset to center the page in viewport if needed
    qreal offsetX = qMax(0.0, (viewportRect.width() - displaySize.width()) / 2.0);
    qreal offsetY = qMax(0.0, (viewportRect.height() - displaySize.height()) / 2.0);

    // Add scroll position to account for scrolling
    qreal scrollX = horizontalScrollBar() ? horizontalScrollBar()->value() : 0.0;
    qreal scrollY = verticalScrollBar() ? verticalScrollBar()->value() : 0.0;
    
    // Convert PDF coordinates to widget coordinates
    QRectF widgetSelection;
    widgetSelection.setX(pdfSelection.x() * zoom + offsetX - scrollX);
    widgetSelection.setY(pdfSelection.y() * zoom + offsetY - scrollY);
    widgetSelection.setWidth(pdfSelection.width() * zoom);
    widgetSelection.setHeight(pdfSelection.height() * zoom);
    
    qDebug() << "Converted to widget coordinates:" << widgetSelection;
    
    // Set the overlay geometry and show it
    m_highlightOverlay->setGeometry(widgetSelection.toRect());
    m_highlightOverlay->show();
    m_highlightOverlay->raise();
    
    qDebug() << "Overlay highlight shown at:" << widgetSelection.toRect();
}

void CustomPdfView::showWidgetSelectionHighlight(const QRectF& widgetSelection)
{
    qDebug() << "showWidgetSelectionHighlight called with:" << widgetSelection;
    
    if (!m_highlightOverlay) {
        qDebug() << "showWidgetSelectionHighlight: overlay is null";
        return;
    }
    
    // Use widget coordinates directly without conversion
    QRect overlayRect = widgetSelection.toRect();
    
    qDebug() << "Widget overlay highlight shown at:" << overlayRect;
    
    m_highlightOverlay->setGeometry(overlayRect);
    m_highlightOverlay->show();
    m_hasSelection = true;
    
    // Force a repaint
    update();
}

void CustomPdfView::showTextBasedHighlight(const QRectF& textBounds) {
    qDebug() << "showTextBasedHighlight called with text bounds:" << textBounds;
    
    if (!m_highlightOverlay) {
        qDebug() << "showTextBasedHighlight: overlay is null";
        return;
    }
    
    // Convert text bounds from PDF coordinates to widget coordinates
    int currentPage = QPdfView::pageNavigator()->currentPage();
    if (currentPage < 0 || !QPdfView::document()) {
        qDebug() << "showTextBasedHighlight: invalid current page or no document";
        return;
    }
    
    // Get page size and zoom factor for coordinate conversion
    QSizeF pageSize = QPdfView::document()->pagePointSize(currentPage);
    qreal zoomFactor = QPdfView::zoomFactor();
    QRectF viewportRect = QAbstractScrollArea::viewport()->rect();
    
    // Calculate the actual displayed page size
    QSizeF displaySize = pageSize * zoomFactor;
    
    // Calculate offset to center the page in viewport if needed
    qreal offsetX = qMax(0.0, (viewportRect.width() - displaySize.width()) / 2.0);
    qreal offsetY = qMax(0.0, (viewportRect.height() - displaySize.height()) / 2.0);

    // Add scroll position to account for scrolling
    qreal scrollX = horizontalScrollBar() ? horizontalScrollBar()->value() : 0.0;
    qreal scrollY = verticalScrollBar() ? verticalScrollBar()->value() : 0.0;
    
    qDebug() << "showTextBasedHighlight: page size=" << pageSize << ", zoom=" << zoomFactor;
    qDebug() << "showTextBasedHighlight: viewport=" << viewportRect << ", display size=" << displaySize;
    qDebug() << "showTextBasedHighlight: offset X=" << offsetX << ", offset Y=" << offsetY;
    qDebug() << "showTextBasedHighlight: scroll X=" << scrollX << ", scroll Y=" << scrollY;
    
    // Convert PDF coordinates to widget coordinates with proper offset
    QRectF widgetSelection;
    widgetSelection.setX(textBounds.x() * zoomFactor + offsetX - scrollX);
    widgetSelection.setY(textBounds.y() * zoomFactor + offsetY - scrollY);
    widgetSelection.setWidth(textBounds.width() * zoomFactor);
    widgetSelection.setHeight(textBounds.height() * zoomFactor);
    
    QRect overlayRect = widgetSelection.toRect();
    
    qDebug() << "Text-based overlay highlight shown at:" << overlayRect;
    
    m_highlightOverlay->setGeometry(overlayRect);
    m_highlightOverlay->show();
    m_hasSelection = true;
    
    // Force a repaint
    QWidget::update();
}

void CustomPdfView::hideSelectionHighlight()
{
    if (m_rubberBand) {
        m_rubberBand->hide();
    }
    
    // Hide overlay highlight
    if (m_highlightOverlay) {
        m_highlightOverlay->hide();
    }
    
    // Clear highlight state
    m_hasSelection = false;
    m_highlightRect = QRect();
    
    qDebug() << "Hiding selection highlight";
}


void CustomPdfView::showNoteOverlay(int pageIndex, const QPointF& pdfPosition, const QString& text)
{
    if (!document() || pageIndex < 0 || pageIndex >= document()->pageCount())
        return;

    // Create a small note indicator label
    QLabel *note = new QLabel(QAbstractScrollArea::viewport());
    // Use UTF-8 encoded memo emoji instead of invalid universal character sequence
    note->setText(QString::fromUtf8("\xF0\x9F\x93\x9D")); // 📝 memo emoji as a pin
    note->setToolTip(text);
    note->setStyleSheet("font-size: 18px; background: rgba(255,255,0,0.0);");
    note->setAttribute(Qt::WA_TransparentForMouseEvents);
    note->setFixedSize(24, 24);
    note->show();
    note->raise();

    // Store overlay metadata
    NoteOverlay ov{note, pageIndex, pdfPosition, text};
    m_noteOverlays.append(ov);

    // Position it now
    // Compute widget coords from PDF coords
    const qreal zoom = zoomFactor();
    const QRect viewportRect = QAbstractScrollArea::viewport()->rect();
    QSizeF pagePts = document()->pagePointSize(pageIndex);
    QSizeF displaySize = pagePts * zoom;

    // Determine the top offset of the page in multipage mode
    qreal pageTopOffsetPx = 0.0;
    // We can re-use helper by mapping a point near top-left of viewport
    // but better to recompute using margins and spacing like in pageIndexAtPoint
    const QMargins margins = documentMargins();
    const int spacing = pageMode() == QPdfView::PageMode::MultiPage ? pageSpacing() : 0;
    qreal yCursor = margins.top();
    for (int i = 0; i < pageIndex; ++i) {
        const QSizeF prevPts = document()->pagePointSize(i);
        yCursor += prevPts.height() * zoom + spacing;
    }
    pageTopOffsetPx = yCursor;

    qreal offsetX = qMax(0.0, (viewportRect.width() - displaySize.width()) / 2.0);
    qreal scrollX = horizontalScrollBar() ? horizontalScrollBar()->value() : 0.0;
    qreal scrollY = verticalScrollBar() ? verticalScrollBar()->value() : 0.0;

    QPoint widgetPos(
        static_cast<int>(offsetX + pdfPosition.x() * zoom - scrollX),
        static_cast<int>(pageTopOffsetPx + pdfPosition.y() * zoom - scrollY)
    );

    note->move(widgetPos - QPoint(note->width() / 2, note->height() / 2));
}

void CustomPdfView::hideNoteOverlay()
{
    for (auto &ov : m_noteOverlays) {
        if (ov.widget) {
            ov.widget->deleteLater();
        }
    }
    m_noteOverlays.clear();
}