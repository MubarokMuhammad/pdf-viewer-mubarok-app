#include "pageselector.h"

PageSelector::PageSelector(QWidget *parent) : QSpinBox(parent) {
    setMinimum(1);
    setMaximum(1);
    setValue(1);
    connect(this, QOverload<int>::of(&QSpinBox::valueChanged), this, &PageSelector::onValueChanged);
}

void PageSelector::setDocument(QPdfDocument *doc) {
    m_doc = doc;
    int count = m_doc ? m_doc->pageCount() : 0;
    setMaximum(qMax(1, count));
    setValue(count > 0 ? 1 : 1);
}

void PageSelector::onValueChanged(int value) {
    if (!m_doc || m_doc->pageCount() == 0) return;
    int pageIndex = qBound(0, value - 1, m_doc->pageCount() - 1);
    emit currentPageChanged(pageIndex);
}