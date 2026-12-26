/**
 * Rectangular Beam Properties Qt front end.
 *
 * Plot paints live geometry (cross-section, supports, point load, UDL, and
 * torsion) before calculation. After Calculate it also paints the three
 * result diagrams. The input form is the sole source of the live preview.
 * The ten-line input text format matches the original console application.
 */
#include "Beam.h"
#include <QApplication>
#include <QWidget>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QPainterPath>
#include <QLineF>
#include <QPolygonF>
#include <cmath>
#include <QPixmap>
#include <QMessageBox>
#include <QDoubleValidator>
#include <QIntValidator>
#include <QVector>
#include <QFile>
#include <QFileDialog>
#include <QTextStream>
#include <QCoreApplication>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QPointF>
#include <algorithm>

/** Custom-painted display: live beam drawings, result diagrams, and zoom. */
class Plot: public QWidget {
public:
    QVector<double> x,m,s,t;
    bool ready=false;
    double depth=0,beamWidth=0,length=0,pLoad=0,pLocation=0,wLoad=0,torque=0,tLocation=0;
    char support='s';
    double zoomFactor=1.0;
    QPointF panOffset;
    QPointF dragStart;
    bool panEnabled=false;
    bool dragging=false;
    Plot(QWidget*p=nullptr):QWidget(p){setMinimumHeight(600);setStyleSheet("background:rgba(255,255,255,232);border:1px solid #ccd5df;border-radius:6px;");}
    /** Copy current form values into the preview model, including the support choice. */
    void setBeam(double d,double w,double len,double p,double pl,double udl,double tor,double tl,char sup){depth=d;beamWidth=w;length=len;pLoad=p;pLocation=pl;wLoad=udl;torque=tor;tLocation=tl;support=sup;update();}
    void clearResults(){x.clear();m.clear();s.clear();t.clear();ready=false;update();}
    /** Zoom the complete display by a relative factor, clamped to 0.5x–3x. */
    void setZoom(double factor){zoomFactor=qBound(0.5,zoomFactor*factor,3.0);update();}
    void setPanEnabled(bool enabled){panEnabled=enabled;setCursor(enabled?Qt::OpenHandCursor:Qt::ArrowCursor);}
    void mousePressEvent(QMouseEvent*event) override {if(panEnabled&&event->button()==Qt::LeftButton){dragging=true;dragStart=event->localPos();setCursor(Qt::ClosedHandCursor);event->accept();return;}QWidget::mousePressEvent(event);}
    void mouseMoveEvent(QMouseEvent*event) override {if(dragging){QPointF now=event->localPos();panOffset+=now-dragStart;dragStart=now;update();event->accept();return;}QWidget::mouseMoveEvent(event);}
    void mouseReleaseEvent(QMouseEvent*event) override {if(dragging&&event->button()==Qt::LeftButton){dragging=false;setCursor(panEnabled?Qt::OpenHandCursor:Qt::ArrowCursor);event->accept();return;}QWidget::mouseReleaseEvent(event);}
    void wheelEvent(QWheelEvent*event) override {if(event->angleDelta().y()!=0){setZoom(event->angleDelta().y()>0?1.15:1.0/1.15);event->accept();}else QWidget::wheelEvent(event);}
    void paintEvent(QPaintEvent*) override {
        QPainter q(this);q.setRenderHint(QPainter::Antialiasing);q.translate(panOffset);q.translate(width()/2.0,height()/2.0);q.scale(zoomFactor,zoomFactor);q.translate(-width()/2.0,-height()/2.0);
        q.setPen(QColor("#0f172a"));q.setFont(QFont("Segoe UI",10,QFont::DemiBold));q.drawText(14,22,"Beam cross-section");
        drawSection(q);
        q.setPen(QColor("#0f172a"));q.drawText(14,174,QString("Longitudinal view — %1 supports").arg(support=='f'?"Fixed":"Simply supported"));
        drawBeam(q);
        if(ready){int top=360;int band=qMax(65,(height()-top)/3);drawDiagram(q,top,band,"Bending moment (kNm)",m,QColor("#2563eb"));drawDiagram(q,top+band,band,"Shear force (kN)",s,QColor("#059669"));drawDiagram(q,top+2*band,band,"Torsion (kNm)",t,QColor("#dc2626"));}
    }
private:
    void arrow(QPainter&q,QPointF from,QPointF to,QColor color){q.setPen(QPen(color,1.6));q.setBrush(color);q.drawLine(from,to);QLineF line(to,from);double angle=std::atan2(line.dy(),line.dx());QPointF a=to+QPointF(std::cos(angle+0.48)*9,std::sin(angle+0.48)*9),b=to+QPointF(std::cos(angle-0.48)*9,std::sin(angle-0.48)*9);QPolygonF head;head<<to<<a<<b;q.drawPolygon(head);}
    // Scale the rectangular cross-section to fit while preserving its aspect ratio.
    void drawSection(QPainter&q){
        QRect area(20,34,width()-40,125);double d=depth>0?depth:100,w=beamWidth>0?beamWidth:100;double scale=qMin(100.0/d,210.0/w);int h=qMax(12,int(d*scale)),bw=qMax(18,int(w*scale));QRect beam((width()-bw)/2,45,bw,h);q.setPen(QPen(QColor("#164e63"),2));q.setBrush(QColor(186,230,253,180));q.drawRect(beam);
        q.setPen(QColor("#334155"));q.setFont(QFont("Segoe UI",9));q.drawText(beam.right()+10,beam.center().y()+4,QString("Depth: %1 mm").arg(depth,0,'g',6));q.drawText(beam.center().x()-42,beam.bottom()+16,QString("Width: %1 mm").arg(beamWidth,0,'g',6));
        if(depth<=0||beamWidth<=0){q.setPen(QColor("#64748b"));q.drawText(area,Qt::AlignCenter,"Enter depth and width to scale cross-section");}
    }
    void drawBeam(QPainter&q){
        int left=76,right=width()-38,span=qMax(1,right-left),y=255;QColor ink("#1e293b");q.setPen(QPen(ink,3));q.drawLine(left,y,right,y);
        q.setFont(QFont("Segoe UI",8));q.setPen(QColor("#334155"));
        // Fixed supports use hatched walls at both ends; simple supports use triangles.
        if(support=='f'){
            q.setPen(QPen(ink,3));q.drawLine(left,y-23,left,y+15);q.drawLine(right,y-23,right,y+15);
            for(int yy=y-20;yy<y+14;yy+=7){q.drawLine(left-9,yy+5,left,yy);q.drawLine(right,yy,right+9,yy+5);}
        }else{
            QPolygonF tri1;tri1<<QPointF(left,y)<<QPointF(left-12,y+18)<<QPointF(left+12,y+18);QPolygonF tri2;tri2<<QPointF(right,y)<<QPointF(right-12,y+18)<<QPointF(right+12,y+18);q.setBrush(QColor("#cbd5e1"));q.drawPolygon(tri1);q.drawPolygon(tri2);q.drawLine(left-16,y+19,left+16,y+19);q.drawLine(right-16,y+19,right+16,y+19);
        }
        auto xpos=[&](double pos){return left+(length>0?std::max(0.0,std::min(double(length),pos))/length:0.5)*span;};
        q.setPen(QColor("#475569"));q.drawLine(left,y+34,right,y+34);q.drawLine(left,y+29,left,y+39);q.drawLine(right,y+29,right,y+39);q.drawText(left,y+49,QString("0 mm"));q.drawText(right-50,y+49,QString("%1 mm").arg(length,0,'g',6));
        if(std::abs(wLoad)>1e-12){QColor c("#2563eb");int from=left,to=right;int n=9;for(int i=0;i<=n;i++){int xx=from+(to-from)*i/n;q.setPen(QPen(c,1));if(wLoad>0)arrow(q,QPointF(xx,y-50),QPointF(xx,y-29),c);else arrow(q,QPointF(xx,y-29),QPointF(xx,y-50),c);}q.setPen(c);q.drawText(left,y-57,QString("w = %1 kN/m").arg(wLoad,0,'g',5));}
        if(std::abs(pLoad)>1e-12){int xx=xpos(pLocation);QColor c("#b91c1c");q.setPen(QPen(c,2));int dir=pLoad>=0?1:-1;arrow(q,QPointF(xx,y-62),QPointF(xx,y-62+dir*48),c);q.setPen(c);q.drawText(xx+6,y-61,QString("P = %1 kN @ %2 mm").arg(pLoad,0,'g',5).arg(pLocation,0,'g',5));}
        if(std::abs(torque)>1e-12){int xx=xpos(tLocation);QRect circle(xx-13,y-13,26,26);q.setPen(QPen(QColor("#7c3aed"),2));q.setBrush(Qt::NoBrush);q.drawArc(circle,30*16,285*16);QPolygonF head;head<<QPointF(xx+11,y-9)<<QPointF(xx+17,y-11)<<QPointF(xx+14,y-3);q.setBrush(QColor("#7c3aed"));q.drawPolygon(head);q.setPen(QColor("#7c3aed"));q.drawText(xx+18,y+3,QString("T = %1 kNm @ %2 mm").arg(torque,0,'g',5).arg(tLocation,0,'g',5));}
    }
    // Draw an unfilled result trace and its horizontal position (zero) axis.
    void drawDiagram(QPainter&q,int top,int h,QString title,const QVector<double>&v,QColor c){
        QRect r(62,top+22,width()-82,h-32);q.setPen(QColor("#334155"));q.setFont(QFont("Segoe UI",8));q.drawText(12,top+14,title);q.setPen(QColor("#e2e8f0"));q.drawLine(r.left(),r.bottom(),r.right(),r.bottom());q.drawLine(r.left(),r.top(),r.left(),r.bottom());if(v.isEmpty())return;
        double lo=*std::min_element(v.begin(),v.end()),hi=*std::max_element(v.begin(),v.end());if(hi-lo<1e-9){lo-=1;hi+=1;}QPainterPath path;for(int i=0;i<v.size();++i){double px=r.left()+double(i)/(v.size()-1)*r.width(),py=r.top()+(v[i]-lo)/(hi-lo)*r.height();if(!i)path.moveTo(px,py);else path.lineTo(px,py);}q.setPen(QPen(c,1.5));q.setBrush(Qt::NoBrush);q.drawPath(path);double zeroRatio=(0.0-lo)/(hi-lo);int axisY=r.top()+qBound(0.0,zeroRatio,1.0)*r.height();q.setPen(QPen(QColor("#334155"),1));q.drawLine(r.left(),axisY,r.right(),axisY);q.drawLine(r.left(),axisY-3,r.left(),axisY+3);q.drawLine(r.right(),axisY-3,r.right(),axisY+3);q.setPen(QColor("#475569"));q.drawText(r.left(),r.bottom()+11,"0 mm");q.drawText(r.right()-45,r.bottom()+11,QString("%1 mm").arg(length,0,'g',4));q.setPen(QColor("#64748b"));q.drawText(8,r.top()+10,QString::number(lo,'g',3));q.drawText(8,r.bottom(),QString::number(hi,'g',3));
    }
};
/** Main form. Owns each input widget and connects edits to the live preview. */
class Window:public QWidget {
    QLineEdit *fields[9];
    QComboBox*support;
    Plot*plot;
    QPixmap background;
    QString labels[9]={"Depth (mm)","Width (mm)","Length (mm)","Point load P (kN)","P location (mm)","Distributed load w (kN/m)","Torsion T (kNm)","T location (mm)","Self weight (kN/m³)"};
    // Persistent default save path; Load From File can still choose any text file.
    QString inputPath() const { return QCoreApplication::applicationDirPath()+"/inputFile.txt"; }
public:
    /** Construct the input grid, action row, display, and signal connections. */
    Window(){
        setWindowTitle("Rectangular Beam Properties");resize(760,900);background.load(":/structural_engineer.jpg");auto*root=new QVBoxLayout(this);auto*grid=new QGridLayout;
        for(int i=0;i<9;i++){grid->addWidget(new QLabel(labels[i]),i/2,(i%2)*2);fields[i]=new QLineEdit;fields[i]->setPlaceholderText("Enter "+labels[i].toLower());if(i==0||i==1||i==2||i==4||i==7)fields[i]->setValidator(new QIntValidator(0,100000000,this));else fields[i]->setValidator(new QDoubleValidator(this));grid->addWidget(fields[i],i/2,(i%2)*2+1);}
        grid->addWidget(new QLabel("Support type"),5,0);support=new QComboBox;support->addItem("Simply supported",'s');support->addItem("Fixed",'f');grid->addWidget(support,5,1);root->addLayout(grid);
        auto*buttons=new QHBoxLayout;auto*loadButton=new QPushButton("Load From File");auto*calculateButton=new QPushButton("Calculate");auto*resetButton=new QPushButton("Reset");auto*panButton=new QPushButton(QString::fromUtf8("✋"));panButton->setCheckable(true);panButton->setToolTip("Pan display by dragging");auto*zoomInButton=new QPushButton("Zoom +");auto*zoomOutButton=new QPushButton("Zoom −");buttons->addWidget(loadButton);buttons->addWidget(calculateButton);buttons->addWidget(resetButton);buttons->addStretch();buttons->addWidget(panButton);buttons->addWidget(zoomOutButton);buttons->addWidget(zoomInButton);root->addLayout(buttons);
        plot=new Plot;root->addWidget(plot,1);
        // Calculate saves the validated inputs before drawing the section-result plots.
        connect(calculateButton,&QPushButton::clicked,this,[this](){calculate();});
        connect(resetButton,&QPushButton::clicked,this,[this](){plot->clearResults();for(auto*f:fields)f->clear();support->setCurrentIndex(0);fields[0]->setFocus();});
        connect(loadButton,&QPushButton::clicked,this,[this](){loadFromFile();});
        connect(panButton,&QPushButton::toggled,this,[this](bool enabled){plot->setPanEnabled(enabled);});
        connect(zoomInButton,&QPushButton::clicked,this,[this](){plot->setZoom(1.2);});
        connect(zoomOutButton,&QPushButton::clicked,this,[this](){plot->setZoom(1.0/1.2);});
        for(auto*f:fields)connect(f,&QLineEdit::textChanged,this,[this](){updateBeamView();});
        connect(support,static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),this,[this](int){updateBeamView();});
        updateBeamView();
    }
    void paintEvent(QPaintEvent*) override { QPainter painter(this); if(!background.isNull()) painter.drawPixmap(rect(),background); }
    // Called on every text edit and support selection change, so the beam preview is live.
    void updateBeamView(){if(plot->ready)plot->clearResults();plot->setBeam(fields[0]->text().toDouble(),fields[1]->text().toDouble(),fields[2]->text().toDouble(),fields[3]->text().toDouble(),fields[4]->text().toDouble(),fields[5]->text().toDouble(),fields[6]->text().toDouble(),fields[7]->text().toDouble(),support->currentData().toChar().toLatin1());}
    /** Validate all fields and copy them into the calculation model. */
    bool readBeam(Beam&b){
        for(auto*f:fields)if(f->text().trimmed().isEmpty()){QMessageBox::warning(this,"Missing input","Please enter a value in every input field.");return false;}
        b.depth=fields[0]->text().toInt();b.width=fields[1]->text().toInt();b.length=fields[2]->text().toInt();b.p_load=fields[3]->text().toDouble();b.p_location=fields[4]->text().toInt();b.w_load=fields[5]->text().toDouble();b.torsion=fields[6]->text().toDouble();b.t_location=fields[7]->text().toInt();b.selfWeight=fields[8]->text().toDouble();b.supportType=support->currentData().toChar().toLatin1();
        if(b.length<1||b.depth<1||b.width<1||b.p_location>b.length||b.t_location>b.length){QMessageBox::warning(this,"Invalid input","Depth, width, and length must be positive. Load locations must be within the beam length.");return false;}return true;
    }
    // Save in the legacy console format: ten values, one per line, beside the executable.
    bool saveInput(const Beam&b){
        QFile file(inputPath());if(!file.open(QIODevice::WriteOnly|QIODevice::Text)){QMessageBox::warning(this,"Could not save input","Could not write "+inputPath()+".\n"+file.errorString());return false;}
        QTextStream out(&file);out<<b.depth<<'\n'<<b.width<<'\n'<<b.length<<'\n'<<b.p_load<<'\n'<<b.p_location<<'\n'<<b.w_load<<'\n'<<b.torsion<<'\n'<<b.t_location<<'\n'<<b.supportType<<'\n'<<b.selfWeight<<'\n';return true;
    }
    /** Save validated inputs and sample the beam to build three result curves. */
    void calculate(){
        Beam b;if(!readBeam(b))return;if(!saveInput(b))return;
        plot->x.clear();plot->m.clear();plot->s.clear();plot->t.clear();int step=qMax(1,b.length/1000);
        for(int i=0;i<=b.length;i+=step){plot->x<<i;plot->m<<b.moment(i);plot->s<<b.shear(i);plot->t<<b.torque(i);}
        if(plot->x.last()!=b.length){plot->x<<b.length;plot->m<<b.moment(b.length);plot->s<<b.shear(b.length);plot->t<<b.torque(b.length);}plot->ready=true;plot->update();
    }
    // Load the legacy ten-line text format and update the form and preview without calculating.
    void loadFromFile(){
        QString path=QFileDialog::getOpenFileName(this,"Load beam input",QCoreApplication::applicationDirPath(),"Text files (*.txt);;All files (*)");if(path.isEmpty())return;
        QFile file(path);if(!file.open(QIODevice::ReadOnly|QIODevice::Text)){QMessageBox::warning(this,"Could not load input","Could not read the selected file.\n"+file.errorString());return;}
        QTextStream in(&file);QStringList values;while(!in.atEnd()){QString line=in.readLine().trimmed();if(!line.isEmpty())values<<line;}
        if(values.size()!=10){QMessageBox::warning(this,"Invalid input file","Expected 10 lines: depth, width, length, point load, point-load location, distributed load, torsion, torsion location, support (s or f), and self weight.");return;}
        bool ok[9];int ints[5];ints[0]=values[0].toInt(&ok[0]);ints[1]=values[1].toInt(&ok[1]);ints[2]=values[2].toInt(&ok[2]);double nums[4];nums[0]=values[3].toDouble(&ok[3]);ints[3]=values[4].toInt(&ok[4]);nums[1]=values[5].toDouble(&ok[5]);nums[2]=values[6].toDouble(&ok[6]);ints[4]=values[7].toInt(&ok[7]);nums[3]=values[9].toDouble(&ok[8]);
        QString sup=values[8].toLower();bool supportOk=(sup=="s"||sup=="f"||sup=="simple"||sup=="fixed");bool valid=true;for(bool v:ok)valid=valid&&v;
        if(!valid||!supportOk||ints[0]<1||ints[1]<1||ints[2]<1||ints[3]<0||ints[4]<0||ints[3]>ints[2]||ints[4]>ints[2]){QMessageBox::warning(this,"Invalid input file","The file contains invalid values or load locations outside the beam length.");return;}
        fields[0]->setText(QString::number(ints[0]));fields[1]->setText(QString::number(ints[1]));fields[2]->setText(QString::number(ints[2]));fields[3]->setText(QString::number(nums[0]));fields[4]->setText(QString::number(ints[3]));fields[5]->setText(QString::number(nums[1]));fields[6]->setText(QString::number(nums[2]));fields[7]->setText(QString::number(ints[4]));fields[8]->setText(QString::number(nums[3]));support->setCurrentIndex((sup=="f"||sup=="fixed")?1:0);plot->clearResults();
    }
};
int main(int argc,char**argv){QApplication app(argc,argv);Window w;w.show();return app.exec();}
















