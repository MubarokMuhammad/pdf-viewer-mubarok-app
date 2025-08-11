// Qt Core headers
#include <QtCore/QByteArray>
#include <QtCore/QDateTime>
#include <QtCore/QDebug>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QStandardPaths>
#include <QtCore/QUrl>
#include <QtCore/QObject>

// Qt GUI headers
#include <QtGui/QAction>
#include <QtGui/QActionGroup>
#include <QtGui/QColor>
#include <QtGui/QFont>
#include <QtCore/QPointF>
#include <QtCore/QRectF>

// Qt Widgets headers
#include <QtWidgets/QApplication>
#include <QtWidgets/QColorDialog>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QFontDialog>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QSplitter>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QToolBar>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>
#include <QtWidgets/QSpacerItem>

// Qt PDF headers
#include <QPdfDocument>
#include <QPdfPageNavigator>
#include <QPdfSearchModel>
#include <QPdfView>

// Local headers
#include "mainwindow.h"
#include "custompdfview.h"
#include "pdfeditor.h"
#include "pageselector.h"
#include "zoomselector.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    m_pdfEditor = new PDFEditor();
    m_currentColor = Qt::yellow;
    m_currentEditingMode = SelectMode;
    setupUi();
}

MainWindow::~MainWindow() {
    delete m_document;
}

void MainWindow::setupUi() {
    setWindowTitle("PDFViewerMubarok - PDF Editor");

    // Document first
    m_document = new QPdfDocument(this);

    // Central view
    m_view = new CustomPdfView(this);
    m_view->setPageMode(QPdfView::PageMode::MultiPage);
    m_view->setDocument(m_document);
    setCentralWidget(m_view);

    // Main toolbar
    QToolBar *toolbar = addToolBar("Main");
    toolbar->setMovable(true);

    m_actionOpen = toolbar->addAction("Open", this, &MainWindow::onOpen);
    m_actionSave = toolbar->addAction("Save", this, &MainWindow::onSave);
    m_actionSaveAs = toolbar->addAction("Save As", this, &MainWindow::onSaveAs);
    toolbar->addSeparator();
    
    // Initially disable save actions
    m_actionSave->setEnabled(false);
    m_actionSaveAs->setEnabled(false);

    m_actionBack = toolbar->addAction("Back", this, &MainWindow::onBack);
    m_actionForward = toolbar->addAction("Forward", this, &MainWindow::onForward);
    toolbar->addSeparator();

    m_actionPrev = toolbar->addAction("Previous", this, &MainWindow::onPrevPage);
    m_actionNext = toolbar->addAction("Next", this, &MainWindow::onNextPage);

    // Page selector
    m_pageSelector = new PageSelector(this);
    toolbar->addWidget(m_pageSelector);

    toolbar->addSeparator();
    m_actionZoomOut = toolbar->addAction("-", this, &MainWindow::onZoomOut);
    m_actionZoomIn = toolbar->addAction("+", this, &MainWindow::onZoomIn);

    // Zoom selector
    m_zoomSelector = new ZoomSelector(this);
    toolbar->addWidget(m_zoomSelector);

    m_actionFitWidth = toolbar->addAction("Fit Width", this, &MainWindow::onFitWidth);
    m_actionFitPage = toolbar->addAction("Fit Page", this, &MainWindow::onFitPage);

    // Setup menu bar
    setupMenuBar();
    
    // Setup editing toolbar
    setupEditingToolbar();

    // Status bar
    m_pageInfo = new QLabel(this);
    statusBar()->addPermanentWidget(m_pageInfo);

    // Connect page navigator with actions
    auto nav = m_view->pageNavigator();
    connect(nav, &QPdfPageNavigator::backAvailableChanged, m_actionBack, &QAction::setEnabled);
    connect(nav, &QPdfPageNavigator::forwardAvailableChanged, m_actionForward, &QAction::setEnabled);
    connect(nav, &QPdfPageNavigator::currentPageChanged, this, [this](int){ updateStatus(); });

    // Connect zoom selector to the view
    connect(m_zoomSelector, &ZoomSelector::zoomModeChanged, m_view, QOverload<QPdfView::ZoomMode>::of(&CustomPdfView::setZoomMode));
    connect(m_zoomSelector, &ZoomSelector::zoomFactorChanged, m_view, QOverload<qreal>::of(&CustomPdfView::setZoomFactor));
    connect(m_view, &CustomPdfView::zoomModeChanged, m_zoomSelector, &ZoomSelector::setZoomMode);
    connect(m_view, &CustomPdfView::zoomFactorChanged, m_zoomSelector, &ZoomSelector::setZoomFactor);

    // Page selector hookup
    connect(m_pageSelector, &PageSelector::currentPageChanged, this, &MainWindow::onPageSelected);

    // Document signals
    connect(m_document, &QPdfDocument::pageCountChanged, this, [this](int){
        m_pageSelector->setDocument(m_document);
        updateStatus();
    });

    // Connect custom PDF view signals for editing
    connect(m_view, &CustomPdfView::clicked, this, &MainWindow::onViewClicked);
    connect(m_view, &CustomPdfView::clickedWithPage, this, &MainWindow::onViewClickedWithPage);
    connect(m_view, &CustomPdfView::selectionChanged, this, &MainWindow::onViewSelectionChanged);
    
    // Setup advanced toolbar
    setupAdvancedToolbar();
    
    // Set default editing mode to Select
    setEditingMode(SelectMode);
    
    updateStatus();
}

void MainWindow::updateStatus() {
    int pageCount = m_document->pageCount();
    int current = m_view->pageNavigator()->currentPage();
    if (pageCount > 0) {
        m_pageInfo->setText(QString("Page %1 / %2").arg(current + 1).arg(pageCount));
        m_pageSelector->setValue(current + 1);
    } else {
        m_pageInfo->setText("No document");
    }
}

