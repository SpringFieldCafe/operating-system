#include "motion.h"
#include <iomanip>
#include <iostream>

int main() {
    Motion m;
    m.gear = 1;
    m.elapsed = 10'087'832'890;
    m.distance = 252'278'936'980;
    m.hidden = true;
    m.advance(15'897'977'365);
    std::cout << "distance_nm=" << m.distance
              << " background_ns=" << m.background << '\n'
              << std::fixed << std::setprecision(3)
              << "x=" << m.x() << " y=" << m.y() << '\n';
    return m.distance == 368'481'826'480 && m.background == 5'810'144'475 ? 0 : 1;
}
