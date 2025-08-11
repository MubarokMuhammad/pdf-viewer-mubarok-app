#include "zoomselector.h"

ZoomSelector::ZoomSelector(QWidget *parent) : QComboBox(parent) {
    resetItems();
    connect(this, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ZoomSelector::onIndexChanged);
}

void ZoomSelector::resetItems() {
    clear();
    addItem("Fit Width");
    addItem("Fit Page");
    addItem("50%");
    addItem("75%");
    addItem("100%");
    addItem("125%");
    addItem("150%");
    addItem("200%");
    setCurrentIndex(4);
}

void ZoomSelector::setZoomFactor(qreal factor) {const int percents[] = {50, 75, 100, 125, 150, 200};
    for (int i = 0; i < 6; ++i) {
        if (qAbs(factor - (percents[i] / 100.0)) < 0.01) {
            setCurrentIndex(2 + i);
            return;
        }
    }
}

void ZoomSelector::setZoomMode(QPdfView::ZoomMode mode) {
    if (mode == QPdfView::ZoomMode::FitToWidth)
        setCurrentIndex(0);
    else if (mode == QPdfView::ZoomMode::FitInView)
        setCurrentIndex(1);
}

void ZoomSelector::onIndexChanged(int index) {
    switch (index) {
        case 0:
            emit zoomModeChanged(QPdfView::ZoomMode::FitToWidth);
            break;
        case 1:
            emit zoomModeChanged(QPdfView::ZoomMode::FitInView);
            break;
        case 2: emit zoomModeChanged(QPdfView::ZoomMode::Custom); emit zoomFactorChanged(0.5); break;
        case 3: emit zoomModeChanged(QPdfView::ZoomMode::Custom); emit zoomFactorChanged(0.75); break;
        case 4: emit zoomModeChanged(QPdfView::ZoomMode::Custom); emit zoomFactorChanged(1.0); break;
        case 5: emit zoomModeChanged(QPdfView::ZoomMode::Custom); emit zoomFactorChanged(1.25); break;
        case 6: emit zoomModeChanged(QPdfView::ZoomMode::Custom); emit zoomFactorChanged(1.5); break;
        case 7: emit zoomModeChanged(QPdfView::ZoomMode::Custom); emit zoomFactorChanged(2.0); break;
        default:
            break;
    }
}