#include "coast.h"
#include <QPainterPath>
#include <QRandomGenerator>
#include <cmath>

namespace {
using P = QPainter;
using V = QPointF;
constexpr double pi = 3.141592653589793;
const double heading = std::atan2(Motion::dy, Motion::dx) * 180 / pi;