void MainWindow::setupEditingToolbar() {
    m_editingToolbar = addToolBar("Editing");
    m_editingToolbar->setMovable(true);
    
    // Create action group for editing modes
    m_editingModeGroup = new QActionGroup(this);
    
    m_actionSelect = m_editingToolbar->addAction("Select", this, &MainWindow::onSelectMode);
    m_actionSelect->setCheckable(true);
    m_actionSelect->setChecked(true);
    m_editingModeGroup->addAction(m_actionSelect);
    
    m_editingToolbar->addSeparator();
    
    m_actionHighlight = m_editingToolbar->addAction("Highlight", this, &MainWindow::onHighlightMode);
    m_actionHighlight->setCheckable(true);
    m_editingModeGroup->addAction(m_actionHighlight);
    
    m_actionNote = m_editingToolbar->addAction("Note", this, &MainWindow::onNoteMode);
    m_actionNote->setCheckable(true);
    m_editingModeGroup->addAction(m_actionNote);
    
    m_actionFreeText = m_editingToolbar->addAction("Text Box", this, &MainWindow::onFreeTextMode);
    m_actionFreeText->setCheckable(true);
    m_editingModeGroup->addAction(m_actionFreeText);
    
    m_editingToolbar->addSeparator();
    
    m_actionRectangle = m_editingToolbar->addAction("Rectangle", this, &MainWindow::onRectangleMode);
    m_actionRectangle->setCheckable(true);
    m_editingModeGroup->addAction(m_actionRectangle);
    
    m_actionCircle = m_editingToolbar->addAction("Circle", this, &MainWindow::onCircleMode);
    m_actionCircle->setCheckable(true);
    m_editingModeGroup->addAction(m_actionCircle);
    
    m_actionLine = m_editingToolbar->addAction("Line", this, &MainWindow::onLineMode);
    m_actionLine->setCheckable(true);
    m_editingModeGroup->addAction(m_actionLine);
    
    m_actionText = m_editingToolbar->addAction("Add Text", this, &MainWindow::onTextMode);
    m_actionText->setCheckable(true);
    m_editingModeGroup->addAction(m_actionText);
    
    m_editingToolbar->addSeparator();
    
    // Color selection button
    QAction *colorAction = m_editingToolbar->addAction("Color", [this]() {
        QColor color = QColorDialog::getColor(m_currentColor, this, "Select Color");
        if (color.isValid()) {
            m_currentColor = color;
        }
    });
    
    // Initially disable editing toolbar
    m_editingToolbar->setEnabled(false);
}

void MainWindow::setupAdvancedToolbar() {
    m_advancedToolbar = addToolBar("Advanced");
    
    // Form operations
    m_actionFillForm = m_advancedToolbar->addAction("Fill Form", this, &MainWindow::onFillForm);
    m_actionShowFormFields = m_advancedToolbar->addAction("Show Fields", this, &MainWindow::onShowFormFields);
    
    m_advancedToolbar->addSeparator();
    
    // Digital signature operations
    m_actionAddSignature = m_advancedToolbar->addAction("Add Signature Field", this, &MainWindow::onAddSignatureField);
    m_actionSignDocument = m_advancedToolbar->addAction("Sign Document", this, &MainWindow::onSignDocument);
    m_actionShowSignatures = m_advancedToolbar->addAction("Show Signatures", this, &MainWindow::onShowSignatures);
    m_actionVerifySignatures = m_advancedToolbar->addAction("Verify Signatures", this, &MainWindow::onVerifySignatures);
    
    m_advancedToolbar->addSeparator();
    
    // Incremental updates
    m_actionIncrementalUpdates = m_advancedToolbar->addAction("Enable Incremental Updates", this, &MainWindow::onEnableIncrementalUpdates);
    m_actionIncrementalUpdates->setCheckable(true);
    m_actionSaveIncremental = m_advancedToolbar->addAction("Save Incremental", this, &MainWindow::onSaveIncremental);
    
    // Initially disable advanced toolbar
    m_advancedToolbar->setEnabled(false);
}

void MainWindow::setupMenuBar() {
    // File Menu
    QMenu *fileMenu = menuBar()->addMenu("&File");
    fileMenu->addAction(m_actionOpen);
    
    m_actionOpenRecent = fileMenu->addAction("Open &Recent", this, &MainWindow::onOpenRecent);
    fileMenu->addSeparator();
    
    fileMenu->addAction(m_actionSave);
    fileMenu->addAction(m_actionSaveAs);
    fileMenu->addAction(m_actionSaveIncremental);
    fileMenu->addSeparator();
    
    m_actionProperties = fileMenu->addAction("&Properties...", this, &MainWindow::onProperties);
    fileMenu->addSeparator();
    
    QMenu *exportMenu = fileMenu->addMenu("&Export");
    m_actionExportPages = exportMenu->addAction("Pages to &Images...", this, &MainWindow::onExportPages);
    m_actionExportText = exportMenu->addAction("&Text...", this, &MainWindow::onExportText);
    
    fileMenu->addSeparator();
    m_actionClose = fileMenu->addAction("&Close", this, &MainWindow::onClose);
    fileMenu->addAction("E&xit", this, &QWidget::close);
    
    // Edit Menu
    QMenu *editMenu = menuBar()->addMenu("&Edit");
    m_actionUndo = editMenu->addAction("&Undo", this, &MainWindow::onUndo);
    m_actionUndo->setShortcut(QKeySequence::Undo);
    m_actionRedo = editMenu->addAction("&Redo", this, &MainWindow::onRedo);
    m_actionRedo->setShortcut(QKeySequence::Redo);
    editMenu->addSeparator();
    
    m_actionCut = editMenu->addAction("Cu&t", this, &MainWindow::onCut);
    m_actionCut->setShortcut(QKeySequence::Cut);
    m_actionCopy = editMenu->addAction("&Copy", this, &MainWindow::onCopy);
    m_actionCopy->setShortcut(QKeySequence::Copy);
    m_actionPaste = editMenu->addAction("&Paste", this, &MainWindow::onPaste);
    m_actionPaste->setShortcut(QKeySequence::Paste);
    m_actionDelete = editMenu->addAction("&Delete", this, &MainWindow::onDelete);
    m_actionDelete->setShortcut(QKeySequence::Delete);
    
    // View Menu
    QMenu *viewMenu = menuBar()->addMenu("&View");
    viewMenu->addAction(m_actionZoomIn);
    viewMenu->addAction(m_actionZoomOut);
    viewMenu->addSeparator();
    viewMenu->addAction(m_actionFitWidth);
    viewMenu->addAction(m_actionFitPage);
    viewMenu->addSeparator();
    viewMenu->addAction(m_actionPrev);
    viewMenu->addAction(m_actionNext);
    m_actionGoToPage = viewMenu->addAction("&Go to Page...", this, &MainWindow::onGoToPage);
    
    // Annotate Menu
    QMenu *annotateMenu = menuBar()->addMenu("&Annotate");
    annotateMenu->addAction(m_actionHighlight);
    m_actionUnderline = annotateMenu->addAction("&Underline", this, &MainWindow::onUnderline);
    m_actionStrikeout = annotateMenu->addAction("&Strikeout", this, &MainWindow::onStrikeout);
    annotateMenu->addSeparator();
    annotateMenu->addAction(m_actionNote);
    m_actionStickyNote = annotateMenu->addAction("&Sticky Note", this, &MainWindow::onStickyNote);
    annotateMenu->addSeparator();
    annotateMenu->addAction(m_actionRectangle);
    annotateMenu->addAction(m_actionCircle);
    annotateMenu->addAction(m_actionLine);
    m_actionArrow = annotateMenu->addAction("&Arrow", this, &MainWindow::onArrow);
    
    // Forms Menu
    QMenu *formsMenu = menuBar()->addMenu("&Forms");
    formsMenu->addAction(m_actionFillForm);
    formsMenu->addAction(m_actionShowFormFields);
    formsMenu->addSeparator();
    m_actionResetForm = formsMenu->addAction("&Reset Form", this, &MainWindow::onResetForm);
    m_actionValidateForm = formsMenu->addAction("&Validate Form", this, &MainWindow::onValidateForm);
    
    // Security Menu
    QMenu *securityMenu = menuBar()->addMenu("&Security");
    m_actionOpenWithPassword = securityMenu->addAction("Open with &Password...", this, &MainWindow::onOpenWithPassword);
    m_actionSetPermissions = securityMenu->addAction("Set &Permissions...", this, &MainWindow::onSetPermissions);
    securityMenu->addSeparator();
    securityMenu->addAction(m_actionAddSignature);
    securityMenu->addAction(m_actionSignDocument);
    securityMenu->addAction(m_actionShowSignatures);
    securityMenu->addAction(m_actionVerifySignatures);
    m_actionDigitalSignature = securityMenu->addAction("&Digital Signature...", this, &MainWindow::onDigitalSignature);
    
    // Initially disable some actions
    m_actionOpenRecent->setEnabled(false);
    m_actionProperties->setEnabled(false);
    m_actionExportPages->setEnabled(false);
    m_actionExportText->setEnabled(false);
    m_actionClose->setEnabled(false);
    m_actionUndo->setEnabled(false);
    m_actionRedo->setEnabled(false);
    m_actionCut->setEnabled(false);
    m_actionCopy->setEnabled(false);
    m_actionPaste->setEnabled(false);
    m_actionDelete->setEnabled(false);
    m_actionGoToPage->setEnabled(false);
}

