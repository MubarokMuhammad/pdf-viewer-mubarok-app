#ifndef ZOOMSELECTOR_H
#define ZOOMSELECTOR_H

#include <QWidget>
#include <QComboBox>
#include <QPdfView>

class ZoomSelector : public QComboBox {
    Q_OBJECT
public:
    explicit ZoomSelector(QWidget *parent = nullptr);

public slots:
    void setZoomFactor(qreal factor);
    void setZoomMode(QPdfView::ZoomMode mode);

signals:
    void zoomFactorChanged(qreal factor);
    void zoomModeChanged(QPdfView::ZoomMode mode);

private slots:
    void onIndexChanged(int index);

private:
    void resetItems();
};

#endif 