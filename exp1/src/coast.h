#pragma once

#include <QIcon>
#include <QImage>
#include <QPainter>
#include "motion.h"

class Coast {
public:
    Coast();
    void draw(QPainter &p, const Motion &m) const;
    static QIcon icon();
private:
    struct Layer {
        QImage image;
        QPointF origin;
        double height;
    };
    QList<Layer> layers;
    QImage landscape, car;
};