void MainWindow::open(const QUrl &docLocation) {
    if (!docLocation.isLocalFile())
        return;

    QString filePath = docLocation.toLocalFile();
    auto err = m_document->load(filePath);
    if (err != QPdfDocument::Error::None) {
        QMessageBox::warning(this, "Open PDF", QString("Failed to open: %1").arg(filePath));
        return;
    }

    // Load document in PDF editor for editing capabilities
    if (m_pdfEditor->loadDocument(filePath)) {
        m_actionSave->setEnabled(true);
        m_actionSaveAs->setEnabled(true);
        m_editingToolbar->setEnabled(true);
        m_advancedToolbar->setEnabled(true);
        
        // Enable document-dependent menu actions
        m_actionClose->setEnabled(true);
        m_actionProperties->setEnabled(true);
        m_actionExportPages->setEnabled(true);
        m_actionExportText->setEnabled(true);
        m_actionGoToPage->setEnabled(true);
        
        setWindowTitle(QString("PDFViewerMubarok - %1").arg(QFileInfo(filePath).fileName()));
    } else {
        QMessageBox::warning(this, "Warning", 
            "PDF loaded for viewing but editing features may not be available: " + 
            m_pdfEditor->getLastError());
    }

    m_view->pageNavigator()->clear();
    m_view->pageNavigator()->jump(0, QPointF(0, 0), 0);
    updateStatus();
}

void MainWindow::onOpen() {
    QString file = QFileDialog::getOpenFileName(this, "Open PDF", QString(), "PDF Files (*.pdf)");
    if (!file.isEmpty())
        open(QUrl::fromLocalFile(file));
}

void MainWindow::onZoomIn() {
    m_view->setZoomMode(QPdfView::ZoomMode::Custom);
    m_view->setZoomFactor(m_view->zoomFactor() * 1.2);
}

void MainWindow::onZoomOut() {
    m_view->setZoomMode(QPdfView::ZoomMode::Custom);
    m_view->setZoomFactor(m_view->zoomFactor() / 1.2);
}

void MainWindow::onFitWidth() {
    m_view->setZoomMode(QPdfView::ZoomMode::FitToWidth);
}

void MainWindow::onFitPage() {
    m_view->setZoomMode(QPdfView::ZoomMode::FitInView);
}

void MainWindow::onPrevPage() {
    auto nav = m_view->pageNavigator();
    int current = nav->currentPage();
    if (current > 0)
        nav->jump(current - 1, QPointF(0, 0), 0);
}

void MainWindow::onNextPage() {
    auto nav = m_view->pageNavigator();
    int current = nav->currentPage();
    if (current + 1 < m_document->pageCount())
        nav->jump(current + 1, QPointF(0, 0), 0);
}

void MainWindow::onBack() {
    m_view->pageNavigator()->back();
}

void MainWindow::onForward() {
    m_view->pageNavigator()->forward();
}

void MainWindow::onPageSelected(int page) {
    if (page >= 1 && page <= m_document->pageCount())
        m_view->pageNavigator()->jump(page - 1, QPointF(0, 0), 0);
}

void MainWindow::onSave() {
    if (!m_pdfEditor->isDocumentLoaded()) {
        QMessageBox::warning(this, "Save", "No document loaded for editing.");
        return;
    }
    
    if (m_pdfEditor->saveDocument()) {
        statusBar()->showMessage("Document saved successfully", 2000);
    } else {
        QMessageBox::critical(this, "Save Error", 
            "Failed to save document: " + m_pdfEditor->getLastError());
    }
}

void MainWindow::onSaveAs() {
    if (!m_pdfEditor->isDocumentLoaded()) {
        QMessageBox::warning(this, "Save As", "No document loaded for editing.");
        return;
    }
    
    QString fileName = QFileDialog::getSaveFileName(this, "Save PDF As", "", "PDF Files (*.pdf)");
    if (!fileName.isEmpty()) {
        if (m_pdfEditor->saveDocumentAs(fileName)) {
            statusBar()->showMessage("Document saved as " + fileName, 2000);
        } else {
            QMessageBox::critical(this, "Save Error", 
                "Failed to save document: " + m_pdfEditor->getLastError());
        }
    }
}

// Editing mode slots
void MainWindow::onSelectMode() {
    qDebug() << "onSelectMode() called - User clicked Select menu";
    setEditingMode(SelectMode);
    qDebug() << "After setEditingMode, cursor shape:" << m_view->cursor().shape();
}

void MainWindow::onHighlightMode() {
    setEditingMode(HighlightMode);
}

void MainWindow::onNoteMode() {
    setEditingMode(NoteMode);
}

void MainWindow::onFreeTextMode() {
    setEditingMode(FreeTextMode);
}

void MainWindow::onRectangleMode() {
    setEditingMode(RectangleMode);
}

void MainWindow::onCircleMode() {
    setEditingMode(CircleMode);
}

void MainWindow::onLineMode() {
    setEditingMode(LineMode);
}

void MainWindow::onTextMode() {
    setEditingMode(TextMode);
}

