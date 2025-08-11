#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QtWidgets/QMainWindow>
#include <QtPdf/QPdfDocument>
#include <QtPdfWidgets/QPdfView>
#include <QtPdf/QPdfPageNavigator>
#include <QtPdf/QPdfSelection>
#include <QtWidgets/QToolBar>
#include <QtGui/QAction>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMenu>
#include <QtGui/QActionGroup>
#include <QtWidgets/QColorDialog>
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QMessageBox>
#include <QtCore/QPointF>
#include <QtCore/QRectF>
#include <QtGui/QColor>
#include <QtCore/QUrl>
#include <QtWidgets/QWidget>
#include "pageselector.h"
#include "zoomselector.h"
#include "pdfeditor.h"
#include "custompdfview.h"

class ZoomSelector;
class PageSelector;
class PDFEditor;
class CustomPdfView;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

public slots:
    void open(const QUrl &docLocation);

private slots:
    void onOpen();
    void onSave();
    void onSaveAs();
    void onZoomIn();
    void onZoomOut();
    void onFitWidth();
    void onFitPage();
    void onPrevPage();
    void onNextPage();
    void onBack();
    void onForward();
    void onPageSelected(int page);
    
    void onHighlightMode();
    void onNoteMode();
    void onFreeTextMode();
    void onRectangleMode();
    void onCircleMode();
    void onLineMode();
    void onTextMode();
    void onSelectMode();
    void onViewClicked(const QPointF& position);
    void onViewClickedWithPage(int pageIndex, const QPointF& position);
    void onViewSelectionChanged(const QRectF& selection);
    
    void onAddSignatureField();
    void onSignDocument();
    void onFillForm();
    void onEnableIncrementalUpdates();
    void onSaveIncremental();
    void onShowFormFields();
    void onShowSignatures();
    void onVerifySignatures();
    
    void onOpenRecent();
    void onClose();
    void onProperties();
    void onExportPages();
    void onExportText();
    
    void onUndo();
    void onRedo();
    void onCut();
    void onCopy();
    void onPaste();
    void onDelete();
    
    void onGoToPage();
    
    void onUnderline();
    void onStrikeout();
    void onStickyNote();
    void onArrow();
    
    void onResetForm();
    void onValidateForm();
    
    void onOpenWithPassword();
    void onSetPermissions();
    void onDigitalSignature();

private:
    void setupUi();
    void setupMenuBar();
    void setupEditingToolbar();
    void setupAdvancedToolbar();
    void updateStatus();
    void setEditingMode(int mode);
    void addHighlightAtSelection();
    void addNoteAtPosition(const QPointF& position);
    void addFreeTextAtSelection();
    void addRectangleAtSelection();
    void addCircleAtSelection();
    void addLineAtSelection();
    void addTextAtPosition(const QPointF& position);
    void selectTextAtSelection();

    QPdfDocument *m_document { nullptr };
    CustomPdfView *m_view { nullptr };
    ZoomSelector *m_zoomSelector { nullptr };
    PageSelector *m_pageSelector { nullptr };
    PDFEditor *m_pdfEditor { nullptr };

    QAction *m_actionOpen { nullptr };
    QAction *m_actionSave { nullptr };
    QAction *m_actionSaveAs { nullptr };
    QAction *m_actionZoomIn { nullptr };
    QAction *m_actionZoomOut { nullptr };
    QAction *m_actionFitWidth { nullptr };
    QAction *m_actionFitPage { nullptr };
    QAction *m_actionPrev { nullptr };
    QAction *m_actionNext { nullptr };
    QAction *m_actionBack { nullptr };
    QAction *m_actionForward { nullptr };
    
    QAction *m_actionHighlight { nullptr };
    QAction *m_actionNote { nullptr };
    QAction *m_actionFreeText { nullptr };
    QAction *m_actionRectangle { nullptr };
    QAction *m_actionCircle { nullptr };
    QAction *m_actionLine { nullptr };
    QAction *m_actionText { nullptr };
    QAction *m_actionSelect { nullptr };
    
    QAction *m_actionAddSignature { nullptr };
    QAction *m_actionSignDocument { nullptr };
    QAction *m_actionFillForm { nullptr };
    QAction *m_actionIncrementalUpdates { nullptr };
    QAction *m_actionSaveIncremental { nullptr };
    QAction *m_actionShowFormFields { nullptr };
    QAction *m_actionShowSignatures { nullptr };
    QAction *m_actionVerifySignatures { nullptr };
    
    QAction *m_actionOpenRecent { nullptr };
    QAction *m_actionClose { nullptr };
    QAction *m_actionProperties { nullptr };
    QAction *m_actionExportPages { nullptr };
    QAction *m_actionExportText { nullptr };
    
    QAction *m_actionUndo { nullptr };
    QAction *m_actionRedo { nullptr };
    QAction *m_actionCut { nullptr };
    QAction *m_actionCopy { nullptr };
    QAction *m_actionPaste { nullptr };
    QAction *m_actionDelete { nullptr };
    
    QAction *m_actionGoToPage { nullptr };
    
    QAction *m_actionUnderline { nullptr };
    QAction *m_actionStrikeout { nullptr };
    QAction *m_actionStickyNote { nullptr };
    QAction *m_actionArrow { nullptr };
    
    QAction *m_actionResetForm { nullptr };
    QAction *m_actionValidateForm { nullptr };
    
    QAction *m_actionOpenWithPassword { nullptr };
    QAction *m_actionSetPermissions { nullptr };
    QAction *m_actionDigitalSignature { nullptr };

    QActionGroup *m_editingModeGroup { nullptr };
    QToolBar *m_editingToolbar { nullptr };
    QToolBar *m_advancedToolbar { nullptr };
    
    QLabel *m_pageInfo { nullptr };
    
    enum EditingMode {
        SelectMode = 0,
        HighlightMode,
        NoteMode,
        FreeTextMode,
        RectangleMode,
        CircleMode,
        LineMode,
        TextMode,
        UnderlineMode,
        StrikeoutMode,
        StickyNoteMode,
        ArrowMode
    };
    
    EditingMode m_currentEditingMode { SelectMode };
    QColor m_currentColor { Qt::yellow };
    QRectF m_currentSelection;
    QPointF m_lastClickPosition;
};

#endif 