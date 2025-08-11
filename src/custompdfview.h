#ifndef CUSTOMPDFVIEW_H
#define CUSTOMPDFVIEW_H

#include <QtPdfWidgets/QPdfView>
#include <QtGui/QMouseEvent>
#include <QtGui/QPaintEvent>
#include <QtCore/QPointF>
#include <QtCore/QRectF>
#include <QtWidgets/QWidget>
#include <QtCore/QObject>
#include <QtGui/QPainter>
#include <QtWidgets/QRubberBand>
#include <QtWidgets/QLabel>

class CustomPdfView : public QPdfView
{
    Q_OBJECT

public:
    explicit CustomPdfView(QWidget *parent = nullptr);

signals:
    void clicked(const QPointF& position);
    void clickedWithPage(int pageIndex, const QPointF& position);
    void selectionChanged(const QRectF& selection);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

public slots:
    void showSelectionHighlight(const QRectF& selection);
    void showWidgetSelectionHighlight(const QRectF& widgetSelection);
    void showTextBasedHighlight(const QRectF& textBounds);
    void hideSelectionHighlight();
    void showNoteOverlay(int pageIndex, const QPointF& position, const QString& text);
    void hideNoteOverlay();

private slots:

private:
    bool m_isSelecting;
    QPointF m_selectionStart;
    QPointF m_selectionEnd;
    QPointF m_widgetSelectionStart;
    QPointF m_widgetSelectionEnd;
    QRectF m_currentSelection;
    bool m_hasSelection;
    QRubberBand *m_rubberBand;
    QRect m_highlightRect;
    QLabel *m_highlightOverlay;
    
    // Note overlay system
    struct NoteOverlay {
        QLabel *widget;
        int pageIndex;
        QPointF pdfPosition;
        QString text;
    };
    QList<NoteOverlay> m_noteOverlays;
};

#endif // CUSTOMPDFVIEW_H