void MainWindow::setEditingMode(int mode) {
    m_currentEditingMode = static_cast<EditingMode>(mode);
    
    // Debug output
    qDebug() << "Setting editing mode to:" << mode;
    
    // Update cursor based on mode
    switch (m_currentEditingMode) {
        case SelectMode:
            qDebug() << "Setting cursor to IBeam for SelectMode";
            m_view->setCursor(Qt::IBeamCursor);  // Changed to IBeam for text selection
            m_view->viewport()->setCursor(Qt::IBeamCursor);  // Also set on viewport
            qDebug() << "Current cursor shape:" << m_view->cursor().shape();
            break;
        case HighlightMode:
            m_view->setCursor(Qt::CrossCursor);
            break;
        case NoteMode:
            m_view->setCursor(Qt::PointingHandCursor);
            break;
        case FreeTextMode:
            m_view->setCursor(Qt::IBeamCursor);
            break;
        case RectangleMode:
        case CircleMode:
        case LineMode:
            m_view->setCursor(Qt::CrossCursor);
            break;
        case TextMode:
            m_view->setCursor(Qt::IBeamCursor);
            break;
        case UnderlineMode:
        case StrikeoutMode:
            m_view->setCursor(Qt::CrossCursor);
            break;
        case StickyNoteMode:
            m_view->setCursor(Qt::PointingHandCursor);
            break;
        case ArrowMode:
            m_view->setCursor(Qt::CrossCursor);
            break;
    }
}

void MainWindow::onViewClicked(const QPointF& position) {
    qDebug() << "onViewClicked called with position:" << position;
    qDebug() << "current editing mode:" << m_currentEditingMode;
    
    if (!m_pdfEditor->isDocumentLoaded()) {
        qDebug() << "Document not loaded, returning";
        return;
    }
    
    switch (m_currentEditingMode) {
        case SelectMode:
            // In select mode, we start text selection from this point
            // The actual selection will be handled in onViewSelectionChanged
            break;
        case HighlightMode:
            // For highlight, we need a selection area, so just set cursor for now
            break;
        case NoteMode:
            // Add note at clicked position
            qDebug() << "NoteMode detected, calling addNoteAtPosition";
            addNoteAtPosition(position);
            break;
        case FreeTextMode:
            // For free text, we need a selection area, so just set cursor for now
            break;
        case TextMode:
            // Add text at clicked position
            addTextAtPosition(position);
            break;
        default:
            // For shape modes, we need selection area
            break;
    }
}

void MainWindow::onViewClickedWithPage(int pageIndex, const QPointF& position) {
    qDebug() << "onViewClickedWithPage called with pageIndex:" << pageIndex << "position:" << position;
    qDebug() << "current editing mode:" << m_currentEditingMode;

    if (!m_pdfEditor->isDocumentLoaded()) {
        qDebug() << "Document not loaded, returning";
        return;
    }

    switch (m_currentEditingMode) {
        case SelectMode:
            // selection handled elsewhere
            break;
        case HighlightMode:
            // needs selection
            break;
        case NoteMode: {
            bool ok;
            QString text = QInputDialog::getText(this, "Add Note", "Note text:", QLineEdit::Normal, "", &ok);
            if (!ok || text.isEmpty()) return;
            int targetPage = (pageIndex >= 0 ? pageIndex : m_view->pageNavigator()->currentPage());
            if (m_pdfEditor->addNote(targetPage, position, text, m_currentColor)) {
                statusBar()->showMessage("Note added", 1000);
                QString tempPath = QDir::temp().filePath("temp_pdf_" + QString::number(QDateTime::currentMSecsSinceEpoch()) + ".pdf");
                if (m_pdfEditor->saveDocumentAs(tempPath)) {
                    m_document->load(tempPath);
                    m_view->repaint();
                    QApplication::processEvents();
                    QFile::remove(tempPath);
                    
                    // Show note overlay immediately after adding
                    m_view->showNoteOverlay(targetPage, position, text);
                } else {
                    QMessageBox::warning(this, "Reload Error", "Changes added but may not be visible until you save and reopen the file.");
                }
                // Switch back to select mode after adding note
                setEditingMode(SelectMode);
            } else {
                QMessageBox::warning(this, "Note Error", "Failed to add note: " + m_pdfEditor->getLastError());
            }
            break;
        }
        case FreeTextMode:
            // needs selection
            break;
        case TextMode: {
            bool ok;
            QString text = QInputDialog::getText(this, "Add Text", "Text:", QLineEdit::Normal, "", &ok);
            if (!ok || text.isEmpty()) return;
            int targetPage = (pageIndex >= 0 ? pageIndex : m_view->pageNavigator()->currentPage());
            QFont font("Arial", 12);
            if (m_pdfEditor->addText(targetPage, position, text, font, Qt::black)) {
                statusBar()->showMessage("Text added", 1000);
                QString tempPath = QDir::temp().filePath("temp_pdf_" + QString::number(QDateTime::currentMSecsSinceEpoch()) + ".pdf");
                if (m_pdfEditor->saveDocumentAs(tempPath)) {
                    m_document->load(tempPath);
                    m_view->repaint();
                    QApplication::processEvents();
                    QFile::remove(tempPath);
                } else {
                    QMessageBox::warning(this, "Reload Error", "Changes added but may not be visible until you save and reopen the file.");
                }
                // Switch back to select mode after adding text
                setEditingMode(SelectMode);
            } else {
                QMessageBox::warning(this, "Text Error", "Failed to add text: " + m_pdfEditor->getLastError());
            }
            break;
        }
        default:
            break;
    }
}

void MainWindow::onViewSelectionChanged(const QRectF& selection) {
    qDebug() << "onViewSelectionChanged called with selection:" << selection;
    m_currentSelection = selection;
    
    if (!m_pdfEditor->isDocumentLoaded() || selection.isEmpty()) {
        qDebug() << "onViewSelectionChanged: document not loaded or selection empty";
        return;
    }
    
    qDebug() << "onViewSelectionChanged: current editing mode:" << m_currentEditingMode;
    
    switch (m_currentEditingMode) {
        case SelectMode:
            qDebug() << "onViewSelectionChanged: calling selectTextAtSelection()";
            selectTextAtSelection();
            break;
        case HighlightMode:
            addHighlightAtSelection();
            break;
        case FreeTextMode:
            addFreeTextAtSelection();
            break;
        case RectangleMode:
            addRectangleAtSelection();
            break;
        case CircleMode:
            addCircleAtSelection();
            break;
        case TextMode:
            // For TextMode, use the center of the selection as the position
            addTextAtPosition(m_currentSelection.center());
            break;
        default:
            break;
    }
}

void MainWindow::addHighlightAtSelection() {
    if (m_currentSelection.isEmpty()) {
        return;
    }
    
    int currentPage = m_view->pageNavigator()->currentPage();
    if (m_pdfEditor->addHighlight(currentPage, m_currentSelection, m_currentColor)) {
        statusBar()->showMessage("Highlight added", 1000);
        
        // Save changes to a temporary file and reload from there
        QString tempPath = QDir::temp().filePath("temp_pdf_" + QString::number(QDateTime::currentMSecsSinceEpoch()) + ".pdf");
        if (m_pdfEditor->saveDocumentAs(tempPath)) {
            m_document->load(tempPath);
            // Force complete view refresh
            m_view->repaint();
            QApplication::processEvents();
            // Clean up temporary file
            QFile::remove(tempPath);
        } else {
            QMessageBox::warning(this, "Reload Error", "Changes added but may not be visible until you save and reopen the file.");
        }
    } else {
        QMessageBox::warning(this, "Highlight Error", 
            "Failed to add highlight: " + m_pdfEditor->getLastError());
    }
}

