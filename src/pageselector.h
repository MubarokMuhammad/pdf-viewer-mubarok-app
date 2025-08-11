#ifndef PAGESELECTOR_H
#define PAGESELECTOR_H

#include <QWidget>
#include <QSpinBox>
#include <QPdfDocument>

class PageSelector : public QSpinBox {
    Q_OBJECT
public:
    explicit PageSelector(QWidget *parent = nullptr);

    void setDocument(QPdfDocument *doc);

signals:
    void currentPageChanged(int pageIndex);

private slots:
    void onValueChanged(int value);

private:
    QPdfDocument *m_doc { nullptr };
};

#endif 