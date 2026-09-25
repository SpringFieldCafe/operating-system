#include "coast.h"
#include <QPainterPath>
#include <QRandomGenerator>
#include <cmath>

namespace {
using P = QPainter;
using V = QPointF;
constexpr double pi = 3.141592653589793;
const double heading = std::atan2(Motion::dy, Motion::dx) * 180 / pi;

void disc(P &p, double x, double y, double w, double h, QColor c) {
    p.setPen(Qt::NoPen);
    p.setBrush(c);
    p.drawEllipse(V(x,y), w,h);
}
void box(P &p,double x,double y,double w,double h,double r,QBrush c) {
    p.setPen(Qt::NoPen);
    p.setBrush(c);
    p.drawRoundedRect(QRectF(x,y,w,h), r,r);
}
void box(P &p,double x,double y,double w,double h,double r,const char *c) {
    box(p,x,y,w,h,r,QColor(c));
}
void poly(P &p, std::initializer_list<V> v, QColor c) {
    p.setPen(Qt::NoPen);
    p.setBrush(c);
    p.drawPolygon(v.begin(), int(v.size()));
}
void stroke(P &p, V a, V b, double w, QColor c) {
    p.setPen(QPen(c,w,Qt::SolidLine,Qt::RoundCap));
    p.drawLine(a,b);
}
void path(P &p, const QPainterPath &q, double width, QColor c) {
    p.setPen(QPen(c,width,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawPath(q);
}

void shrub(P &p, double x, double y, double r) {
    disc(p,x+4,y+5,1.1*r,.67*r,QColor(33,95,68,75));
    disc(p,x,y,.99*r,.72*r,"#228763");
    disc(p,x-.36*r,y-.21*r,.66*r,.57*r,"#39a863");
    disc(p,x+.3*r,y-.1*r,.58*r,.48*r,"#53b960");
    disc(p,x-.3*r,y-.37*r,.48*r,.35*r,"#7bcc62");
    disc(p,x+.09*r,y-.35*r,.23*r,.18*r,"#9ad563");
}


struct Camera {
    V offset, eye;

    explicit Camera(double t)
        : offset(V(Motion::dx,Motion::dy)*(.14*(t-.5))),
          eye(V(Motion::width/2,Motion::height/2)+offset) {}

    double factor(double z) const { return 1280/(1280-z); }
    V project(V ground,double z) const { return eye+(ground-eye)*factor(z); }
    V shadow(V ground,double z) const { return ground+V(.45,.55)*z; }
};

void leaves(P &p, double angle, double size, bool shade) {
    p.save();
    p.rotate(angle);
    p.scale(size,size);
    for(int i=0;i<11;++i) {
        p.save();
        p.rotate(32.7*i+6*std::sin(9*i));
        const double k=.84+.2*std::cos(3*i);
        p.scale(k,i%2?1:-1);
        QPainterPath leaf;
        leaf.cubicTo(14,-14,40,-21,58,4);
        leaf.quadTo(50,0,44,1);
        for (int a=40; a>=12; a-=7) {
            leaf.lineTo(a,-4); leaf.lineTo(a+2,1); leaf.lineTo(a-5,3);
        }
        leaf.lineTo(0,0);
        p.fillPath(leaf,QColor(shade?"#163f3f":(i%2?"#037b5b":"#159550")));
        if (!shade) {
            QPainterPath half;
            half.cubicTo(14,-14,40,-21,58,4);
            half.quadTo(34,-14,0,0);
            p.fillPath(half,QColor(i%2?"#5fc65a":"#a9db55"));
            stroke(p,{3,-1},{17,-4},1,"#c0df66");
        }
        p.restore();
    }
    p.restore();
}

void palm(P &p, const Camera &cam, V base, double size, double angle, bool groundOnly) {
    const double z=size*82;
    V foot=base, crown=cam.project(foot,z), shade=cam.shadow(foot,z);
    if (groundOnly) {
        p.save();
        stroke(p,foot,shade,6*size,QColor(16,52,49,65));
        p.translate(shade);
        p.setOpacity(.16);
        leaves(p,angle,size,true);
        p.restore();
        return;
    }
    stroke(p,foot,crown,8*size,"#8f6736");
    stroke(p,foot-V(1,1),crown-V(1,1),4*size,"#d1954b");
    p.save();
    p.translate(crown);
    leaves(p,angle,size*cam.factor(z),false);
    disc(p,0,0,5,5,"#639b33");
    disc(p,-2,-2,3,3,"#ebc440");
    p.restore();
}

void beach(P &p, double x, double y, double s, const char *accent) {
    p.save();
    p.translate(x,y); p.scale(s,s);
    p.save();
    p.translate(31,6); p.rotate(21);
    box(p,-10,-21,24,48,2,"#d8aa64");
    box(p,-12,-24,24,48,2,"#fffced");
    for (int j=-3;j<=3;++j) box(p,-12,6*j-2,24,3,0,accent);
    p.restore();
    disc(p,10,10,26,22,QColor(100,62,53,80));
    for(int j=0;j<12;++j) {
        double a=j*pi/6+.22,b=a+pi/6;
        poly(p,{{0,0},{26*cos(a),23*sin(a)},{26*cos(b),23*sin(b)}},
             j%2?"#fffae1":accent);
    }
    disc(p,0,0,3,3,"#fffafe");
    p.restore();
}

void alongRoad(P &p) {
    p.translate(Motion::x0,Motion::y0);
    p.rotate(heading);
}
double shore(double s) {
    return 169 + 18*std::sin(s*.013) + 12*std::cos(s*.026) + 6*std::cos(s*.06);
}

QPainterPath foam(double from,double to,double offset,double phase) {
    QPainterPath curve;
    for(double x=from; x<=to; x+=3) {
        const double y=shore(x)+offset+2.1*std::sin(x*.12+phase)+1.6*std::cos(x*.22-phase);
        if (x==from) curve.moveTo(x,y);
        else curve.lineTo(x,y);
    }
    return curve;
}

void coastLine(P &p, QRandomGenerator &rng) {
    p.save(); alongRoad(p);
    p.fillRect(QRectF(-200,-560,1620,690), QColor("#afe078"));
    p.fillRect(QRectF(-200,44,1620,600), QColor("#ffdf99"));
    QLinearGradient sea(0,180,0,518);
    sea.setColorAt(0,"#55dfca");
    sea.setColorAt(.37,"#14c7c9");
    sea.setColorAt(1,"#087fb3");
    QPainterPath water=foam(-200,1420,0,0);
    water.lineTo(1420,680);water.lineTo(-200,680);water.closeSubpath();
    p.fillPath(water,sea);
    for(int i=0;i<5;++i) {
        const QPainterPath curve=foam(-200,1420,6+i*14,0);
        path(p,curve,46-i*4,QColor(249,255,212,108-i*20));
    }
    path(p,foam(-200,1420,-3,0),9,QColor(254,255,239,188));
    for(int j=0;j<520;++j) {
        double x=rng.bounded(1350)-100, y=65+rng.bounded(113);
        if (y<shore(x)-14) disc(p,x,y,1+rng.generateDouble()*2,1,QColor(189,110,32,57));
    }
    for(int i=0;i<90;++i){
        double x=rng.bounded(1250), y=-175-rng.bounded(320);
        disc(p,x,y,30+rng.bounded(90),30+rng.bounded(46),
             i%2?QColor(243,240,121,64):QColor(75,173,70,48));
    }
    for(int i=0;i<900;++i) {
        double x=rng.bounded(1250), y=-123-rng.bounded(370);
        stroke(p,{x,y},{x+2,y-3},2,QColor(38,133,81,66));
        if (i%3==0) disc(p,x+5,y-2,2,1.7,i%2?"#fff8dc":"#ffbb43");
    }
    QPainterPath trail(V(663,-98));
    trail.cubicTo(685,-206,568,-257,770,-247);
    trail.cubicTo(1040,-233,872,-380,1060,-401);
    path(p,trail,38,"#a3cb63"); path(p,trail,33,"#fae4a6");
    path(p,trail,19,"#f5d393");
    p.restore();
    for(int j=0;j<300;++j) {
        const double x=rng.bounded(972)-100, y=rng.bounded(600);
        if(y<230+.43*x)continue;
        disc(p,x,y,2+rng.bounded(20),1+rng.bounded(3),QColor(205,255,243,56));
    }
}

void road(P &p, QRandomGenerator &rng) {
    p.save(); alongRoad(p);
    auto band=[&](double y, double h, QColor color) {
        p.fillRect(QRectF(-230,y,1600,h),color);
    };
    band(-117,171,"#c6c187");band(-113,166,"#eee2b7");
    band(-105,147,"#a1a99d");band(-102,141,"#607281");
    band(-97,132,"#465c70");band(-96,126,"#536979");
    for(double y:{-76.,-54.,-11.,11.}) band(y-5,10,QColor(28,53,71,25));
    for(int j=0;j<6300;++j)
        disc(p,rng.bounded(1400)-150,rng.bounded(140)-102,
             .3+rng.generateDouble()*1.4,.52,j%3?QColor(227,240,230,35):QColor(13,35,42,65));
    band(-96,3,"#fffbe2");band(28,3,"#fffbe2");
    band(-36,2.7,"#ffcd61");band(-30,2.7,"#ffcd61");
    for(int x=-60; x<1300; x+=360) {
        p.save();
        p.translate(x,-63);
        poly(p,{{-15,0},{-4,-8},{-4,-3},{16,-3},{16,3},{-4,3},{-4,8}},QColor(249,246,227,190));
        p.restore();
    }
    for (int x=-100;x<1200;x+=55) {
        box(p,x+2,46,47,5,1,QColor(0,40,57,45));
        box(p,x,41,47,6,1,"#698387");box(p,x,40,47,3,1,"#fcffed");
        for (int a:{0,42}) {
            box(p,x+a,38,5,10,1,"#506469");
            box(p,x+a,38,5,4,1,"#ffffff");
        }
    }
    for(int x=0;x<1300;x+=83) {
        if(x>610 && x<695) continue;
        box(p,x+5,-111,14,5,2,QColor(30,66,53,67));
        box(p,x,-117,7,13,1,"#ffffe9");box(p,x,-114,7,5,0,"#df7041");
    }
    p.restore();
}


void ground(P &p,QRandomGenerator &rng) {
    for(int i=0;i<67;++i) {
        double x=350+rng.bounded(870);
        double y=-63+rng.bounded(90);
        if(x>1035) y=rng.bounded(272)-30;
        shrub(p,x,y,14+rng.bounded(22));
    }
    for(int i=0;i<9;++i) shrub(p,636-rng.bounded(134),113-rng.bounded(30),10+rng.bounded(14));
    for(int i=0;i<8;++i) shrub(p,925+rng.bounded(189),228+rng.bounded(40),13+rng.bounded(17));
    disc(p,869,164,79,79,"#a5bf6b");
    disc(p,869,164,75,75,"#f9e9be");
    disc(p,869,164,66,66,"#d7d4ae");
    disc(p,869,164,61,61,"#ffedbe");
    beach(p,230,246,1.06,"#ff6048");beach(p,323,293,.81,"#087cb3");
    beach(p,606,421,.98,"#f79712");
    for(int i=-1;i<15;++i) {
        double x=42+i*77, y=.43*x+89+7*sin(i*3);
        shrub(p,x,y,7+i%3*3);
    }
    for (const auto &center : {V(14,249),V(393,376),V(547,471),V(637,530)}) {
        for(int i=0;i<10;++i) {
            const V a=center+V(rng.bounded(57)-25,rng.bounded(37)-18);
            const double r=6+rng.bounded(13);
            disc(p,a.x()+3,a.y()+5,r+1,r*.85,QColor(34,73,72,109));
            disc(p,a.x(),a.y(),r,r*.82,"#9f8e75");
            disc(p,a.x()-r*.16,a.y()-r*.23,r*.78,r*.56,"#c2b49a");
            disc(p,a.x()-r*.22,a.y()-r*.41,r*.47,r*.24,"#f2dcb8");
        }
    }
}

void cottage(P &p,const Camera &cam) {
    V center(680,79);
    auto corner=[&](double x,double y){
        return center+V(.92*x-.392*y,.392*x+.92*y);
    };
    V a=corner(-72,-43),b=corner(72,-43),c=corner(72,43),d=corner(-72,43);
    V u=cam.project(a,55),v=cam.project(b,55),w=cam.project(c,55),q=cam.project(d,55);
    poly(p,{a,b,cam.shadow(b,60),cam.shadow(c,60),cam.shadow(d,60),d},QColor(26,86,64,68));
    poly(p,{a,d,q,u},"#ffe6ae");poly(p,{d,c,w,q},"#d0af7d");
    for(double j:{.13,.56,.75}) {
        V l=d+(c-d)*j, r=l+(c-d)*.1;
        poly(p,{cam.project(l,12),cam.project(r,12),cam.project(r,41),cam.project(l,41)},"#315567");
    }
    V g=cam.project(corner(-37,0),82),h=cam.project(corner(37,0),82);
    poly(p,{u,v,h,g},"#ff9357"); poly(p,{v,w,h},"#b84637");
    poly(p,{w,q,g,h},"#e7613c"); poly(p,{q,u,g},"#ffb160");
    for (int i=1; i<10; ++i) {
        const double f=i*.1;
        stroke(p,u+(g-u)*f,v+(h-v)*f,1.7,"#e77945");
        stroke(p,q+(g-q)*f,w+(h-w)*f,1.6,"#c54e35");
    }
    for(auto pt:{u,q}) stroke(p,pt,g,4,"#ffbd75");
    for(auto pt:{v,w}) stroke(p,pt,h,4,"#fa8959");
    stroke(p,g,h,6,"#a8422b");stroke(p,g-V(0,2),h-V(0,2),4,"#ffc074");
    V chimney=cam.project(corner(30,-24),85);
    p.save();p.translate(chimney);p.rotate(heading);
    box(p,-11,-8,18,20,1,"#a94126");
    box(p,-9,-11,19,19,1,"#fff2cf");
    box(p,-5,-7,11,11,1,"#594c42");
    p.restore();
}

void lighthouse(P &p,const Camera &cam, int tier) {
    const V ground(869,164);
    auto ring=[&](double z,double r,QColor color) {
        V o=cam.project(ground,z);
        disc(p,o.x(),o.y(),r*cam.factor(z),r*cam.factor(z),color);
    };
    if (tier == 0) {
        const V shade=cam.shadow(ground,200);
        QPainterPath shadow;
        shadow.moveTo(ground+V(-35,25));
        shadow.lineTo(shade+V(-19,18));shadow.lineTo(shade+V(24,-16));
        shadow.lineTo(ground+V(35,-24));shadow.closeSubpath();
        p.fillPath(shadow,QColor(35,80,65,69));
        disc(p,shade.x(),shade.y(),26,26,QColor(35,80,65,69));

        ring(0,47,"#a99c79");ring(6,46,"#faffed");
    }
    for (int z=8;z<=157;z+=2) {
        if (z/33 != tier) continue;
        const V o=cam.project(ground,z);
        double r=(40.-.102*z)*cam.factor(z);
        QLinearGradient paint(o-V(r*.7,r*.7),o+V(r*.7,r*.7));
        bool red=(z/33)%2;
        paint.setColorAt(0,red?"#ff7552":"#fff9d7");
        paint.setColorAt(1,red?"#bb3733":"#c9c5b1");
        p.setPen(Qt::NoPen);
        p.setBrush(paint);
        p.drawEllipse(o,r,r);
    }
    if (tier != 5) return;
    ring(157,34,"#173e50");ring(165,33,"#fdf9dd");ring(166,30,"#426577");
    ring(166,24,"#183848");
    for(int i=0;i<16;++i) {
        const double a=i*pi/8;
        V pt=ground+V(cos(a),sin(a))*32;
        stroke(p,cam.project(pt,165),cam.project(pt,178),1.5,"#143d4a");
    }
    p.setBrush(Qt::NoBrush);p.setPen(QPen(QColor("#193d4b"),2));
    p.drawEllipse(cam.project(ground,178),37,37);
    for(int z=167;z<=194;z+=2)ring(z,18,z<189?"#ffcf60":"#1e4953");
    V apex=cam.project(ground,208);
    for(int i=0;i<12;++i) {
        const double a=i*pi/6;
        V l=ground+V(cos(a),sin(a))*23,r=ground+V(cos(a+pi/6),sin(a+pi/6))*23;
        poly(p,{cam.project(l,194),cam.project(r,194),apex},i%2?"#fa6246":"#d64236");
    }
    ring(209,5,"#fee1a4");ring(213,3,"#25475b");
}

void trees(P &p,const Camera &cam,bool groundOnly) {
    palm(p,cam,{492,59},.88,37,groundOnly);
    palm(p,cam,{560,68},.65,8,groundOnly);
    palm(p,cam,{992,117},1.09,12,groundOnly);
    palm(p,cam,{1030,174},.81,67,groundOnly);
    palm(p,cam,{1045,279},.76,33,groundOnly);
    palm(p,cam,{58,158},.99,-12,groundOnly);
    palm(p,cam,{129,201},.86,75,groundOnly);
    palm(p,cam,{433,329},.79,15,groundOnly);
    palm(p,cam,{504,365},.89,48,groundOnly);
    palm(p,cam,{738,469},.96,51,groundOnly);
    palm(p,cam,{800,494},.73,22,groundOnly);
}

QImage sportsCar() {
    QImage img(300,156,QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    P p(&img);
    p.setRenderHint(P::Antialiasing);
    p.translate(150,78);
    p.scale(2,2);
    for (int d=0;d<5;++d)
        box(p,-48-d, -20-d,104+2*d,49+2*d,16,QColor(7,31,49,39));
    for (double x:{-39.,23.})
        for(double y:{-26.,18.}) box(p,x,y,21,8,3,"#152d3b");
    box(p,-54,-21,108,44,12,"#632e36");
    box(p,-55,-19,109,39,9,"#dadfdb");
    box(p,-51,-24,101,48,13,"#b73331");
    QLinearGradient red(0,-24,0,22);
    red.setColorAt(0,"#ffb078");red.setColorAt(.18,"#ff6246");
    red.setColorAt(.67,"#fb4838");red.setColorAt(1,"#d32e2e");
    box(p,-51,-23,103,45,12,red);
    for(int y:{-8,2}) box(p,-51,y,102,6,0,"#fff3cf");
    for(int y:{-19,13}) {
        box(p,42,y-1,8,9,4,"#a34131");
        box(p,44,y,6,7,3,"#ffffcd");
        box(p,-52,y,5,7,2,"#8d252f");
        box(p,-51,y+1,3,4,1,"#ff9961");
    }
    for(int i=0;i<3;++i)
        for(int y:{-15,10}) box(p,29+3*i,y,1.5,5,1,"#ae352f");
    for (int side:{-1,1}) {
        stroke(p,{14,side*19.},{12,side*27.},3,"#263f50");
        box(p,8,side*26-3,10,6,3,"#ee4131");
        stroke(p,{-41,side*20.},{37,side*20.},1.2,"#ffa882");
    }
    box(p,-34,-19.5,58,39,10,"#ffc29a");
    box(p,-33,-18.5,56,37,9,"#152f41");
    QPainterPath glass(V(8,-15));
    glass.cubicTo(25,-18,25,18,8,15);glass.lineTo(8,-15);
    p.fillPath(glass,QColor("#31617a"));
    poly(p,{{10,-13},{16,-12},{21,-3},{20,3},{10,-6}},"#7db8c6");
    poly(p,{{-31,-10},{-22,-15},{-22,14},{-30,10}},"#486f81");
    box(p,-22,-16,31,32,6,"#fa4d37");
    for(int y:{-8,2}) box(p,-22,y,31,6,0,"#fff5d6");
    stroke(p,{-17,-15},{6,-15},1.8,"#ffc193");
    box(p,-54,-5,3,10,1,"#fff1b6");
    return img;
}


void boat(P &p, const Camera &cam,double t) {
    V pos(144+7*sin(.55*t),378+5*sin(1.2*t));
    p.save();
    p.translate(pos);p.rotate(-28+3*sin(1.1*t));
    for(int j=0;j<3;++j) {
        QPainterPath w(V(-19-j*5,42+j*7+sin(t*2)*2));
        w.quadTo(0,57+j*7,19+j*5,42+j*7);
        path(p,w,2,QColor(202,255,247,158-j*40));
    }
    QPainterPath hull(V(0,-57));
    hull.cubicTo(21,-34,25,-13,18,37);
    hull.quadTo(0,42,-18,37);
    hull.cubicTo(-25,-13,-21,-34,0,-57);
    p.translate(6,3);
    p.fillPath(hull,QColor(0,78,113,100));
    p.translate(-6,-3);
    p.fillPath(hull,QColor("#fffbe6"));
    path(p,hull,2,"#d2dfc8");
    box(p,-14,-12,28,46,4,"#dc9760");
    for(int i=0;i<6;++i) stroke(p,{-12.,27.-i*4},{12.,27.-i*4},1,"#af6f48");
    disc(p,0,-32,7,8,"#94c7ca");
    box(p,-13,17,26,6,2,"#fef8e6");
    p.restore();
    p.save();p.translate(cam.project(pos,12));p.rotate(-28+3*sin(1.1*t));
    box(p,-15,-20,30,30,9,"#15506a");
    box(p,-12,-13,24,25,6,"#f3faf1");
    box(p,-9,-9,18,7,2,"#6ec7d5");
    p.restore();
}

void nature(P &p,const Camera &cam,double t) {
    p.save(); alongRoad(p);
    for(int k=0;k<11;++k) {
        const double phase=t*1.5+k*1.9;
        path(p,foam(20+74*k,81+74*k,11+4*sin(phase),phase),3,QColor(255,255,251,197));
        path(p,foam(46+74*k,88+74*k,21+4*sin(phase),phase),2,QColor(255,255,250,144));
    }
    p.restore();
    for(int i=0;i<75;++i) {
        double x=std::fmod(51.*i+7.*i*i,650.), y=std::fmod(139.*i,275.)+238;
        if(y<250+.43*x)continue;
        const double a=.5+.5*sin(2*t+i*5.);
        stroke(p,{x,y},{x+4+a*13,y},1+a,QColor(210,255,253,50+int(132*a)));
    }
    boat(p,cam,t);
    for(int i=0;i<3;++i) {
        const double x=317+i*45+24*sin(.34*t+i*.25), y=434+(i==1?24:0)+10*cos(.66*t+i);
        const double wing=9+5*sin(3*t+i);
        for (double d:{-1.,1.}) {
            QPainterPath q(V(x,y));
            q.quadTo(x+7*d,y-wing,x+16*d,y-wing*.7);
            p.save();p.translate(6,12);path(p,q,3,QColor(9,106,133,109));p.restore();
            path(p,q,3,"#fffef0");
        }
    }
}
}

Coast::Coast()
    : landscape(Motion::width+180,Motion::height+100,QImage::Format_RGB32), car(sportsCar()) {
    landscape.fill(QColor("#a6db79"));
    P p(&landscape);
    p.setRenderHint(P::Antialiasing);
    QRandomGenerator rng(47);
    p.translate(90,50);
    coastLine(p,rng);
    road(p,rng);
    ground(p,rng);
    Camera fixed(.5);
    trees(p,fixed,true);
    auto layer=[&](QRect bbox,double z,auto draw) {
        QImage sprite(bbox.size(),QImage::Format_ARGB32_Premultiplied);
        sprite.fill(Qt::transparent);
        QPainter painter(&sprite);
        painter.setRenderHint(P::Antialiasing);
        painter.translate(-bbox.topLeft());
        draw(painter);
        painter.end();
        layers.append({sprite, bbox.topLeft(), z});
    };
    layer({535,-40,295,249},55,[&](P &a){cottage(a,fixed);});
    for (int i=0;i<=5;++i) {
        layer({790,60,242,270},i==5?185:i*33+15,
              [&](P &a){lighthouse(a,fixed,i);});
    }
    layer({-90,-50,1300,620},76,[&](P &a){trees(a,fixed,false);});
}

void Coast::draw(QPainter &p, const Motion &m) const {
    const Camera cam(m.progress());
    p.setRenderHint(P::SmoothPixmapTransform);
    p.translate(-cam.offset);
    p.drawImage(V(-90,-50),landscape);
    nature(p,cam,m.seconds());
    for(const Layer &layer: layers)
        p.drawImage(layer.origin + cam.offset*(1-cam.factor(layer.height)),layer.image);
    p.translate(V(m.x(),m.y())+cam.offset);
    p.rotate(heading);
    for(int i=0;i<3;++i) {
        double y=(i-1)*13;
        const double len=(8.+m.gear*5)*(1+.19*sin(12*m.seconds()+i*3));
        stroke(p,{-64-len,y},{-61.,y},2,QColor(255,252,222,146));
    }
    p.drawImage(QRectF(-75,-39,150,78),car);
}

QIcon Coast::icon() {
    QPixmap icon(96,96);
    icon.fill(Qt::transparent);
    P p(&icon); p.setRenderHint(P::Antialiasing);
    box(p,0,0,96,96,24,"#006f70");
    disc(p,48,41,24,24,"#ffb24a");
    for(int y:{48,64}) {
        QPainterPath w(V(13,y));
        w.cubicTo(36,y-16,58,y+16,83,y);
        path(p,w,12,"#006f70");path(p,w,6,y==48?"#fff4cd":"#6ae8d1");
    }
    p.end();
    return QIcon(icon);
}