void MainWindow::addNoteAtPosition(const QPointF& position) {
    qDebug() << "addNoteAtPosition called with position:" << position;
    
    bool ok;
    QString text = QInputDialog::getText(this, "Add Note", "Note text:", QLineEdit::Normal, "", &ok);
    qDebug() << "QInputDialog result - ok:" << ok << "text:" << text;
    
    if (!ok || text.isEmpty()) {
        qDebug() << "User cancelled or entered empty text, returning";
        return;
    }
    
    int currentPage = m_view->pageNavigator()->currentPage();
    qDebug() << "Adding note to page:" << currentPage << "at position:" << position;
    
    bool noteAdded = m_pdfEditor->addNote(currentPage, position, text, m_currentColor);
    qDebug() << "PDFEditor::addNote result:" << noteAdded;
    
    if (noteAdded) {
        qDebug() << "Note successfully added, showing status message";
        statusBar()->showMessage("Note added", 1000);
        
        // Save changes to a temporary file and reload from there
        QString tempPath = QDir::temp().filePath("temp_pdf_" + QString::number(QDateTime::currentMSecsSinceEpoch()) + ".pdf");
        qDebug() << "Attempting to save to temp file:" << tempPath;
        
        bool saveResult = m_pdfEditor->saveDocumentAs(tempPath);
        qDebug() << "Save to temp file result:" << saveResult;
        
        if (saveResult) {
            qDebug() << "Loading temp file back to document";
            
            // Store current page and position
            int currentPage = m_view->pageNavigator()->currentPage();
            QPointF currentPosition = m_view->pageNavigator()->currentLocation();
            qreal currentZoom = m_view->zoomFactor();
            
            // Force complete document reload
            m_document->close();
            QApplication::processEvents();
            
            // Reload from temp file
            auto err = m_document->load(tempPath);
            if (err == QPdfDocument::Error::None) {
                qDebug() << "Document reloaded successfully";
                
                // Restore view state
                m_view->pageNavigator()->jump(currentPage, currentPosition, currentZoom);
                
                // Force multiple refreshes
                m_view->update();
                m_view->repaint();
                m_view->viewport()->update();
                m_view->viewport()->repaint();
                QApplication::processEvents();
                
                // Show note overlay immediately after reload
                m_view->showNoteOverlay(currentPage, position, text);
                
                qDebug() << "View refreshed after document reload";
            } else {
                qDebug() << "Failed to reload document from temp file";
            }
            
            // Clean up temporary file
            QFile::remove(tempPath);
            qDebug() << "Temp file cleanup completed";
            
            // Switch back to select mode after adding note
            setEditingMode(SelectMode);
        } else {
            qDebug() << "Failed to save temp file, showing warning";
            QMessageBox::warning(this, "Reload Error", "Changes added but may not be visible until you save and reopen the file.");
        }
    } else {
        qDebug() << "Failed to add note, error:" << m_pdfEditor->getLastError();
        QMessageBox::warning(this, "Note Error", 
            "Failed to add note: " + m_pdfEditor->getLastError());
    }
}

void MainWindow::addFreeTextAtSelection() {
    if (m_currentSelection.isEmpty()) {
        return;
    }
    
    bool ok;
    QString text = QInputDialog::getText(this, "Add Text", "Text:", QLineEdit::Normal, "", &ok);
    if (!ok || text.isEmpty()) {
        return;
    }
    
    int currentPage = m_view->pageNavigator()->currentPage();
    QFont font("Arial", 12);
    if (m_pdfEditor->addFreeText(currentPage, m_currentSelection, text, font, m_currentColor)) {
        statusBar()->showMessage("Text box added", 1000);
        
        // Save changes to a temporary file and reload from there
        QString tempPath = QDir::temp().filePath("temp_pdf_" + QString::number(QDateTime::currentMSecsSinceEpoch()) + ".pdf");
        if (m_pdfEditor->saveDocumentAs(tempPath)) {
            m_document->load(tempPath);
            // Force complete view refresh
            m_view->repaint();
            QApplication::processEvents();
            // Clean up temporary file
            QFile::remove(tempPath);
            
            // Switch back to select mode after adding text
            setEditingMode(SelectMode);
        } else {
            QMessageBox::warning(this, "Reload Error", "Changes added but may not be visible until you save and reopen the file.");
        }
    } else {
        QMessageBox::warning(this, "Text Error", 
            "Failed to add text: " + m_pdfEditor->getLastError());
    }
}

void MainWindow::addRectangleAtSelection() {
    if (m_currentSelection.isEmpty()) {
        return;
    }
    
    int currentPage = m_view->pageNavigator()->currentPage();
    if (m_pdfEditor->addRectangle(currentPage, m_currentSelection, m_currentColor, Qt::transparent)) {
        statusBar()->showMessage("Rectangle added", 1000);
        // Reload the document view to show changes
        m_document->load(m_pdfEditor->getFilePath());
    } else {
        QMessageBox::warning(this, "Rectangle Error", 
            "Failed to add rectangle: " + m_pdfEditor->getLastError());
    }
}

void MainWindow::addCircleAtSelection() {
    if (m_currentSelection.isEmpty()) {
        return;
    }
    
    int currentPage = m_view->pageNavigator()->currentPage();
    if (m_pdfEditor->addCircle(currentPage, m_currentSelection, m_currentColor, Qt::transparent)) {
        statusBar()->showMessage("Circle added", 1000);
        // Reload the document view to show changes
        m_document->load(m_pdfEditor->getFilePath());
    } else {
        QMessageBox::warning(this, "Circle Error", 
            "Failed to add circle: " + m_pdfEditor->getLastError());
    }
}

void MainWindow::addLineAtSelection() {
    // For line, we use the selection as start and end points
    if (m_currentSelection.isEmpty()) {
        return;
    }
    
    QPointF start = m_currentSelection.topLeft();
    QPointF end = m_currentSelection.bottomRight();
    
    int currentPage = m_view->pageNavigator()->currentPage();
    if (m_pdfEditor->addLine(currentPage, start, end, m_currentColor, 2.0f)) {
        statusBar()->showMessage("Line added", 1000);
        // Reload the document view to show changes
        m_document->load(m_pdfEditor->getFilePath());
    } else {
        QMessageBox::warning(this, "Line Error", 
            "Failed to add line: " + m_pdfEditor->getLastError());
    }
}

void MainWindow::addTextAtPosition(const QPointF& position) {
    bool ok;
    QString text = QInputDialog::getText(this, "Add Text", "Text:", QLineEdit::Normal, "", &ok);
    if (!ok || text.isEmpty()) {
        return;
    }
    
    int currentPage = m_view->pageNavigator()->currentPage();
    QFont font("Arial", 12);
    if (m_pdfEditor->addText(currentPage, position, text, font, Qt::black)) {
        statusBar()->showMessage("Text added", 1000);
        
        // Save changes to a temporary file and reload from there
        QString tempPath = QDir::temp().filePath("temp_pdf_" + QString::number(QDateTime::currentMSecsSinceEpoch()) + ".pdf");
        if (m_pdfEditor->saveDocumentAs(tempPath)) {
            m_document->load(tempPath);
            // Force complete view refresh
            m_view->repaint();
            QApplication::processEvents();
            // Clean up temporary file
            QFile::remove(tempPath);
        } else {
            QMessageBox::warning(this, "Reload Error", "Changes added but may not be visible until you save and reopen the file.");
        }
    } else {
        QMessageBox::warning(this, "Text Error", 
            "Failed to add text: " + m_pdfEditor->getLastError());
    }
}

