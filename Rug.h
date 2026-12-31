#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace loom {
// Geometry lives in a continuous 384 by 608 design space. Every export is
// scan-converted directly onto its own knot grid, without image resampling.
struct Rug {
    enum Style { Medallion, Flowers, Tendrils, Herati, Garden, Stars, Tree, Styles };
    enum Dye { Field, Navy, Bone, Gold, Jade, Ice, Coral, Line, Sage, Rust,
               Wine, Honey, Denim, Leaf, Pink, Ivory, Count };
    static constexpr int seeds=12, depths=3, palettes=5;
    using Palette=std::array<unsigned,Count>;
    static constexpr Palette colours[palettes]={
        {0x962d30,0x162b42,0xedd3a2,0xcb8d48,0x266865,0x8db0af,0xd36546,0x201e2a,0x859064,0xb5442f,0x661e2b,0xe6b763,0x3f6380,0x39594c,0xe69d87,0xffebc3},
        {0xecd9b2,0x25394d,0xf5dfb6,0xc0864e,0x386766,0x91b3ad,0xd4785d,0x422934,0x8c9460,0xa63d30,0x782637,0xe4b55f,0x476485,0x455b3b,0xdb9d88,0xffefce},
        {0x15273b,0x6a222d,0xf2d9ad,0xbf8846,0x216463,0x70abab,0xe07551,0x101a2b,0x8c965c,0xc3452e,0x962e39,0xe5bb71,0x3c6177,0x305450,0xe7a587,0xffedc4},
        {0x285653,0x172b3b,0xe8cfa4,0xb28452,0x1e494a,0x84b1a2,0xc56e4b,0x171d1e,0x9c9b64,0xa54a3d,0x703032,0xe5bc74,0x496777,0x3d5539,0xe6a28d,0xfdeabe},
        {0x6e3435,0x382c3e,0xeed4b7,0xb98d60,0x4a6970,0x91aaab,0xcd7966,0x292131,0x93956e,0xb45341,0x5b2635,0xd8ac73,0x56647b,0x4e5e48,0xe4a59b,0xffe6c6}
    };
    static constexpr float weight[Count]={.94f,.03f,.17f,.74f,.25f,.37f,.98f,.02f,
                                          .65f,.8f,.86f,.69f,.18f,.31f,.79f,.24f};
    struct P{
        double x,y;
        P operator+(P b)const{return {x+b.x,y+b.y};}
        P operator-(P b)const{return {x-b.x,y-b.y};}
        P operator*(double k)const{return {x*k,y*k};}
    };
    static constexpr double pi=3.14159265358979323846;
    static P unit(double a){return {std::cos(a),std::sin(a)};}
    static P ortho(P p){return {-p.y,p.x};}
    static double norm(P p){return std::hypot(p.x,p.y);}
    static double angle(P p){return std::atan2(p.y,p.x);}
    static int index(int style,int seed,int depth){return (style*seeds+seed)*depths+depth-1;}
    const int style,seed,depth,colour,scale,width,height;
    const Palette& palette;
    std::vector<uint8_t> pixels;
    unsigned random;
    double dice(){
        random^=random<<13;random^=random>>17;random^=random<<5;
        return (random>>8)/16777216.;
    }
    void span(int y,int a,int b,int c){
        if(y<0||y>=height/2)return;
        a=std::max(0,a);b=std::min(width/2,b);
        if(b>a)std::fill(pixels.data()+y*width+a,pixels.data()+y*width+b,uint8_t(c));
    }
    void dot(P p,double radius,int c){
        double x=p.x*scale-.5,y=p.y*scale-.5,r=radius*scale;
        for(int j=int(std::ceil(y-r));j<=y+r;j++){
            double dx=std::sqrt(std::max(0.,r*r-(j-y)*(j-y)));
            span(j,int(std::ceil(x-dx)),int(std::floor(x+dx))+1,c);
        }
    }
    // Scanline fill for a tapered, curved leaf. The two sides can bow independently.
    void blade(P p,P v,double breadth,double bend,int c,double serration=0){
        P n=ortho(v)*(1/std::max(.0001,norm(v)));
        constexpr int N=24;
        for(int j=0;j<N;j++){
            double t1=j/double(N),t2=(j+1)/double(N);
            auto end=[&](double t,int sign){
                double w=std::sin(pi*t);
                return p+v*t+n*(w*bend+sign*breadth*w*(1+serration*std::cos(10*pi*t)));
            };
            P q[]={end(t1,1),end(t2,1),end(t2,-1),end(t1,-1)};
            double lo=1e6,hi=-1e6;
            for(auto& a:q){a=a*scale;lo=std::min(lo,a.y);hi=std::max(hi,a.y);}
            for(int y=int(std::ceil(lo-.5));y+.5<hi;y++){
                double left=1e6,right=-1e6;
                for(int k=0;k<4;k++){
                    P a=q[k],b=q[(k+1)%4];
                    if((a.y>y+.5)==(b.y>y+.5))continue;
                    double x=a.x+(y+.5-a.y)*(b.x-a.x)/(b.y-a.y);
                    left=std::min(left,x);right=std::max(right,x);
                }
                span(y,int(std::ceil(left-.5)),int(std::ceil(right-.5)),c);
            }
        }
    }
    void stroke(P a,P b,double r,int c){
        int steps=1+int(norm(b-a)*1.6/std::max(.25,r));
        for(int i=0;i<=steps;i++)dot(a+(b-a)*(double(i)/steps),r,c);
    }
    void leaf(P p,double a,double r,double bend,int c){
        P v=unit(a)*r;
        blade(p,v,.24*r,bend,Line,.14);
        blade(p+v*.035,v*.92,.18*r,bend,c,.16);
        if(r>4)blade(p,v*.89,.038*r,bend,Bone);
    }
    void bud(P p,double r,int c){
        dot(p,r,Line);dot(p,r*.78,c);
        if(r>1.3){dot(p,r*.48,Wine);dot(p,r*.23,Honey);}
    }
    void rosette(P p,double r,int c,int petals=8,double spin=0){
        if(r<2.1){bud(p,r,c);return;}
        for(int i=0;i<petals;i++){
            P v=unit(spin+i*2*pi/petals);
            P tip=p+v*(.69*r);
            dot(tip,.325*r,Line);dot(tip,.325*r-.33,c);
            if(r>4.5){
                blade(p+v*(.21*r),v*(.66*r),r*.13,0,c==Coral?Wine:Gold);
                dot(p+v*(.865*r),.36,Ivory);
            }
        }
        dot(p,.55*r,Line);dot(p,.49*r,Gold);
        if(r>7)for(int i=0;i<8;i++)dot(p+unit(i*pi/4)*(.38*r),r*.087,Ivory);
        bud(p,.31*r,c==Ice?Wine:Navy);
    }
    void palmette(P p,double a,double r,int c){
        P u=unit(a),v=ortho(u);
        for(int side:{-1,1}){
            for(int i=3;i>=0;i--){
                P base=p-u*(.56*r);
                P d=u*((1.68-i*.36)*r)+v*(side*(.14+i*.28)*r);
                double bow=side*r*(.1+.055*i);
                blade(base,d,.285*r,bow,Line);
                blade(base+d*.04,d*.9,.239*r,bow,i%2?c:Bone);
                blade(base+d*.12,d*.69,.144*r,bow,i%2?Gold:Rust);
                blade(base+d*.18,d*.47,.065*r,bow,i%2?Wine:Honey);
            }
            leaf(p-u*(.62*r),a+side*2.08,.72*r,.13*r*side,Sage);
        }
        rosette(p-u*(.18*r),r*.48,c==Ice?Coral:Ice,8,a);
    }
    // Recursive spiral tree. Children grow from the tangent of their parent,
    // tapering in both length and stroke width with each generation.
    void sprig(P start,double heading,double len,int turn,int level,int dye){
        if(len<2.5)return;
        double curl=turn*(4.32+.41*std::sin(start.x*.34+start.y*.72+seed)),r=len*.56;
        P mid=start+unit(heading+turn*pi/2)*r;
        auto at=[=](double t){
            return mid+unit(heading-turn*pi/2+curl*t)*(r*(1-.82*t));
        };
        double pen=std::clamp(len*.019,.24,.64);
        int steps=12+int(len*scale*1.1);
        for(int pass=0;pass<2;pass++)for(int j=0;j<=steps;j++){
            double t=double(j)/steps;
            dot(at(t),(pass?pen:pen+.27)*(1-.42*t),pass?dye:Line);
        }
        for(int i=0;i<3;i++){
            double t=.15+.22*i, a=angle(at(t+.01)-at(t));
            P p=at(t);
            if(level>1&&i!=1){
                sprig(p,a-turn*.73,len*(i?.33:.47),-turn,level-1,i?Ice:Gold);
            }else{
                leaf(p,a-turn*.85,len*(i?.24:.37),-turn*len*.06,i==1?Ice:Sage);
                if(len>12)bud(at(t+.08),len*.053,Coral);
            }
        }
        rosette(at(1),std::max(.67,len*.099),level%2?Bone:Coral,6);
    }
    void garland(P a,P b,double bend,int branches){
        P d=b-a,n=ortho(d)*(1/norm(d));
        auto curve=[=](double t){return a+d*t+n*(std::sin(pi*t)*bend);};
        for(int pass=0;pass<2;pass++)for(int i=0;i<=100;i++)
            dot(curve(i*.01),pass?.44:.81,pass?Gold:Line);
        for(int i=0;i<2;i++){
            double t=i?.67:.32,alpha=angle(curve(t+.01)-curve(t));
            int sign=i?1:-1;
            if(branches)sprig(curve(t),alpha+.52*sign,(.32+.08*dice())*norm(d),sign,branches,Gold);
            leaf(curve(t),alpha-.94*sign,9+dice()*4,-sign*2.3,i?Jade:Sage);
        }
    }
    // A dichotomous shoot is independent of the spiral: new tips are scaled
    // copies with alternating curvature. Recursion stops above knot size.
    void fern(P start,double a,double r,int level,int side){
        if(level==0||r<1.6){
            bud(start,.68,Coral);
            return;
        }
        P u=unit(a);
        P end=start+u*r;
        blade(start-u*.35,u*(r+.7),r*.095+.19,r*.12*side,Line);
        blade(start,u*r,r*.062+.095,r*.12*side,Ice);
        leaf(start+u*(r*.44),a-.84*side,r*.65,r*.11*side,level%2?Gold:Sage);
        fern(end,a+side*.69,r*.68,level-1,-side);
        fern(end,a-side*.5,r*.61,level-1,side);
    }
    void field(){
        const double pitch=style==Tendrils?72:48;
        double vPitch=style==Tendrils?64:50;
        int n=style==Tendrils?3:4,m=style==Tendrils?4:6;
        P points[8][7]{};
        for(int j=0;j<=m+1;j++)for(int i=0;i<=n+1;i++){
            double shift=(j%2)*.5;
            points[j][i]={192-(i-shift)*pitch+(i==shift?0:6*(dice()-.5)),
                           304-j*vPitch+(j?6*(dice()-.5):0)};
        }
        for(int j=0;j<=m;j++)for(int i=0;i<=n;i++){
            P p=points[j][i];
            double d=(j%2?1:-1)*(6+dice()*5);
            garland(p,points[j+1][i],d,depth);
            if(i>0||j%2==0)garland(p,points[j+1][i+(j%2?-1:1)],-d,depth);
        }
        for(int j=0;j<=m;j++)for(int i=0;i<=n;i++){
            P p=points[j][i];
            int tint=(j+i+seed)%3;
            int c=tint==0?Coral:tint==1?Ice:Bone;
            if(j%2==0){
                P q=p+P{pitch*.5,0};
                for(int sign:{-1,1}){
                    double a=sign*pi/2;
                    if(style==Tendrils){
                        fern(q,a,12,depth+3,1);
                        fern(q,a,12,depth+3,-1);
                    }else{
                        leaf(q,a+.50,14,2.4,Jade);leaf(q,a-.50,14,-2.4,Sage);
                        if(depth>1)sprig(q+unit(a)*8,a+.45,13,1,depth-1,Ice);
                    }
                }
                rosette(q,style==Tendrils?6:4,Coral,8);
            }
            if(style==Tendrils){
                sprig(p,1.3+.36*seed,pitch*.68,1,depth+1,Ice);
                rosette(p,8.5,c);
                if(j==0&&i>0){
                    sprig(p+P{4,-2},-.38,39,-1,depth+1,Bone);
                    rosette(p+P{36,0},7,Ice,10);
                }
            }else if(j==0){
                rosette(p,11+dice()*2,c,12);
            }else if(j%2==0){
                palmette(p,(i%2?1:-1)*pi/2,11+3*dice(),c);
            }else rosette(p,7+3*dice(),c,8,pi/8);
        }
    }
    // Scalloped twelve-point centre, its two pendants, and a separate
    // inward-curving floral spandrel. No polygonal corner inserts.
    void centrepiece(){
        P centre{192,304};
        double rx=80+seed%4*2,ry=110+(seed/4)*4;
        for(int i=0;i<2;i++){
            P p{192.,133.+i*28};
            sprig(p,pi*.96,26,-1,depth,Gold);
        }
        stroke({192,104},{192,212},1.95,Line);
        stroke({192,104},{192,212},1.16,Gold);
        palmette({192,109},-pi/2,11,Bone);
        palmette({192,142},-pi/2,21,Ice);
        rosette({192,171},6.5,Bone);
        // Keep a narrow double outline with a small scallop between each pair of cusps.
        for(int j=height/2-145*scale;j<height/2;j++)for(int i=width/2-96*scale;i<width/2;i++){
            double x=(192-(i+.5)/scale)/rx,y=(304-(j+.5)/scale)/ry;
            double a=std::atan2(y,x),ca=std::cos(12*a);
            double d=std::hypot(x,y)/(1+.061*ca+.025*std::cos(24*a)+.014*std::cos(48*a));
            if(d>1)continue;
            int c=d>.99?Line:d>.976?Bone:d>.963?Gold:d>.95?Line:d>.834?Navy:
                  d>.823?Honey:d>.811?Line:d>.786?Ice:d>.77?Line:d>.56?Jade:
                  d>.55?Gold:d>.53?Bone:d>.51?Line:d>.35?Wine:d>.325?Gold:d>.31?Line:Navy;
            pixels[j*width+i]=uint8_t(c);
        }
        for(int i=0;i<=12;i++){
            double a=i*pi/24;
            P v{-rx*std::cos(a),-ry*std::sin(a)};
            double outline=1+.061*std::cos(12*a)+.025*std::cos(24*a)+.014*std::cos(48*a);
            P p=centre+v*(.891*outline);
            if(i%2==0){
                rosette(p,i%4==0?4.7:3.8,i%4?Coral:Bone,8);
                palmette(centre+v*(outline*.664),angle(v),7.3,i%4?Ice:Coral);
                leaf(centre+v*.345,angle(v),norm(v)*.148,.3,Bone);
            }else{
                bud(p,1.96,Ice);
                leaf(centre+v*.559,angle(v),norm(v)*.141,i%4==1?1.5:-1.5,Gold);
                rosette(centre+v*.41,3,Ice,6);
                if(depth>=2)leaf(centre+v*.718,angle(v),norm(v)*.085,0,Bone);
            }
            leaf(centre+v*.092,angle(v),norm(v)*.195,.35,i%2?Rust:Gold);
        }
        rosette(centre,13,Bone,12,pi/12);
        // The contour follows the two rails and dips towards the corner.
        for(int j=48*scale;j<177*scale;j++)for(int i=48*scale;i<154*scale;i++){
            double x=((i+.5)/scale-48)/94,y=((j+.5)/scale-48)/116;
            double a=std::atan2(y,x);
            double d=(std::pow(x,.82)+std::pow(y,.82))/
                (1+.036*std::cos(12*a)+.019*std::cos(24*a)+.009*std::cos(48*a));
            if(d>1)continue;
            int c=d>.989?Line:d>.97?Bone:d>.956?Gold:d>.939?Line:d>.865?Jade:
                  d>.851?Gold:d>.839?Line:Navy;
            pixels[j*width+i]=uint8_t(c);
        }
        for(int i=0;i<=16;i++){
            double a=i*pi/32;
            P v{std::cos(a),std::sin(a)};
            double r=std::pow(.902*(1+.036*std::cos(12*a)+.019*std::cos(24*a)+.009*std::cos(48*a))/
                               (std::pow(v.x,.82)+std::pow(v.y,.82)),1/.82);
            P p{48+94*r*v.x,48+116*r*v.y};
            if(i%3==0)rosette(p,2.45,Bone,6);
            else bud(p,1.33,Gold);
        }
        sprig({72,70},3.12,38,-1,depth,Gold);
        sprig({69,68},-1.42,33,1,depth,Gold);
        leaf({54,111},1.62,17,-2,Sage);
        leaf({94,54},-.1,17,1.8,Ice);
        sprig({55,126},-1.6,16,1,depth,Ice);
        sprig({109,56},-3.1,14,-1,depth,Ice);
        palmette({68,69},.84,16,Coral);
        rosette({54,56},6.2,Bone);
    }
    void diamonds(bool angular){
        double dx=48,dy=51.2;
        for(int j=0;j<=5;j++)for(int i=0;i<=3;i++){
            P p{192-i*dx,304-j*dy};
            if((i+j)%2)continue;
            for(int k=0;k<4;k++){
                P u=unit(k*pi*.5),v=ortho(u);
                P a=p+u*(k%2?dy:dx),b=p+v*(k%2?dx:dy);
                stroke(a,b,1.9,Line);stroke(a,b,1.06,Gold);stroke(a,b,.44,Navy);
                if(angular){
                    if(depth>1)sprig(p+u*24+v*5,angle(v),10+5*dice(),-1,depth,Gold);
                    if(depth>2)leaf(p+u*23-v*5,angle(v)+pi,10,-3,Sage);
                    P base=p+u*10;
                    for(int s:{1,-1}){
                        P q=base+v*(s*12);
                        stroke(base,q,2.4,Line);stroke(base,q,1.4,Ice);
                        stroke(q,q+u*10,1.6,Ice);
                        bud(q+u*11,3,Bone);
                    }
                    blade(p,u*43,5.8,0,Line);
                    blade(p,u*39,4.6,0,k%2?Coral:Ice);
                    blade(p,u*30,2.3,0,Bone);
                }else{
                    P start=p+u*7+v*21;
                    leaf(start,angle(u-v),27,-5.7,dice()>.5?Ice:Sage);
                    sprig(p+u*29,angle(v),12+5*dice(),-1,depth,Gold);
                }
                rosette((a+b)*.5,angular?4:6,k%2?Ice:Coral,8);
            }
            if(!angular){
                for(int k=0;k<4;k++){
                    P u=unit(k*pi/2);
                    sprig(p+u*8,angle(u)+.14,15,1,depth,Ice);
                }
            }
            if(angular){
                for(int l=0;l<8;l++)leaf(p,l*pi/4,15+2*dice(),0,l%2?Gold:Rust);
                rosette(p,5,Bone);
            }else rosette(p,10+dice()*3,Bone,10);
            rosette(p+P{dx,0},7.3,Ice);
        }
    }
    void garden(){
        for(int i=0;i<2;i++)for(int j=0;j<3;j++){
            P p{84.+i*72,48+(j+.5)*256/3};
            for(int y=0;y<height/2;y++){
                double dy=std::abs((y+.5)/scale-p.y);
                if(dy>=256./6)continue;
                for(int x=i*72*scale+48*scale;x<(i*72+120)*scale;x++){
                    double dx=std::abs((x+.5)/scale-p.x);
                    double d=std::min({36-dx,256./6-dy,(70-dx-dy)*.707});
                    int c=d<.7?Line:d<1.6?Gold:d<2.6?Navy:d<3.6?Bone:d<4.2?Line:
                          (i+j)%2?Navy:Field;
                    pixels[y*width+x]=uint8_t(c);
                }
            }
            for(int s:{-1,1}){
                sprig(p+P{0,26},s==1?-.7:pi+.7,25,s*-1,depth,Gold);
                sprig(p+P{0,-26},s==1?.7:pi-.7,25,s,depth,Gold);
                for(int k=-1;k<=1;k++)rosette(p+P{s*24.,k*23.},4.4,k?Ice:Coral,6);
            }
            if(depth>1)for(int side:{-1,1}){
                for(int u:{-1,1})sprig(p+P{double(side*25),double(u*19)},u*pi/2,9+4*dice(),side*u,depth,Ice);
            }
            if((i+j+seed)%2){
                for(int s:{1,-1})palmette(p+P{0,s*13.},s*pi/2,14.6,Bone);
                rosette(p,8.5,Coral);
            }else{
                blade(p+P{0,31},{0,-62},15,0,Gold,.055);
                blade(p+P{0,28},{0,-56},13,0,Jade,.055);
                for(int k=-3;k<=3;k++)for(int s:{-1,1})
                    leaf(p+P{0,k*5.5+3},-pi/2+s*.95,12-.47*k*k,-s*1.6,k%2?Ice:Sage);
                rosette(p,4.1,Bone);
            }
        }
    }
    // Paired boughs and a smaller continuation of the parent stem.
    void bough(P p,double a,double r,int level,int hand){
        if(level<=0||r<3){
            rosette(p,1.1+r*.22,dice()<.5?Coral:Bone,6);
            return;
        }
        P u=unit(a);
        double bend=hand*r*(.076+.067*dice());
        P tip=p+u*r;
        for(int pass=0;pass<2;pass++){
            int steps=int(r*scale)+3;
            for(int j=0;j<=steps;j++){
                double t=double(j)/steps;
                dot(p+u*(t*r)+ortho(u)*(bend*std::sin(pi*t)),
                    (pass?.22:.53)+r*.039*(1-.46*t),pass?Gold:Line);
            }
        }
        for(int s:{-1,1}){
            double t=s*hand>0?.49:.72;
            P base=p+u*(t*r)+ortho(u)*(bend*std::sin(pi*t));
            leaf(base,a+s*.63,r*.48,-s*r*.064,level%2?Jade:Sage);
            bough(base,a+s*(.89+.31*dice()),r*.56,level-1,s);
        }
        bough(tip,a-hand*(.13+.22*dice()),r*.69,level-1,-hand);
        if(r>26)palmette(tip,a,r*.155,hand==1?Coral:Ice);
        else rosette(tip,r*.17+.9,level%2?Ice:Coral,6);
    }
    void tree(){
        stroke({192,304},{192,85},1.7,Line);
        stroke({192,304},{192,85},.9,Gold);
        palmette({192,82},-pi/2,17,Bone);
        bough({192,304},-pi/2,80,depth+4,-1);
        bough({192,304},-pi+.08,49,depth+3,1);
        bough({46,46},.94,42,depth+2,-1);
        bough({46,180},.09,26,depth+2,-1);
        rosette({192,304},18,Bone,12);
        rosette({192,304},9,Coral,8);
    }
    void border(){
        for(int y=0;y<height/2;y++)for(int x=0;x<width/2;x++){
            double d=(std::min(x,y)+.5)/scale;
            if(d>=48)continue;
            double l=std::min(d,48-d);
            int c=l<1?Line:l<2.35?Rust:l<3?Gold:l<3.65?Line:l<8?Jade:l<8.7?Line:
                  l<9.5?Bone:l<10.4?Gold:l<11.1?Line:Navy;
            if(l>=3.65&&l<8){
                double k=(std::max(x,y)+.5)/scale;
                if(std::abs(l-5.8-1.16*std::sin(k*.93))<.38)c=Bone;
                if(std::hypot(std::remainder(k,6.76),l-5.8)<1.07)c=Coral;
            }
            pixels[y*width+x]=uint8_t(c);
        }
        for(int s=0;s<2;s++){
            auto pos=[s](double t,double d){return s?P{d,t}:P{t,d};};
            double pitch=28;
            for(int i=0;i<(s?10:6);i++){
                double u=24+i*pitch;
                int dir=i%2?1:-1;
                for(int k=0;k<=120;k++){
                    double t=k/120.;
                    dot(pos(u+pitch*t,24+dir*6.6*std::sin(t*pi)),.68,Gold);
                }
                for(int side:{-1,1}){
                    P a=pos(u+14,24+dir*6.6),b=pos(u+14+side*7.9,24-dir*2.7);
                    leaf(a,angle(b-a),norm(b-a),side*dir*(s?1:-1)*1.8,side==1?Sage:Ice);
                }
                rosette(pos(u+14,24-dir*2.3),3.7,Gold,6);
                bud(pos(u+14,24-dir*9),1.5,Bone);
            }
            for(int i=1;i<=(s?10:6);i++){
                P p=pos(24+i*pitch,24);
                if(i%2)palmette(p,s?0:pi/2,9.3,Coral);
                else rosette(p,8.9,Ice,10);
            }
        }
        rosette({24,24},11.6,Bone,12);
    }
    // The sound follows pigment roles. Switching only the colourway
    // therefore keeps timing and timbre identical.
    std::array<uint8_t,512> audio()const{
        std::array<double,512> sum{};
        for(int y=0;y<height;y++)for(int x=0;x<width;x++)
            sum[(y/(19*scale))*16+x/(24*scale)]+=weight[pixels[y*width+x]];
        std::array<uint8_t,512> result{};
        for(int i=0;i<512;i++){
            double average=sum[i]/(19*24*scale*scale);
            result[i]=uint8_t(std::lround(255*std::clamp(.5+1.5*(average-.58),0.,1.)));
        }
        return result;
    }
    Rug(int which,int number,int layers,int tint,int resolution=4)
       :style(std::clamp(which,0,int(Styles)-1)),seed(std::clamp(number,0,seeds-1)),
        depth(std::clamp(layers,1,depths)),colour(std::clamp(tint,0,palettes-1)),
        scale(std::clamp(resolution,1,8)),width(384*scale),height(608*scale),
        palette(colours[colour]),pixels(width*height,Field),random(0x9e3779b9u*(seed+1)){
        if(style==Tree)tree();
        else if(style==Garden)garden();
        else if(style==Herati||style==Stars)diamonds(style==Stars);
        else {field();if(style==Medallion)centrepiece();}
        border();
        for(int y=0;y<height/2;y++){
            auto line=pixels.begin()+y*width;
            std::reverse_copy(line,line+width/2,line+width/2);
            std::copy_n(line,width,pixels.begin()+(height-1-y)*width);
        }
    }
};
}
