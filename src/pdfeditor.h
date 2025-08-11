#ifndef PDFEDITOR_H
#define PDFEDITOR_H

#include <QObject>
#include <QString>
#include <QColor>
#include <QRectF>
#include <QPointF>
#include <QFont>
#include <QFileInfo>
#include <QDebug>
#include <QByteArray>
#include <QSizeF>
#include <QStringList>
#include <memory>

namespace PoDoFo {
    class PdfMemDocument;
    class PdfPage;
    class PdfAnnotation;
    class PdfPainter;
}

class PDFEditor : public QObject
{
Q_OBJECT

public:
    enum class AnnotationType {
        Highlight,
        Note,
        FreeText,
        Rectangle,
        Circle,
        Line
    };

    enum class FormFieldType {
        TextBox,
        CheckBox,
        RadioButton,
        ComboBox,
        ListBox
    };

    explicit PDFEditor(QObject* parent = nullptr);
    ~PDFEditor();

    bool loadDocument(const QString& filePath);
    bool saveDocument(const QString& filePath = QString());
    bool saveDocumentAs(const QString& filePath);
    void closeDocument();
    bool isDocumentLoaded() const;

    bool addHighlight(int pageIndex, const QRectF& rect, const QColor& color = QColor(255, 255, 0, 128));
    bool addNote(int pageIndex, const QPointF& position, const QString& content, const QColor& color = QColor(255, 255, 0));
    bool addFreeText(int pageIndex, const QRectF& rect, const QString& text, const QFont& font, const QColor& textColor = QColor(0, 0, 0));
    bool addRectangle(int pageIndex, const QRectF& rect, const QColor& borderColor = QColor(255, 0, 0), const QColor& fillColor = QColor(255, 0, 0, 50));
    bool addCircle(int pageIndex, const QRectF& rect, const QColor& borderColor = QColor(0, 255, 0), const QColor& fillColor = QColor(0, 255, 0, 50));
    bool addLine(int pageIndex, const QPointF& start, const QPointF& end, const QColor& color = QColor(0, 0, 255), float width = 1.0f);

    bool addTextBox(int pageIndex, const QRectF& rect, const QString& fieldName, const QString& defaultValue = "");
    bool addCheckBox(int pageIndex, const QRectF& rect, const QString& fieldName, bool checked = false);
    bool addRadioButton(int pageIndex, const QRectF& rect, const QString& groupName, const QString& value);
    bool addComboBox(int pageIndex, const QRectF& rect, const QString& fieldName, const QStringList& options);
    bool fillFormField(const QString& fieldName, const QString& value);
    QStringList getFormFieldNames() const;
    QString getFormFieldValue(const QString& fieldName) const;
    
    bool addSignatureField(int pageIndex, const QRectF& rect, const QString& fieldName);
    bool signDocument(const QString& certificatePath, const QString& password, const QString& reason = "", const QString& location = "");
    bool verifySignature(const QString& fieldName) const;
    QStringList getSignatureFields() const;
    
    bool enableIncrementalUpdates(bool enable = true);
    bool saveIncremental(const QString& filePath = QString());
    int getRevisionCount() const;
    bool revertToRevision(int revision);

    bool addText(int pageIndex, const QPointF& position, const QString& text, const QFont& font, const QColor& color = QColor(0, 0, 0));
    bool insertText(int pageIndex, const QPointF& position, const QString& text, const QFont& font, const QColor& color = QColor(0, 0, 0));

    bool insertImage(int pageIndex, const QRectF& rect, const QString& imagePath);

    int getPageCount() const;
    QSizeF getPageSize(int pageIndex) const;
    bool addPage(const QSizeF& size = QSizeF(595, 842)); 
    bool deletePage(int pageIndex);

    QString getLastError() const;
    bool hasUnsavedChanges() const;
    QString getFilePath() const { return m_filePath; }
    QByteArray getDocumentData() const;

private:
    std::unique_ptr<PoDoFo::PdfMemDocument> m_document;
    QString m_filePath;
    QString m_lastError;
    bool m_hasUnsavedChanges;
    bool m_incrementalUpdatesEnabled;
    int m_currentRevision;
    QStringList m_revisionHistory;

    PoDoFo::PdfPage* getPage(int pageIndex);
    bool validatePageIndex(int pageIndex);
    void setError(const QString& error);
    QColor podofoColorFromQt(const QColor& qtColor);
    QRectF qtRectFromPodofo(const QRectF& podofoRect, double pageHeight);
    QRectF podofoRectFromQt(const QRectF& qtRect, double pageHeight);
};

#endif 