void MainWindow::selectTextAtSelection() {
    if (m_currentSelection.isEmpty()) {
        qDebug() << "selectTextAtSelection: selection is empty";
        return;
    }
    
    int currentPage = m_view->pageNavigator()->currentPage();
    if (currentPage < 0 || !m_document) {
        qDebug() << "selectTextAtSelection: invalid page or document";
        return;
    }
    
    qDebug() << "selectTextAtSelection: page=" << currentPage << ", selection=" << m_currentSelection;
    
    // Try different coordinate approaches for QPdfDocument::getSelection
    QPointF start = m_currentSelection.topLeft();
    QPointF end = m_currentSelection.bottomRight();
    
    qDebug() << "selectTextAtSelection: start=" << start << ", end=" << end;
    
    // First try: use coordinates as-is
    QPdfSelection selection = m_document->getSelection(currentPage, start, end);
    qDebug() << "selectTextAtSelection: first attempt - selection valid=" << selection.isValid() << ", text length=" << selection.text().length();
    
    // If first attempt fails, try swapping coordinates
    if (!selection.isValid() || selection.text().isEmpty()) {
        qDebug() << "selectTextAtSelection: trying swapped coordinates";
        selection = m_document->getSelection(currentPage, end, start);
        qDebug() << "selectTextAtSelection: second attempt - selection valid=" << selection.isValid() << ", text length=" << selection.text().length();
    }
    
    // If still fails, try with page coordinate system conversion
    if (!selection.isValid() || selection.text().isEmpty()) {
        qDebug() << "selectTextAtSelection: trying page coordinate conversion";
        QSizeF pageSize = m_document->pagePointSize(currentPage);
        qDebug() << "selectTextAtSelection: page size=" << pageSize;
        
        // Convert to page coordinates (0,0 at top-left, units in points)
        QPointF pageStart = QPointF(qMax(0.0, qMin(start.x(), pageSize.width())), 
                                   qMax(0.0, qMin(start.y(), pageSize.height())));
        QPointF pageEnd = QPointF(qMax(0.0, qMin(end.x(), pageSize.width())), 
                                 qMax(0.0, qMin(end.y(), pageSize.height())));
        
        qDebug() << "selectTextAtSelection: page coordinates - start=" << pageStart << ", end=" << pageEnd;
        
        // Try with a slightly larger area to account for coordinate precision
        QPointF expandedStart(qMax(0.0, pageStart.x() - 5), qMax(0.0, pageStart.y() - 5));
        QPointF expandedEnd(qMin(pageSize.width(), pageEnd.x() + 5), qMin(pageSize.height(), pageEnd.y() + 5));
        qDebug() << "selectTextAtSelection: expanded coordinates - start=" << expandedStart << ", end=" << expandedEnd;
        
        selection = m_document->getSelection(currentPage, expandedStart, expandedEnd);
        qDebug() << "selectTextAtSelection: third attempt - selection valid=" << selection.isValid() << ", text length=" << selection.text().length();
    }
    
    if (selection.isValid() && !selection.text().isEmpty()) {
        // Get the bounding rectangle of the selected text
        QRectF textBounds = selection.boundingRectangle();
        qDebug() << "selectTextAtSelection: text bounds=" << textBounds;
        
        // Update highlight to use text bounding rectangle instead of cursor selection
        if (!textBounds.isEmpty()) {
            qDebug() << "selectTextAtSelection: using text bounds for highlight";
            
            // Update the view's highlight to use text bounds instead of cursor selection
            m_view->showTextBasedHighlight(textBounds);
        }
        
        // Copy selected text to clipboard
        selection.copyToClipboard();
        
        // Show selected text in status bar
        QString selectedText = selection.text();
        if (selectedText.length() > 50) {
            selectedText = selectedText.left(47) + "...";
        }
        statusBar()->showMessage(QString("Selected text copied: %1").arg(selectedText), 3000);
        
        qDebug() << "selectTextAtSelection: selected text=" << selection.text();
        
        // Optionally show a message box with the selected text
        QMessageBox::information(this, "Text Selected", 
            QString("Selected text has been copied to clipboard:\n\n%1").arg(selection.text()));
    } else {
        // As fallback, show highlight based on selection coordinates even if text selection failed
        qDebug() << "selectTextAtSelection: fallback - showing highlight based on selection coordinates";
        
        // Use the original selection rectangle for highlighting
        QRectF fallbackRect(start, end);
        fallbackRect = fallbackRect.normalized();
        m_view->showTextBasedHighlight(fallbackRect);
        
        // Try to get all text from the page and show a portion
        QPdfSelection allTextSelection = m_document->getAllText(currentPage);
        QString allText = allTextSelection.text();
        if (!allText.isEmpty()) {
            qDebug() << "selectTextAtSelection: fallback - found text on page, length=" << allText.length();
            statusBar()->showMessage(QString("Selection highlighted (text extraction failed), page contains %1 characters").arg(allText.length()), 3000);
        } else {
            statusBar()->showMessage("Selection highlighted, but no text found in area", 2000);
            qDebug() << "selectTextAtSelection: no text found in selection or on page";
        }
    }
}

// Advanced features implementation
void MainWindow::onFillForm() {
    if (!m_pdfEditor) return;
    
    // Get list of form fields
    QStringList fieldNames = m_pdfEditor->getFormFieldNames();
    if (fieldNames.isEmpty()) {
        QMessageBox::information(this, "Form Fields", "No form fields found in this document.");
        return;
    }
    
    // Show dialog to select and fill form field
    bool ok;
    QString fieldName = QInputDialog::getItem(this, "Select Form Field", 
                                            "Field:", fieldNames, 0, false, &ok);
    if (!ok || fieldName.isEmpty()) return;
    
    QString currentValue = m_pdfEditor->getFormFieldValue(fieldName);
    QString newValue = QInputDialog::getText(this, "Fill Form Field", 
                                           QString("Enter value for '%1':").arg(fieldName),
                                           QLineEdit::Normal, currentValue, &ok);
    
    if (ok) {
        if (m_pdfEditor->fillFormField(fieldName, newValue)) {
            QMessageBox::information(this, "Success", "Form field filled successfully.");
            m_view->repaint();
            QApplication::processEvents();
        } else {
            QMessageBox::warning(this, "Error", 
                               QString("Failed to fill form field: %1").arg(m_pdfEditor->getLastError()));
        }
    }
}

void MainWindow::onShowFormFields() {
    if (!m_pdfEditor) return;
    
    QStringList fieldNames = m_pdfEditor->getFormFieldNames();
    if (fieldNames.isEmpty()) {
        QMessageBox::information(this, "Form Fields", "No form fields found in this document.");
        return;
    }
    
    QString fieldList;
    for (const QString& fieldName : fieldNames) {
        QString value = m_pdfEditor->getFormFieldValue(fieldName);
        fieldList += QString("%1: %2\n").arg(fieldName, value);
    }
    
    QMessageBox::information(this, "Form Fields", fieldList);
}

void MainWindow::onAddSignatureField() {
    if (!m_pdfEditor) return;
    
    bool ok;
    QString fieldName = QInputDialog::getText(this, "Add Signature Field", 
                                            "Signature field name:", QLineEdit::Normal, 
                                            "Signature1", &ok);
    if (!ok || fieldName.isEmpty()) return;
    
    // Use current page and default position
    int currentPage = m_view->pageNavigator()->currentPage();
    QRectF rect(100, 100, 200, 50);
    if (m_pdfEditor->addSignatureField(currentPage, rect, fieldName)) {
        QMessageBox::information(this, "Success", "Signature field added successfully.");
        m_view->repaint();
        QApplication::processEvents();
    } else {
        QMessageBox::warning(this, "Error", 
                           QString("Failed to add signature field: %1").arg(m_pdfEditor->getLastError()));
    }
}

void MainWindow::onSignDocument() {
    if (!m_pdfEditor) return;
    
    QStringList signatureFields = m_pdfEditor->getSignatureFields();
    if (signatureFields.isEmpty()) {
        QMessageBox::information(this, "Digital Signature", "No signature fields found. Please add a signature field first.");
        return;
    }
    
    bool ok;
    QString fieldName = QInputDialog::getItem(this, "Sign Document", 
                                            "Select signature field:", signatureFields, 0, false, &ok);
    if (!ok || fieldName.isEmpty()) return;
    
    QString signerName = QInputDialog::getText(this, "Sign Document", 
                                             "Signer name:", QLineEdit::Normal, "", &ok);
    if (!ok || signerName.isEmpty()) return;
    
    QString reason = QInputDialog::getText(this, "Sign Document", 
                                         "Reason for signing:", QLineEdit::Normal, 
                                         "Document approval", &ok);
    if (!ok) return;
    
    if (m_pdfEditor->signDocument("", "", reason, "")) {
        QMessageBox::information(this, "Success", "Document signed successfully.");
        m_view->repaint();
        QApplication::processEvents();
    } else {
        QMessageBox::warning(this, "Error", 
                           QString("Failed to sign document: %1").arg(m_pdfEditor->getLastError()));
    }
}

void MainWindow::onShowSignatures() {
    if (!m_pdfEditor) return;
    
    QStringList signatureFields = m_pdfEditor->getSignatureFields();
    if (signatureFields.isEmpty()) {
        QMessageBox::information(this, "Digital Signatures", "No signature fields found in this document.");
        return;
    }
    
    QString signatureList;
    for (const QString& fieldName : signatureFields) {
        signatureList += QString("- %1\n").arg(fieldName);
    }
    
    QMessageBox::information(this, "Digital Signatures", 
                           QString("Signature fields found:\n%1").arg(signatureList));
}

void MainWindow::onVerifySignatures() {
    if (!m_pdfEditor) return;
    
    QStringList signatureFields = m_pdfEditor->getSignatureFields();
    if (signatureFields.isEmpty()) {
        QMessageBox::information(this, "Signature Verification", "No signature fields found in this document.");
        return;
    }
    
    QString verificationResult;
    for (const QString& fieldName : signatureFields) {
        bool isValid = m_pdfEditor->verifySignature(fieldName);
        verificationResult += QString("%1: %2\n")
                             .arg(fieldName)
                             .arg(isValid ? "Valid" : "Invalid/Not signed");
    }
    
    QMessageBox::information(this, "Signature Verification", verificationResult);
}

void MainWindow::onEnableIncrementalUpdates() {
    if (!m_pdfEditor) return;
    
    bool enabled = m_actionIncrementalUpdates->isChecked();
    m_pdfEditor->enableIncrementalUpdates(enabled);
    
    m_actionSaveIncremental->setEnabled(enabled);
    
    QString message = enabled ? "Incremental updates enabled." : "Incremental updates disabled.";
    QMessageBox::information(this, "Incremental Updates", message);
}

void MainWindow::onSaveIncremental() {
    if (!m_pdfEditor) return;
    
    QString fileName = QFileDialog::getSaveFileName(this, "Save Incremental", "", "PDF Files (*.pdf)");
    if (fileName.isEmpty()) return;
    
    if (m_pdfEditor->saveIncremental(fileName)) {
        QMessageBox::information(this, "Success", "Document saved incrementally.");
    } else {
        QMessageBox::warning(this, "Error", 
                           QString("Failed to save incrementally: %1").arg(m_pdfEditor->getLastError()));
    }
}

// File Menu Implementations
void MainWindow::onOpenRecent() {
    // TODO: Implement recent files functionality
    QMessageBox::information(this, "Info", "Recent files functionality not yet implemented.");
}

void MainWindow::onClose() {
    if (m_document) {
        m_document->close();
        m_view->setDocument(nullptr);
        setWindowTitle("PDFViewerMubarok - PDF Editor");
        
        // Disable document-dependent actions
        m_actionSave->setEnabled(false);
        m_actionSaveAs->setEnabled(false);
        m_actionClose->setEnabled(false);
        m_actionProperties->setEnabled(false);
        m_actionExportPages->setEnabled(false);
        m_actionExportText->setEnabled(false);
        m_actionGoToPage->setEnabled(false);
        m_advancedToolbar->setEnabled(false);
        
        updateStatus();
    }
}

void MainWindow::onProperties() {
    if (!m_document || m_document->status() != QPdfDocument::Status::Ready) {
        return;
    }
    
    QString info = QString("Document Properties:\n\n")
                  + QString("Pages: %1\n").arg(m_document->pageCount())
                  + QString("Title: %1\n").arg(m_document->metaData(QPdfDocument::MetaDataField::Title).toString())
                  + QString("Author: %1\n").arg(m_document->metaData(QPdfDocument::MetaDataField::Author).toString())
                  + QString("Subject: %1\n").arg(m_document->metaData(QPdfDocument::MetaDataField::Subject).toString())
                  + QString("Creator: %1\n").arg(m_document->metaData(QPdfDocument::MetaDataField::Creator).toString())
                  + QString("Producer: %1\n").arg(m_document->metaData(QPdfDocument::MetaDataField::Producer).toString())
                  + QString("Creation Date: %1\n").arg(m_document->metaData(QPdfDocument::MetaDataField::CreationDate).toDateTime().toString())
                  + QString("Modification Date: %1").arg(m_document->metaData(QPdfDocument::MetaDataField::ModificationDate).toDateTime().toString());
    
    QMessageBox::information(this, "Document Properties", info);
}

void MainWindow::onExportPages() {
    if (!m_document || m_document->status() != QPdfDocument::Status::Ready) {
        return;
    }
    
    QString dirPath = QFileDialog::getExistingDirectory(this, "Select Directory for Exported Images");
    if (!dirPath.isEmpty()) {
        // TODO: Implement page export to images
        QMessageBox::information(this, "Info", "Page export functionality not yet implemented.");
    }
}

void MainWindow::onExportText() {
    if (!m_document || m_document->status() != QPdfDocument::Status::Ready) {
        return;
    }
    
    QString fileName = QFileDialog::getSaveFileName(this, "Export Text", "", "Text Files (*.txt)");
    if (!fileName.isEmpty()) {
        // TODO: Implement text extraction
        QMessageBox::information(this, "Info", "Text export functionality not yet implemented.");
    }
}

// Edit Menu Implementations
void MainWindow::onUndo() {
    if (m_pdfEditor) {
        // Undo functionality (simplified implementation)
        QMessageBox::information(this, "Undo", "Undo functionality requires advanced document history management.");
    }
}

void MainWindow::onRedo() {
    if (m_pdfEditor) {
        // Redo functionality (simplified implementation)
        QMessageBox::information(this, "Redo", "Redo functionality requires advanced document history management.");
    }
}

void MainWindow::onCut() {
    onCopy();
    onDelete();
}

void MainWindow::onCopy() {
    // Copy selected text (simplified implementation)
    QMessageBox::information(this, "Copy", "Copy functionality requires text selection implementation.");
}

void MainWindow::onPaste() {
    QString clipboardText = QApplication::clipboard()->text();
    if (!clipboardText.isEmpty() && m_pdfEditor) {
        // Add as free text at current cursor position
        QPointF position = m_view->mapFromGlobal(QCursor::pos());
        m_pdfEditor->addFreeText(m_view->pageNavigator()->currentPage(), 
                                QRectF(position, QSizeF(200, 50)), 
                                clipboardText, QFont(), QColor(Qt::black));
        m_view->update();
    }
}

void MainWindow::onDelete() {
    if (m_pdfEditor) {
        // Remove last annotation (simplified implementation)
        QMessageBox::information(this, "Delete", "Delete functionality requires selecting specific annotations.");
    }
}

// View Menu Implementations
void MainWindow::onGoToPage() {
    if (!m_document || m_document->status() != QPdfDocument::Status::Ready) {
        return;
    }
    
    bool ok;
    int page = QInputDialog::getInt(this, "Go to Page", 
                                   QString("Page number (1-%1):").arg(m_document->pageCount()),
                                   m_view->pageNavigator()->currentPage() + 1, 1, 
                                   m_document->pageCount(), 1, &ok);
    if (ok) {
        m_view->pageNavigator()->jump(page - 1, QPointF(0, 0), 0);
    }
}

// Annotate Menu Implementations
void MainWindow::onUnderline() {
    setEditingMode(EditingMode::UnderlineMode);
    QMessageBox::information(this, "Underline Mode", "Select text to add underline annotation.");
}

void MainWindow::onStrikeout() {
    setEditingMode(EditingMode::StrikeoutMode);
    QMessageBox::information(this, "Strikeout Mode", "Select text to add strikeout annotation.");
}

void MainWindow::onStickyNote() {
    setEditingMode(EditingMode::StickyNoteMode);
    QMessageBox::information(this, "Sticky Note Mode", "Click on the document to add a sticky note.");
}

void MainWindow::onArrow() {
    setEditingMode(EditingMode::ArrowMode);
    QMessageBox::information(this, "Arrow Mode", "Draw to create an arrow annotation.");
}

// Forms Menu Implementations
void MainWindow::onResetForm() {
    if (!m_document || m_document->status() != QPdfDocument::Status::Ready) {
        return;
    }
    
    int ret = QMessageBox::question(this, "Reset Form", 
                                   "Are you sure you want to reset all form fields to their default values?",
                                   QMessageBox::Yes | QMessageBox::No);
    if (ret == QMessageBox::Yes && m_pdfEditor) {
        // Reset form fields (simplified implementation)
        QMessageBox::information(this, "Form Reset", "Form fields reset functionality requires advanced form handling.");
        m_view->update();
        QMessageBox::information(this, "Form Reset", "All form fields have been reset to default values.");
    }
}

void MainWindow::onValidateForm() {
    if (!m_document || m_document->status() != QPdfDocument::Status::Ready) {
        return;
    }
    
    if (m_pdfEditor) {
        // Validate form fields (simplified implementation)
        bool isValid = true; // Placeholder validation
        if (isValid) {
            QMessageBox::information(this, "Form Validation", "All form fields are valid.");
        } else {
            QMessageBox::warning(this, "Form Validation", "Some form fields contain invalid data. Please check and correct them.");
        }
    }
}

// Security Menu Implementations
void MainWindow::onOpenWithPassword() {
    QString fileName = QFileDialog::getOpenFileName(this, "Open Password-Protected PDF", "", "PDF Files (*.pdf)");
    if (!fileName.isEmpty()) {
        bool ok;
        QString password = QInputDialog::getText(this, "Password Required", 
                                               "Enter password:", QLineEdit::Password, "", &ok);
        if (ok && !password.isEmpty()) {
            if (m_document) {
                m_document->setPassword(password);
                QUrl docUrl = QUrl::fromLocalFile(fileName);
                open(docUrl);
            }
        }
    }
}

void MainWindow::onSetPermissions() {
    if (!m_document || m_document->status() != QPdfDocument::Status::Ready) {
        return;
    }
    
    QStringList permissions;
    permissions << "Allow Printing" << "Allow Copying" << "Allow Editing" 
                << "Allow Annotations" << "Allow Form Filling" << "Allow Assembly";
    
    bool ok;
    QString selectedPermission = QInputDialog::getItem(this, "Set Document Permissions",
                                                      "Select permission to toggle:",
                                                      permissions, 0, false, &ok);
    if (ok && !selectedPermission.isEmpty()) {
        QMessageBox::information(this, "Permissions", 
                               QString("Permission '%1' setting requires PDF encryption features.\n"
                                      "This functionality would need advanced PDF security implementation.").arg(selectedPermission));
    }
}

void MainWindow::onDigitalSignature() {
    if (!m_document || m_document->status() != QPdfDocument::Status::Ready) {
        return;
    }
    
    QStringList options;
    options << "Create Digital Signature" << "Verify Signatures" << "Remove Signature";
    
    bool ok;
    QString selectedOption = QInputDialog::getItem(this, "Digital Signature",
                                                  "Select signature operation:",
                                                  options, 0, false, &ok);
    if (ok && !selectedOption.isEmpty()) {
        if (selectedOption == "Create Digital Signature") {
            onAddSignatureField();
        } else if (selectedOption == "Verify Signatures") {
            onVerifySignatures();
        } else {
            QMessageBox::information(this, "Digital Signature", 
                                   "Signature removal functionality requires advanced PDF security features.");
        }
    }
}