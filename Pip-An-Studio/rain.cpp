#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
const float pi=M_PI,tau=pi*2;
float sat(float a){return max(0.f,min(1.f,a));}
float sm(float a,float b,float x){float y=sat((x-a)/(b-a));return y*y*(3-2*y);}
struct V{
 float x,y,z; V(float a=0,float b=0,float c=0):x(a),y(b),z(c){}
 V operator+(V b)const{return V(x+b.x,y+b.y,z+b.z);}
 V operator-(V b)const{return V(x-b.x,y-b.y,z-b.z);}
 V operator*(float b)const{return V(x*b,y*b,z*b);}
 V operator*(V b)const{return V(x*b.x,y*b.y,z*b.z);}
 V operator-()const{return V(-x,-y,-z);}
 float dot(V b)const{return x*b.x+y*b.y+z*b.z;}
 V cross(V b)const{return V(y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x);}
 float len()const{return sqrtf(dot(*this));}
 V unit()const{return *this*(1/max(.00001f,len()));}
};
V mix(V a,V b,float p){return a+(b-a)*p;}
V col(int h){return V((h>>16)&255,(h>>8)&255,h&255);}
V X(1,0,0),Y(0,1,0),Z(0,0,1);
struct M{
 V p,x,y,z;
 M(V a={},V b=X,V c=Y,V d=Z):p(a),x(b),y(c),z(d){}
 V vec(V u)const{return x*u.x+y*u.y+z*u.z;}
 V operator()(V v)const{return p+vec(v);}
 M operator*(const M& b)const{return M((*this)(b.p),vec(b.x),vec(b.y),vec(b.z));}
};
M at(float x,float y,float z){return M(V(x,y,z));}
M rz(float a){return M({},V(cosf(a),sinf(a),0),V(-sinf(a),cosf(a),0),Z);}
M ry(float a){return M({},V(cosf(a),0,-sinf(a)),Y,V(sinf(a),0,cosf(a)));}
M rx(float a){return M({},X,V(0,cosf(a),sinf(a)),V(0,-sinf(a),cosf(a)));}
struct Box{M m;V d,c;int flag,mat;};
V sun=V(-.56,.57,.79).unit();
const int SH=2048;
struct Cam{
 V p,l,r,u;float f;int w,h;
 void set(V eye,V look,float lens,int width,int height){p=eye;l=(look-p).unit();r=l.cross(Z).unit();u=r.cross(l);f=width*lens;w=width;h=height;}
 V pr(V pos)const{V q=pos-p;return V(q.dot(r),-q.dot(u),q.dot(l));}
 V proj(V q)const{float z=1/q.z;return V(w*.5f+q.x*f*z,h*.5f+q.y*f*z,z);}
 V ray(int x,int y)const{return l+r*((x+.5f-w*.5f)/f)+u*((h*.5f-y-.5f)/f);}
};
struct Pixel{float d=0;int face=-1;};
struct Face{V n,c;int flag,mat;V center,U,Vv;float du,dv;};
inline float tile(float x, float y){
 uint32_t h=(uint32_t)(int)floorf(x)*0x9e3779b1u ^ (uint32_t)(int)floorf(y)*0x85ebca77u;
 h^=h>>16; h*=0x7feb352du; h^=h>>15;
 return float(h&1023)/511.5f-1;
}

struct Props{
 vector<Box> boxes;
 vector<Face> faces;
 vector<Pixel> pix,ref,sh;
 vector<V> row,blur,out;
 Cam cam,rc,sc;
 int W,H;float t,focus,ap;V target;
 mt19937 gen{916};
 float rd(float a=0,float b=1){return a+(b-a)*(gen()/4294967296.f);}
 int pick(initializer_list<int>a){return *(a.begin()+gen()%a.size());}
 int mat=0;
 void box(M m,V p,V d,int c,int flag=0,float k=1){boxes.push_back({m*M(p),d*.5,col(c)*k,flag,mat});}
 void beam(M b,V p,V q,float w,float h,int c){V a=(q-p).unit(),n=(abs(a.z)>.96?X:Z).cross(a).unit();box(b*M((p+q)*.5,a,n,a.cross(n)),{},V((q-p).len()+.006,w,h),c);}
 void view(V c,V l,float f,float aperture=1,float dist=0){target=l;focus=dist?dist:(c-l).len();ap=aperture;cam.set(c,l,f,W,H);rc.set(c,l,f,W/3,H/3);sc.set(l+sun*36,l,1,SH,SH);}
 void tri(V a,V b,V c,Pixel *buf,int w,int h,int id){
 int x0=max(0,int(ceilf(min({a.x,b.x,c.x})-.5))),x1=min(w-1,int(floorf(max({a.x,b.x,c.x})-.5)));
 int y0=max(0,int(ceilf(min({a.y,b.y,c.y})-.5))),y1=min(h-1,int(floorf(max({a.y,b.y,c.y})-.5)));
 if(x0>x1||y0>y1)return;
 V e=b-a,g=c-a;float k=e.x*g.y-e.y*g.x;if(fabsf(k)<1e-7)return;
 float u=g.y/k,v=-g.x/k,r=-e.y/k,s=e.x/k;
 for(int j=y0;j<=y1;j++){
 float b0=(x0+.5f-a.x)*u+(j+.5f-a.y)*v,c0=(x0+.5f-a.x)*r+(j+.5f-a.y)*s;
 Pixel* p=buf+j*w+x0;
 for(int i=0;i<=x1-x0;i++){
 float l=b0+i*u,m=c0+i*r;
 if(l>=-.00003f&&m>=-.00003f&&l+m<=1.00003f){
 float d=a.z+e.z*l+g.z*m;
 if(d>p[i].d)p[i]={d,id};
 }
 }
 }
 }
 void draw(int pass){
 Cam& a=pass==0?cam:pass==1?rc:sc;Pixel *buf=pass==0?pix.data():pass==1?ref.data():sh.data();
 for(const Box& b:boxes){
 V p=b.m.p,d=b.d;float rad=d.x+d.y+d.z;
 if(pass==1&&(p.z+rad<0||b.flag==3))continue;
 if(pass==2&&(b.flag>0)) continue;
 V cv=a.pr(pass==1?V(p.x,p.y,-p.z):p);
 if(pass<2&&(cv.z+rad<.02||abs(cv.x)>a.w*.5f/a.f*(cv.z+rad)+rad||abs(cv.y)>a.h*.5f/a.f*(cv.z+rad)+rad))continue;
 if(pass==2&&(abs(cv.x)>7+rad||abs(cv.y)>7+rad))continue;
 V eye=pass==2?sun:(pass==1?V(a.p.x,a.p.y,-a.p.z):a.p)-p;
 V axes[3]={b.m.x,b.m.y,b.m.z},size[3]={b.m.x*d.x,b.m.y*d.y,b.m.z*d.z};
 for(int i=0;i<3;i++){
 float dp=eye.dot(axes[i]);if(pass!=2&&fabs(dp)<(&d.x)[i])continue;
 float dir=dp<0?-1:1;V norm=axes[i]*dir;
 V mid=p+size[i]*dir,u=size[(i+1)%3],v=size[(i+2)%3];
 V quad[4]={mid-u-v,mid+u-v,mid+u+v,mid-u+v},q[8];int m=0;
 for(V& pt:quad){if(pass==1)pt.z=-pt.z;pt=a.pr(pt);}
 for(int j=0;j<4;j++){
 V A=quad[j],B=quad[(j+1)%4];
 if(pass==2){q[m++]=V(SH*.5+A.x*(SH/14.f),SH*.5+A.y*(SH/14.f),60-A.z);continue;}
 if(A.z>=.025)q[m++]=a.proj(A);
 if((A.z>=.025)!=(B.z>=.025))q[m++]=a.proj(mix(A,B,(.025f-A.z)/(B.z-A.z)));
 }
 if(m<3)continue;
 int id=faces.size();if(pass!=2)faces.push_back({norm,b.c,b.flag,b.mat,mid,axes[(i+1)%3],axes[(i+2)%3],(&d.x)[(i+1)%3],(&d.x)[(i+2)%3]});
 for(int j=2;j<m;j++)tri(q[0],q[j-1],q[j],buf,a.w,a.h,id);
 }
 }
 }
 float shadow(V p,float cosA=1.f){
 V f=sc.pr(p);float x=SH*.5f+f.x*(SH/14.f),y=SH*.5f+f.y*(SH/14.f);
 int i=int(x),j=int(y);if(i<2||i>=SH-2||j<2||j>=SH-2)return 1;
 float d=60-f.z+.0158f/max(.13f,cosA);const Pixel* s=&sh[j*SH+i];float v=0;
 for(int k=-1;k<=1;k++)for(int l=-1;l<=1;l++)v+=s[k*SH+l].d<=d;
 return .111111f*v;
 }
 V sky(V r){
 float glow=sat((r.dot(sun)-.5f)*2);
 V skycolor=mix({255,211,161},{49,163,230},sm(-.06,.44,r.z))+V(145,116,65)*(glow*glow*glow*glow);
 if(r.z>.055 && r.z<.55){
 float v=1/r.z;
 float u=(cam.p.x*.023f+r.x*v-.007f*t),w=(cam.p.y*.023f+r.y*v);
 float cloud= .71f*tile(u*.72f,w*1.3f)+.28f*tile(u*2.88f,w*5.2f)+.16f*tile(u*5.76f,w*10.4f);
 skycolor=mix(skycolor,{254,242,224},sm(.43f,.84f,cloud)*.62f*sm(.055f,.19f,r.z)*sm(.55f,.36f,r.z));
 }
 return t<36?mix(V(112,149,180),V(41,70,116),sat(r.z*2)):skycolor;
 }
 V lit(const Face &f,V p,V r,float z,float ao=1){
 float a=f.n.dot(sun);float b=a>0?a*shadow(p,a):0;
 float top=f.n.z,side=f.n.x;
 V amb=V(.826,.851,.953)+V(.111,.121,.126)*top+V(.063,.05,.035)*side;
 V c=f.c*(amb*ao+V(.53,.397,.225)*b);
 if(f.flag==1){
 float elev=sat(.5f+(p.z-f.center.z)/(.01f+2*(f.du*fabsf(f.U.z)+f.dv*fabsf(f.Vv.z))));
 c=f.c*V(1.19f,1.17f+(1-elev)*.14f,1.24f+(1-elev)*.48f);
 }
 if(f.flag==2)c=f.c;
 if(f.flag==7)return f.c;
 if(f.flag==0){
 float fres=1-sat(fabsf(f.n.dot(r)));
 float edge=fres*fres*fres;
 V d=p-f.center;
 float u=d.dot(f.U),v=d.dot(f.Vv);
 float du=f.du-fabsf(u),dv=f.dv-fabsf(v);
 float fw=z/cam.f;
 float bev=min(f.mat==0?.008f:.004f,.23f*min(f.du,f.dv));
 float el=1-sm(bev*.16f,bev+fw*.7f,min(du,dv));
 V en=(du<dv?f.U*(u>0?1:-1):f.Vv*(v>0?1:-1));
 float light=en.dot(V(-.57,-.43,.87));
 float amount=el*sat(bev/fw);
 float gx=(u+f.du),gy=(v+f.dv);
 float amp=0;
 if(f.mat==0){
  float rep= (f.c.y>f.c.x*1.05)?11:18;
  amp=.053f*tile(gx*rep,gy*rep)+.027f*tile(gx*rep*.5,gy*rep*.5);
 }else if(f.mat==1){
  amp=.065f*tile(gx*62,gy*7)+.026f*tile(gx*84,gy*20);
 }else if(f.mat==2){
  amp=.019f*tile(gx*69,gy*69)+.013f*tile(gx*32,gy*32);
 }else if(f.mat==3){
  amp=.072f*tile(gx*58,gy*23);
 }else if(f.mat==4){
  amp=.028f*tile(gx*55,gy*55)+.019f*tile(gx*27,gy*27);
 }else if(f.mat==5){
  amp=.081f*tile(gx*7.8,gy*7.8)+.042f*tile(gx*17,gy*17);
 }
 float up=sat(.5f+.5f*(u*f.U.z/(f.du+.00001f)+v*f.Vv.z/(f.dv+.00001f)));
 c=c*(1+amp*(1-sm(.009,.034,fw))+.103f*(up-.5f)+amount*(.072f*light-.025f));
 c=c+V(32,29,25)*(edge*(.27f+b)+amount*(.35f+max(0.f,light)*.88f));
 if(f.mat==2||f.mat==4){
 float rim=sat(.21f+f.n.dot(V(.21f,-.43f,.85f)));
 c=c+V(11,8,5)*(rim*(.3f+.7f*up));
 }
 if(f.mat==6){
  float shine=sat(f.n.dot((V(-.24,-.5,.82)-r).unit()));
  shine*=shine;shine*=shine;shine*=shine;shine*=shine;
  c=c+V(46,46,48)*(shine+edge*.89f+.29f*amount);
 }
 }
 if(t<36&&f.flag==0){
 float warm=sm(8.9,12,t);
 float d=(p-V(umb.x,umb.y,.8)).len();
 float spot=1-sm(.33,1.46,d);
 float env=sat((p.y-2)*.32f);
 if(t>=34&&p.x>2)return c*V(1.16,.95,.76)+V(29,13,3);
 c=c*mix(V(.50,.62,.78),V(1.06,.95,.88),max(spot*.9f+warm*.08f,(f.mat>=2&&f.mat!=5)?.61f:0.f))+V(6,14,26);
 if(p.z<.17&&p.z>.12&&f.mat==0&&p.y>.52&&p.y<2.3){
 float gl=powf(sat(.49+.49*cosf(1.57f*(p.x+.12f*sinf(p.y*46)))),5);
 c=c*V(.69,.81,.98)+V(64,34,10)*(gl*(.62+.38*sinf(p.y*66)));
 }
 }
 if(t>=36&&f.flag==0)c=c*V(1.02,.91,.84)+V(34,12,0)*(.6f+.12f*sinf(t*12));
 float haze=1-expf(-max(0.f,z-3.15f)*.016f);
 float far=sm(2.05f,6.6f,z);
 return mix(c*V(1.f-.082f*far,1.f-.081f*far,1.f-.047f*far),V(213,206,198),haze);
 }
 float aoAt(int x,int y,V r,V n,float z){
 int base=y*W+x;float ao=0;
 float rad=min(W*.065f,cam.f*.095f/z);
 for(int i=0;i<12;i++){
 static const float ax[]={1,0,-1,0,.7,-.7,-.7,.7,1,0,-1,0},ay[]={0,1,0,-1,.7,.7,-.7,-.7,0,1,0,-1};
 float rs=i<4?max(1.f,rad*.12f):i<8?rad*.42f:rad;
 int dx=roundf(rs*ax[i]),dy=roundf(rs*ay[i]);if(x+dx<0||x+dx>=W||y+dy<0||y+dy>=H)continue;
 float dd=pix[base+dy*W+dx].d;if(!dd)continue;float oz=1/dd;
 if(fabsf(oz-z)>.21)continue;
 V delta=r*(oz-z)+(cam.r*dx-cam.u*dy)*(oz/cam.f);
 float dist=delta.len();if(dist<.0003)continue;
 ao+=max(0.f,n.dot(delta)/dist-.09f)*sat(1-dist/.21f);
 }
 return 1-min(.43f,ao*.098f);
 }
 V water(V p,int x,int y,V r,float z){
 float A=sinf(p.x*10+p.y*19-2*t)+.42f*sinf(p.x*25-p.y*37-4*t)+.32f*sin(p.y*75+4*t);
 int u=clamp((int)(x/3+A*1.35f),0,rc.w-1),v=clamp((int)(y/3+A*2.2f),0,rc.h-1);
 auto a=ref[v*rc.w+u];V k=rc.ray(u,v);V reflect=sky(V(r.x,r.y,-r.z));
 if(a.d>0){V o=rc.p+k*(1/a.d);if(o.z<=.005)reflect=lit(faces[a.face],V(o.x,o.y,-o.z),V(k.x,k.y,-k.z).unit(),1/a.d);}
 float glint=powf(sat(.62f*A),9);
 float streak=sm(.7f,.96f,tile((p.x-t*.47f)*9.f,p.y*54.f))*sm(.18f,1.f,A);
 glint+=.36f*streak;
 float s=shadow(p);
 V lake=mix(V(10,118,147),V(40,194,174),sat(p.y+1.15))*(.78f+.22f*s);
 return mix(lake,reflect,.23f+.57f*powf(1-sat(-r.z),3))+V(93,109,107)*(glint*s)+V(5,6,7)*A;
 }
 void render(int w,int h,float time){
 W=w;H=h;t=time;pix.resize(W*H);ref.resize((W/3)*(H/3));sh.resize(SH*SH);
 faces.reserve(60000);boxes.reserve(12000);
 scene();draw(2);draw(1);draw(0);
 row.resize(W*H);out.resize(W*H);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
 int i=y*W+x;V r=cam.ray(x,y);auto px=pix[i];
 float z=px.d?1/px.d:150;V p=cam.p+r*z;
 if(t<36&&r.z<0&&p.z<0&&cam.p.z>0){z=-cam.p.z/r.z;p=cam.p+r*z;row[i]=water(p,x,y,r.unit(),z);pix[i].d=1/z;}
 else if(px.face<0)row[i]=sky(r.unit());
 else {auto f=faces[px.face];row[i]=lit(f,p,r.unit(),z,aoAt(x,y,r,f.n,z));}
 }
 // variable circle of confusion
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
 int i=y*W+x;V c=row[i];float d=pix[i].d;
 float a=sat((fabsf(1-focus*d)-.27f)*1.10f)*ap*W*.0021;
 if(a>.86){
 V sum=c;float weight=1;
 for(int j=0;j<12;j++){
 static const auto disk=[](){array<V,12> m;for(int k=0;k<12;k++)m[k]=V(cosf(k*2.4f),sinf(k*2.4f))*sqrtf((k+.5f)/12.f);return m;}();
 int l=clamp(int(x+disk[j].x*a+.5),0,W-1),b=clamp(int(y+disk[j].y*a+.5),0,H-1),idx=b*W+l;
 if(d<1/focus&&pix[idx].d>d+.16/focus)continue;
 sum=sum+row[idx];weight+=1;
 }c=sum*(1/weight);
 }
 float U=(x-W*.5f)/W,v=(y-H*.5f)/H;
 c=c*(1-.202f*(U*U+v*v));float amber=sm(35,40,t)*(.073f+.31f*sat(.86-v*1.83f-U*U*3));
 c=c*V(1+amber*.323f,1+amber*.055f,1-amber*.22f)+V(32,7,0)*amber;
 for(int l=0;l<3;l++){float &q=(&c.x)[l];if(q>225)q=225+(q-225)*31.f/(31.f+q-225);}
 if(t<36){
 float flash=expf(-powf((t-2.32f)*14,2))+.37f*expf(-powf((t-2.58f)*17,2));
 c=c+V(86,95,120)*flash;
 }out[i]=c;
 }
 }
 void scene(); V umb={-100,0,0}; float bend=0,look=0;
 void land();
 void boot(M m);
 void kid(M m,float pose,float feeling,float arm=0,float walk=-1);
 V puppy(M m,float phase,float tilt,float turn,float mouth,float ears,float joy=0,float nod=0);
 void splash(V p,float dt,float height=1);
};
// Moss banks, little alpine timber village and a curved canal
void Props::land(){
 M I;
 auto flower=[&](V p,float h,int c){
 box(I,p+Z*(h*.47),{.015,.015,h},0x568433);
 box(I,p+Z*h,{.085,.045,.045},c);box(I,p+Z*h,{.043,.083,.05},c);
 box(I,p+Z*(h+.026),{.033,.033,.018},0xffca50);};
 auto tree=[&](float x,float y,float s,bool pink=false){
 mat=5;
 int a=pink?0xf8968c:pick({0x72ae49,0x579541,0x84a934,0x4f9141,0x36926c});
 box(I,{x,y,.95f*s},{.31f*s,.3f*s,1.95f*s},0x68402d);
 for(int k=-1;k<=1;k+=2)box(I*at(x+k*.24*s,y,1.34*s)*ry(k*.68),{},{s*.14f,s*.155f,s*.85f},0x704736);
 for(int i=0;i<20;i++){
 float ax=rd(-1,1),ay=rd(-1,1);float f=1.15-.31*(ax*ax+ay*ay);
 box(I,{x+ax*s,y+ay*s,s*(1.28f+f+rd(-.16,.75))},V(.86f,.86f,.82f)*s*rd(.68,1.32),a,0,rd(.82,1.21));
 }
 if(s<1.7){
 for(int j=0;j<42;j++){
 float u=cosf(j*2.4f),v=sinf(j*2.4f),zz=tile(x*6+j,y*11);
 box(I,{x+u*s*1.22f,y+v*s*1.22f,s*(2.35f+zz*.51f)},V(.32f,.31f,.29f)*s*(.9f+.4f*tile(j,3)),a,0,.99f+zz*.12f);
 }}
 mat=0;};
 auto lamp=[&](float x,float y,float h){
 box(I,{x,y,h*.5f},{.11,.11,h},0x714437);
 box(I,{x,y,.27},{.2,.2,.34},0x413136);
 box(I,{x,y,h},{.24,.24,.09},0x412737);
 box(I,{x,y,h+.17f},{.192,.192,.25},0xffd480,1);
 for(int i:{-1,1})for(int j:{-1,1})box(I,{x+i*.1f,y+j*.1f,h+.17f},{.025,.025,.26},0x412737);
 box(I,{x,y,h+.335f},{.32,.32,.076},0x38384b);
 box(I,{x,y,h+.408f},{.18,.18,.08},0x48415b);
 box(I,{x,y,h+.473f},{.06,.06,.08},0xe78d29);};
 for(int si:{-1,1}){
 float off=si<0?-3.6:0;
 for(int i=-22;i<=22;i++){
 float edge=.02+rd(-.06,.07);
 box(I,{i*1.f,off+si*(2.52f+edge),-.44},{1,5.1,.99},pick({0x865641,0x855942,0x764e3a}));
 box(I,{i*1.f,off+si*(2.52f+edge),.09},{1,5.1,.115},pick({0x89b34c,0x99c64e,0x9bbf47,0x8cb940}));
 for(int j=0;j<4;j++){
 float x=i+j*.25-.375,y=off+si*(1.47f+rd(-.06,.06));
 box(I,{x,y,.144},{.25,rd(1.3,1.59),.016},pick({0xe9b669,0xf0c581,0xe7bc79,0xe3af63}));
 for(int k=0;k<2;k++)box(I,{x+rd(-.1,.1),y+rd(-.6,.6),.153},{rd(.03,.12),.05,.008},0xc99c5c);
 for(int k=0;k<3;k++){
 float dx=x+rd(-.12,.12),dy=off+si*(k==0?rd(.25,.72):rd(2.23,4.7));
 if(si>0&&((abs(x+5.4)<1.4)||(abs(x-5.3)<1.6))&&k==0)continue;
 if(rd()<.32)flower({dx,dy,.148},rd(.1,.25),pick({0xfff6df,0xff683c,0xffb614,0xff6e87}));
 else {float h=rd(.03,.16);box(I,{dx,dy,.148f+h/2},{.043,.057,h},pick({0x528934,0x7fba42,0x9bce4a}));}
 }
 if(rd()<.46&&abs(x-5)>.96&&abs(x+5)>1.33)box(I,{x,off-si*rd(.09,.28),.01},{rd(.12,.48),rd(.19,.41),rd(.07,.26)},pick({0x646579,0x838696,0x847b6f}));
 }
 if(i%4==0)lamp(i,off+si*2.24,1.48);
 if(i%5==2||i%5==-3)tree(i,off+si*3.36,rd(.81,1.33),rd()<.36);
 }
 box(I,{0,off+si*16.f,-.93},{80,22,2},0x719748);
 for(int j=-5;j<=5;j++){
 float a=j*4.68+rd(-.14,.14),b=off+si*5.88;
 M m=at(a,b,.05)*rz(si>0?0:pi);int roof=pick({0xb04228,0x3a6571,0x8e3433,0xbf512b,0x395a73});
 int wall=pick({0xfad996,0xeaa059,0xffdfa7,0xf3b37e,0xffdb9c});
 box(m,{0,0,1.37},{3.33,3,2.74},wall);
 for(int k=0;k<8;k++){
 box(m,{0,0,2.77f+k*.18f},{3.43f-k*.44f,3,.19},wall);
 for(int s:{-1,1})box(m,{s*(1.8f-.233f*k),0,2.73f+.18f*k},{.36,3.5,.23},roof,0,1+.033*(k%2));
 }
 for(float x:{-1.6f,-.54f,.54f,1.6f})box(m,{x,-1.52,1.4},{.115,.14,2.8},0x753f28);
 for(float z:{.2f,1.46f,2.73f})box(m,{0,-1.52,z},{3.4,.15,.115},0x763f27);
 for(float x:{-1.f,0.f,1.f})for(float z:{.82f,2.07f}){
 box(m,{x,-1.56f,z},{.79,.15,.88},0x663629);
 if(x==0&&z<1){box(m,{0,-1.57,.59},{.78,.14,1.22},0x603222);box(m,{.21,-1.66,.58},{.08,.08,.08},0xffc440);continue;}
 box(m,{x,-1.65f,z},{.64,.06,.73},0xffb755,1);
 box(m,{x,-1.7f,z},{.062,.061,.77},0x75361f);box(m,{x,-1.7f,z},{.72,.061,.062},0x75361f);
 box(m,{x,-1.69f,z-.46f},{.96,.24,.1},0x924328);
 if(x!=0 && z<1 && (j%3!=0 || x>0)){
 box(m,{x,-1.8f,z-.39f},{.69,.166,.17},0x945035);
 box(m,{x,-1.8f,z-.315f},{.73,.184,.045},0xb16c3c);
 for(int l=0;l<5;l++){
 float xx=x+(l-2)*.123f;
 box(m,{xx,-1.809f,z-.26f},{.132,.125,.132},l%2?0x468647:0x659e39);
 box(m,{xx,-1.845f,z-.178f+tile(j+12,l)*.036f},{.069,.079,.088},l%2?0xff834e:0xffcb51);}
 }
 }
 box(m,{.94,.7,3.76},{.46,.46,1.62},0x9b5040);
 for(int k=0;k<3;k++)tree(a+rd(-2,2),off+si*rd(8,12),rd(1.8,3.2));
 }
 }
 for(int i=-17;i<=17;i++){
 for(float y:{-3.f,-2.4f,-1.85f,-1.2f,-.5f}){
 for(int k=0;k<4;k++) {
 float x=i+rd()+t*.42f;
 box(I,{x,y+rd(-.21,.21),.004},{rd(.035,.18),.012,.002},pick({0x9aded3,0x75c6c2,0x60adab}),2);
 }}
 }
 mat=1;
 for(int i=0;i<4;i++){
 float x=i==0?-5.4:i==1?12.4:i==2?-12.3:19.5;
 float len=i==0?2.12:4.2;int n=i==0?12:16;
 for(int k=0;k<n;k++){
 float xx=x+(k-(n-1)*.5f)*.215;
 box(I,{xx,-1.8f+(i==0?1.55f:0),.086},{.211,len,.15},pick({0xb16b43,0xae6837,0xbc7841,0xc98149}));
 for(int v=0;v<7;v++)box(I,{xx+rd(-.085,.085),i==0?rd(-1.2,.65):rd(-3.76,.13),.162},{.016,rd(.06,.19),.002},0x8b532e,0,rd(1,1.4));}
 for(int k:{-1,1}){
 float xx=x+k*(n*.1075f-.08f);
 for(int l=0;l<(i==0?1:3);l++){box(I,{xx,-1.12f-l,.12},{.16,.16,.85},0x77402e);box(I,{xx,-1.12f-l,.55},{.19,.19,.086},0xe5ad69);}
 if(i==0)lamp(xx,.56,1.45);
 }}
 // low jetty with sloped edge
 for(int i=0;i<6;i++)box(I,{5.407f+i*.172f,-.13,.065},{.168,1.11,.145},i%2?0xcb814c:0xc17b44);
 mat=0;
 for(int i=0;i<36;i++) {
 float x=rd(-10,14),y=rd(-3.42,-2.55);float d=rd(.16,.38);
 box(I,{x,y,.009},{d,d*.82f,.022},0x499268);
 if(i%4==0)box(I,{x,y,.059},{.084,.086,.075},0xff9f9e);}
 for(int side:{-1,1}){
 for(int i=-9;i<=9;i++){
 float h=3.2f+2.2f*tile(side*63,i)+1.75f*abs(sinf(i*1.035f));
 for(int k=0;k<4;k++)box(I,{side*34.f,i*4.f,h*(k*.25f+.115f)-.36f},{7.f-k,7.9f-1.47f*k,h*.28f},k==3?0x6492a6:0x59868b);
 box(I,{side*26.f,i*4.f,.82f},{4.5f,4.04f,2.7f},0x509080);
 for(int k=0;k<6;k++){
 float ht=2.2f+.67f*tile(i,k);
 box(I,{side*24.2f,i*4.f+.66f*k,ht*.52f},{1.71f,.715f,ht},0x538762);
 }
 }
 }
 for(int k=0;k<115;k++){
 float x=rd(-7,8)+.5*sinf(1.82*t+k),y=rd(.52,3.14),h=fmod(rd(0,3.3)+28-t*.236,3.35);
 box(at(x,y,h)*ry(3*t+k)*rz(k+2*t),{},{.045,.035,.012},0xffb7ab);
 }
 for(int i=0;i<140;i++){
 float u=rd(-16,16),v=rd(-4,4),z=rd(.26,2.8);
 box(I,{u+.32f*sinf(t*1.1+i),v+.08f*cosf(t*2+i),z+.14f*sinf(t*2+i)},V(.015,.015,.016)*rd(.67,1.6),0xffde73,1);}
}
void Props::boot(M m){
 int prev=mat;mat=6;
 auto b=[&](float x,float z,float sx,float sy,float sz,int c){box(m,{x,0,z},{sx,sy,sz},c);};
 b(.027,.019,.271,.157,.038,0xffedb5);
 b(.027,.041,.27,.153,.018,0xb22228);
 b(.02,.074,.253,.15,.06,0xe9322b);b(.143,.065,.045,.123,.04,0xfa3726);
 b(-.012,.126,.178,.148,.096,0xe72a25);
 b(-.013,.183,.184,.158,.043,0xfb3a26);b(-.013,.207,.192,.166,.015,0xff5440);
 b(-.013,.216,.158,.14,.007,0x72192a);
 for(int k:{-1,1}){
 box(m,{-.024f,k*.076f,.135f},{.047,.005,.017},0xffce6b);
 box(m,{-.013f,k*.079f,.189f},{.179,.002,.006},0xff8f55);
 box(m,{.099f,k*.075f,.095f},{.034,.003,.006},0xff7964);
 for(int j=0;j<8;j++)box(m,{-.088f+j*.033f,k*.0783f,.007f},{.017,.002,.012},0xd4aa69);
 box(m,{-.099f,k*.022f,.232f},{.014,.01,.069},0x352632);}
 b(-.099,.265,.014,.055,.014,0x3a2433);mat=prev;
}
void Props::kid(M m,float pose,float feeling,float arm,float walk){
 mat=2;bool sitting=walk<0;float cycle=walk*tau, bob=sitting?0:.026*abs(cosf(cycle));
 M h=m*at(0,0,sitting?.201:.606+bob-.27*bend);
 M torso=h*ry(pose*.35);
 auto B=[&](M a,float x,float y,float z,float w,float d,float s,int c){box(a,{x,y,z},{w,d,s},c);};
 B(h,0,0,0,.244,.345,.164,0x294261);
 B(torso,0,0,.216,.255,.367,.378,0xffb41b);B(torso,0,0,.063,.27,.385,.084,0xe78b14);
 B(torso,-.104,0,.369,.178,.41,.16,0xe79113);B(torso,.019,0,.39,.23,.34,.084,0xf78713);
 B(torso,.132,0,.235,.02,.012,.312,0x853824);
 for(int i=0;i<17;i++)B(torso,.143,0,.087+i*.015,.006,.014,.006,0xf4ae47);
 B(torso,.149,0,.32,.013,.025,.041,0x62312b);
 B(torso,.157,0,.317,.006,.013,.019,0xffc843);
 for(int s:{-1,1}){
 M side=torso*at(0,s*.22,.33);
 if(s==-1){
 V base=h.p+m.x*.224+-m.y*(.244f+.021f*bend)+Z*.27f;
 V elbow=h.p+m.x*.072+-m.y*.279+Z*.153;
 beam({},side.p,elbow,.139,.129,0xffb41b);beam({},elbow,base,.119,.12,0xffbd23);
 box(M(base)*rz(atan2f(m.x.y,m.x.x)),{},{.112,.112,.115},0xffbd89);
 umb=base;
 } 
 float a=sitting?(-.84f-arm*(s==1?1.643f:.36f)+s*.05f):.61f*cosf(cycle)*s;
 M upper=side*ry(a)*rx(.15*s);
 if(s!=-1)B(upper,0,0,-.086,.125,.127,.218,0xffbf1f);
 M fore=upper*at(0,0,-.172)*ry(sitting?-.58f+arm*(s==1?1.71f:.26f):-.28f);
 if(s!=-1){B(fore,0,0,-.076,.123,.13,.158,0xffbd23);B(fore,0,0,-.145,.129,.132,.034,0xd9881b);B(fore,0,0,-.202,.108,.113,.107,0xf8ac73);}
 B(torso,.13,s*.112,.164,.024,.128,.105,0xe79514);B(torso,.14,s*.112,.21,.027,.132,.029,0xffcf38);
 B(torso,.139,s*.09,.325,.021,.015,.123,0xfff0c4);
 B(torso,.14,s*.09,.257,.022,.018,.026,0x77423a);
 B(torso,.155,s*.112,.21,.009,.016,.016,0xb35b26);
 for(int k=0;k<6;k++)B(torso,.143,s*.112+.018f*(k-2.5f),.129,.004,.011,.004,0xfeb82e);
 M leg;
 if(sitting){
 beam(h,{0,s*.098f,0},{.225f,s*.102f,.059f},.157,.148,0x344768);
 beam(h,{.225f,s*.102f,.059f},{.431f,s*.109f,-.083f},.115,.122,0xf2b47b);
 leg=h*at(.505,s*.11,-.113)*ry(-1.04);
 }else{
 float ph=fmod(cycle+(s==1?pi:0),tau);float footz=.09*max(0.f,sinf(ph)),footx=ph<pi?-.20*cosf(ph):.2-.4*(ph-pi)/pi;
 V ankle(footx,s*.102,.12f+footz-.606f-bob+.27*bend),knee=ankle*.5f+V(.038+footz+.152*bend,.05f*s,.009);
 beam(h,{0,s*.10f,0},knee,.148,.147,0x344768);beam(h,knee,ankle,.117,.122,0xf7ab77);leg=m*at(footx,s*.102,footz);
 }
 if(true)boot(leg);
 else {B(leg,.015,0,.052,.201,.13,.093,0xc3cfdd);B(leg,-.028,0,.115,.112,.128,.097,0xeceae5);B(leg,-.028,0,.145,.118,.132,.018,0x5993aa);}
 }
 M face=torso*at(.017,0,.682)*ry(pose+.033*sin(t*3))*rz(look+.042*sinf(t*3))*rx(.036*sinf(t*3.5));
 B(face,0,0,0,.444,.48,.444,0xffbd89);
 B(face,.105,0,-.186,.198,.433,.102,0xfbb783);
 mat=3;B(face,-.058,0,.157,.458,.536,.215,0x312032);
 B(face,-.179,0,-.012,.13,.505,.31,0x281c2b);
 for(int i=0;i<8;i++){float yy=(i-3.5)*.065,le=.086+.027*((i*5)%4);
 B(face,.18,yy,.203-le*.32,.126,.068,.114+le,0x352332);B(face,.153,yy,.25,.126,.069,.038+le*.5,i%2?0x41283a:0x352535);}
 B(face,.243,-.16,.092,.038,.069,.101,0x332035);
 B(face,.232,.166,.092,.039,.1,.085,0x392638);
 mat=2;B(face,.216,0,-.071,.054,.044,.046,0xf09a66);
 for(int s:{-1,1}){
 B(face,.024,s*.242,-.054,.09,.051,.105,0xf4a572);
 B(face,.12,s*.244,.085,.12,.051,.19,0x2b2030);
 B(face,.225,s*.155,-.098,.009,.078,.031,0xfc9074);
 float blink=fabs(sinf(t*1.81f+.12f));float y=s*.112;
 if((blink<.096&&feeling>0)||feeling>.78){
 B(face,.23,y,-.026,.024,.069,.015,0x382135);
 for(int k:{-1,1})B(face,.228,y+k*.033,-.042,.02,.015,.024,0x382135);
 }else{
 B(face,.225,y,-.025,.014,.078,.085,0xfff4e5);B(face,.237,y-s*.006,-.021,.019,.055,.09,0x351d2d);
 B(face,.247,y-s*.006,-.045,.009,.047,.023,0x693338);
 B(face,.251,y-.015,.003,.01,.021,.026,0xffffff);
 B(face,.254,y+.008,-.041,.008,.009,.009,0xffcfad);
 if(feeling<-.5){float drip=fmod(t*1.4+s+1,1.f);B(face,.239,y,-.07f-drip*.063,.019,.027,.029,0x9de7fa);}
 }
 box(face*at(.231,y,.053)*rx(.235*min(0.f,feeling)*s),{},{.023,.071,.017},0x58302f);
 }
 B(face,.223,0,-.142,.018,.064,feeling<-.7?.045:.012,0x903842);
 for(int s:{-1,1})B(face,.225,s*.039,-.141+feeling*.016,.018,.019,.02,0x833b40);
}
V Props::puppy(M m,float phase,float tilt,float turn,float mouth,float ears,float joy,float nod){
 mat=4;bool running=phase>=0;float cy=tau*phase;
 float bounce=running?.043*abs(cosf(cy)): .006*sinf(t*4.3f);
 M body=m*at(0,0,.333+bounce)*ry(running?.092*sinf(cy*2):0);
 auto b=[&](M a,float x,float y,float z,float w,float d,float s,int c){box(a,{x,y,z},{w,d,s},c);};
 int gold=0xf3a63b,cream=0xffdf9e,brown=0x9a5025;
 b(body,0,0,0,.51,.284,.252,gold);b(body,.02,0,-.072,.489,.269,.145,cream);
 b(body,-.202,0,.011,.149,.26,.234,0xe69630);
 b(body,.157,0,.044,.204,.302,.24,0xffb93f);
 for(int s:{-1,1}){
 for(int i:{-1,1}){
 float k=cy+(i<0?pi:0)+(s<0?pi:0);
 M joint=body*at(i*.177,s*.096,-.042);
 float ext=running?(.136*sinf(k)):.012*i;
 V end=m({i*.185f+ext,s*.105f,.046f+(running?.106f*max(0.f,cosf(k)):0.f)});
 V knee=mix(end,joint.p,.55)+X*0+body.x*(i<0?.05:-.021);
 if(t<36)beam({},joint.p,knee,.102,.097,gold);if(t<36)beam({},knee,end,.079,.08,0xf9bd61);
 if(t>=36){b(body,.22,s*.09,-.105,.217,.105,.079,cream);break;}b(M(end,m.x,m.y,m.z),.022,0,0,.132,.098,.089,cream);
 }
 b(body,-.132,s*.141,.051,.082,.01,.07,0xda8224);
 b(body,-.085,s*.142,.025,.034,.008,.026,0xe59028);
 if(t>=36)b(body,.207,s*.161,.071,.051,.006,.047,0xfdd153);
 b(body,.207,s*.165,.071,.034,.004,.029,0x1b635b);
 if(t>=36)b(body,.179,s*.161,.041,.006,.004,.156,0x10bba1);
 }
 M tail=body*at(-.23,0,.083)*rz(t>=36?.45:sin(t*12)*(.08+.58*sm(10,14,t)))*ry(t>=36?-.04:-.86+1.35*sm(10,14,t)+.22*sin(t*9));
 b(tail,-.08,0,0,.182,.076,.08,gold);
 b(tail*at(-.139,0,0)*ry(.45),-.067,0,0,.138,.074,.076,cream);
 if(t>=36)b(body,.205,0,.091,.12,.342,.269,0x008b85);
 if(t>=36){b(body,.255,0,-.025,.032,.094,.097,0xffda50);b(body,.275,0,-.029,.017,.053,.051,0xec9420);}
 M head=m*at(.253,0,.524+bounce+nod)*rz(turn)*ry(tilt)*rx(.052*sin(t*4));
 b(head,0,0,0,.29,.33,.287,0xffbb4c);b(head,-.02,0,.119,.24,.294,.091,0xffc052);
 b(head,.143,0,-.003,.023,.047,.201,cream);
 for(int s:{-1,1}){
 float y=s*.177;
 M ear=head*at(-.032,y,.093)*rx(s*(.16+ears*.98+(running?.25*cos(cy*2):.055*cosf(t*7))))*ry(-.12);
 b(ear,0,0,-.079,.153,.064,.223,s>0?0x88431f:0xad5c29);
 b(ear,.001,0,-.177,.12,.066,.071,s>0?0x76371e:0x90421f);
 b(head,.151,s*.089,.083,.013,.052,.026,0xffe2a6);
 if((abs(sinf(t*1.44+.8))<.094)||joy>1.2){
 b(head,.151,s*.085,.021,.022,.064,.016,0x38212d);
 }else{
 b(head,.154,s*.084,.011,.029,.056,.073,0x321e2d);
 b(head,.171,s*.084-.012,.029,.009,.019,.023,0xffffff);
 b(head,.17,s*.084+.011,-.006,.008,.013,.012,0xaa6040);}
 b(head,.15,s*.133,-.042,.016,.043,.02,0xf8985a);
 b(head,.239,s*.052,-.061,.004,.009,.009,0xab6640);
 b(head,.239,s*.037,-.075,.004,.008,.008,0xb57848);
 }
 b(head,.182,0,-.059,.112,.157,.088,0xffdfa0);
 mat=6;b(head,.237,0,-.026,.061,.094,.054,0x36212c);b(head,.259,-.017,-.006,.022,.033,.012,0x624046);
 mat=4;b(head,.186,0,-.106,.099,.128,.02+mouth*.029,0x4f2635);
 b(head,.176,0,-.122-mouth*.026,.112,.133,.023,0xffda8c);
 if(mouth>.2)b(head,.225,0,-.128-mouth*.027,.072,.063,.035,0xff7a7c);
 mat=0;return head({.233,0,-.105});
}
void Props::splash(V p,float dt,float height){
 if(dt<0||dt>1.35)return;
 for(int k=0;k<23;k++){
 float a=2.4*k,v=(1.4f+.33f*(k%6))*height,sz=.013+.008*(k%5);
 float z=dt*(v-4.9*dt);
 if(z>.008)box(M(p+V(cos(a)*(.105+.9*dt),sin(a)*(.088+.73*dt),z))*ry(dt*6),{},V(sz,sz,sz*1.4),k%2?0xb1fbff:0xffffff,2);}
 for(int j=0;j<2;j++){
 float r=.15f+(dt-.19*j)*.57f;if(r<.15)continue;
 for(int k=0;k<36;k++)if((k%5)!=0)box(M(p)*rz(k*tau/36),{r,0,.009},{.016f*sat(1.3-dt),r*.157f,.006},j?0x89dad5:0xcbf6ec,2);
 }
}
void Props::scene(){
 auto kitten=[&](V pos,float dir,float pace,float tilt,float yaw,float sleepy){
 mat=4;
 M cat=M(pos)*rz(dir);
 float b=pace<0?.004*sin(5*t):.021*abs(cos(pace*tau));
 int gray=0x79849f,white=0xfff3df,black=0x241e33;
 float h=.183+b-.08*sleepy;
 box(cat,{0,0,h},{.302,.17,.156},gray);box(cat,{.061,0,h-.032f},{.202,.176,.12},white);
 for(int i:{-1,1})for(int j:{-1,1}){
 float a=pace<0?0:pace*tau+(i*j==1?pi:0);
 float y=j*.059, x=i*.104+(pace<0?0:.072*sin(a))+.043*sleepy,z=.025+(pace<0?0:.058*max(0.f,cosf(a)));
 beam(cat,{i*.098f,y,h},{x,y,z},.057,.061,gray);
 box(cat,{x+.014f,y,z},{.079,.064,.053},white);}
 M tail=cat*at(-.133,0,h)*rz(.32*sin(t*6))*ry(.2+.85*sm(26,29,t)-.86*sleepy);
 box(tail,{-.062,0,0},{.14,.045,.048},gray);box(tail,{-.145,0,0},{.052,.047,.05},white);
 M head=cat*at(.137,0,h+.117-.07*sleepy)*rz(yaw)*ry(tilt)*rx(.073*sin(4*t));
 box(head,{},{.195,.238,.193},gray);
 box(head,{.097,0,-.039},{.026,.134,.102},white);
 for(int j:{-1,1}){
 for(int k=0;k<4;k++){
 box(head,{.006f,j*(.078f+.005f*k),.102f+.019f*k},{.072,.078-.016*k,.023},gray);
 if(k<3)box(head,{.044f,j*(.078f+.005f*k),.102f+.019f*k},{.008,.045-.014*k,.02},0xff9899);}
 if(sleepy>.67||abs(sin(t*2.7))<.096)box(head,{.109f,j*.057f,.006f},{.021,.046,.009},black);
 else{
 box(head,{.107f,j*.057f,.009f},{.019,.043,.055},black);
 box(head,{.118f,j*.057f,.0f-.011f},{.006,.034,.014},0x269da1);
 box(head,{.12f,j*.057f-.008f,.024f},{.006,.014,.014},0xffffff);}
 for(int k:{-1,1})box(head*at(.11,j*.092,-.04)*rx(j*k*.16),{0,j*.027f,k*.009f},{.006,.084,.004},0xffe6c1);
 box(head,{.096f,j*.089f,-.021f},{.009,.031,.013},0xff9480);
 }
 box(head,{.122,0,-.029},{.023,.029,.017},0xf37880);
 box(head,{.112,0,-.061},{.009,.024,.006+.023*(sleepy<.5?max(0.f,sin(t*9)):0)},0x58283a);
 mat=0;
 };
 M I;
 if(t>=36){
 float q=t-36;mat=1;
 for(int j=-10;j<11;j++)box(I,{j*.24f,0,-.048},{.238,6,.108},j%2?0xa65b32:0x99532c);
 for(int j=0;j<24;j++)box(I,{0,1.34f,j*.185f},{6,.15,.183},j%2?0x834531:0x764029);
 box(I,{0,1.205,.878},{1.65,.105,1.12},0x342438);
 box(I,{0,1.14,.878},{1.55,.04,1.03},0x294c79,2);
 for(int j=0;j<45;j++){
 float x=rd(-.76,.76),z=.38+fmod(rd(0,.99)+100-q*1.27,.99);
 box(I,{x,1.11f,z},{.009,.01,.057},0x5080a2,2);}
 for(int j=-1;j<=1;j++)box(I,{j*.76f,1.09,.878},{.055,.08,1.05},0x65392d);
 box(I,{0,1.08,.887},{1.6,.08,.043},0x603125);
 box(I,{0,1.09,.337},{1.84,.35,.092},0xd18546);
 box(I,{.53,.98,.61},{.182,.18,.297},0xffb944,1);
 for(int j:{-1,1})box(I,{.53,.98,.61f+j*.158f},{.235,.231,.05},0x332335);
 for(int j=0;j<5;j++)box(I,{.53,.98,.792f+j*.024f},V(.24,.24,.03)*(1-.18*j),0x332335);
 mat=2;
 box(I,{0,0,.024},{1.98,1.37,.043},0x562332);
 box(I,{0,0,.051},{1.91,1.3,.025},0xd55336);
 box(I,{0,0,.069},{1.79,1.18,.017},0xf7bd66);
 box(I,{0,0,.085},{1.74,1.13,.017},0xad3534);
 for(int j=-8;j<9;j++)for(int k:{-1,1})box(I,{j*.098f,k*.48f,.098f},{.055,.054,.013},0xf4ac60);
 for(int j=0;j<2;j++)boot(at(-.404-.023*j,-.246+.19*j,.095)*rz(3.46-.23*j));
 box(I,{.127,.017,.131},{.78,.647,.088},0x298080);
 box(I,{.127,.017,.169},{.751,.604,.073},0xffd593);
 puppy(at(.115,.157,-.015+.005*sin(q*3))*rz(-2.87),-1,.05,1.12,0,0,1.6,-.169);
 float nest=sm(.15,1.92,q);
 kitten({.199f-.098f*nest,-.092f,.207f},-1.88,.0f-.01f,-.14+.14*nest,-.59*nest,nest);
 for(int j=0;j<3;j++){
 float a=fmod(q*1.04+j,3.f),d=.016+.005*a;
 if(q<1.96||a<.19||a>2.86)continue;
 M b=at(.11+.076*a+.027*sin(a*5),-.19,.637+.169*a)*ry(-.19);
 for(int k=0;k<5;k++){for(int l:{-1,1})box(b,{(k-2)*d,0,2*d*l},{d,d,d},0xffedbb,2);
 box(b,{(k-2)*d,0,(k-2)*d},{d,d,d},0xffedbb,2);}
 }
 if(q<2.45)view({.05f,-1.227f,.589f+.081f*q},{.026f,-.163f,.345f},1.13,.78);
 else view({-.36f+.52f*sm(2.45,6,q),-1.29f-.71f*sm(2.45,6,q),.89f+.35f*sm(2.45,6,q)},{-.061f,-.068f,.414f+.21f*sm(2.45,6,q)},1.24,.89);return;
 }
 land();
 // stone planters and hydrangeas
 for(int j=-3;j<4;j++){
 float x=j*2+1;
 for(int k=0;k<3;k++)box(I,{x,2.65f,.214f+k*.137f},{1.52,.625,.131},k==2?0x8998ae:0x57657b);
 for(int k=0;k<24;k++){
 float dx=rd(-.68,.68),dy=rd(-.22,.22),z=rd(.63,.84);
 box(I,{x+dx,2.65f+dy,z},{.211,.185,.265},pick({0x438949,0x31605a,0x60a965}));
 if(k%2)box(I,{x+dx,2.63f+dy,z+.16f},{.132,.135,.12},pick({0xc588ff,0x8085ed,0xff8cb1}));}
 }
 float ax=-4.32+min(t,6.f)*.64f;
 float walk= t<6?t*.8f: .8;
 float head=sm(5.9,7.5,t);
 float facing=-.57*head;
 float px=.493f,py=1.09f,rot=-2.26,ph=-1;
 float trust=sm(10.6,12.4,t);
 bend=sm(8.1,9.72,t)-sm(13,14.28,t);
 look=.012*head;
 float pose=.04+.43*head-.202*bend;
 if(t>=14.5){
 float q=t-14.5;
 facing=.01;ax=-.48f+min(q,2.18f)*.8f+max(0.f,q-4.04f)*.8f;
 walk=q<2.18?q:q<4.04?.18:q-4.04+.18;
 px=.493;py=1.033;rot=-2.26+2.26*sm(0,1.24,q);
 look=-1.2*(sm(1.91,2.58,q)-sm(3.65,4.18,q));
 pose=.18-.14*sm(3.4,4.55,q);
 float v=sm(2.91,4.28,q);
 px=.493+.917*v+.8*max(0.f,q-4.28f);
 ph=q<2.91?-1:q<4.28?(q-2.91)*2.04f:2.795f+(q-4.28)*1.46f;
 }
 float dip=sm(23.27,24.66,t)-sm(26,27,t);
 float leave=max(0.f,t-29.5f);
 float travel=clamp((t-20.45f)/3.f,0.f,1.f);
 if(t>=17.5){
 float chase=clamp((t-19.04f)/2.36f,0.f,1.f);
 px=.493f-2.444f*chase+.75f*leave;
 py=1.033f-.124f*chase-.082f*sm(28.5,30,t);
 rot=-pi*sm(18.32,19.14,t)-.31f*sm(21.1,21.89,t)+3.45f*sm(28.37,29.65,t);
 ph=t>=19.04&&t<21.4?(t-19.04)*1.94:leave>0?leave*1.41:-1;
 ax=1.264f-3.498f*travel+.75f*leave;
 facing=-pi*sm(19.44,20.63,t)+1.14f*sm(23.04,23.87,t)+2*sm(28.53,29.68,t);
 walk=travel>0&&travel<1?travel*4.37f:leave>0?.18f+leave*.9375f:.18f;
 bend=sm(23.68,25,t)-sm(27.92,29.2,t);
 look=-1.14*(1-sm(19.47,20.53,t))-.53*sm(23.39,24.53,t)*(1-sm(27,28,t));
 pose=.22+.1*bend-.17*sm(28,30,t);
 trust=sm(26.4,27.94,t);
 }
 V A(ax,1.662,.154);M man=M(A)*rz(facing);
 kid(man,pose,t<6?.023:t<10|| (t>=18.5&&t<26.6)?-.41:.89,0,walk);
 if(t>14.5&&t<17.5)trust=1-sm(15,16,t);
 float shiver=t>14?0:(1-trust)*(.009*sinf(t*43)+.005*cosf(t*41));
 V P(px+shiver,py,.154);
 float up=sm(6.96,8.59,t);
 float tilt=t<14.5?.29-.69*up+.17*trust:-.22+.24*sm(18,19,t)+.38*dip;
 float turn=t<14.5?-.53*up:.51-.52*sm(18,19,t)-.48*(sm(21.7,22.25,t)-sm(23,23.7,t));
 puppy(M(P)*rz(rot),ph,tilt,turn,trust*.76,.49*trust,trust,-.051*(1-up)+shiver-.134*dip);
 V C(-2.99,1.12,.157);
 mat=1;
 for(int k:{-1,1})box(M(C),{0,k*.322f,.247f},{.639,.036,.494},0xb47539);
 box(M(C),{-.32,0,.248},{.028,.675,.496},0x89532e);
 box(M(C),{0,0,.497},{.67,.675,.037},0xd49958);
 box(M(C),{.317,0,.502},{.058,.686,.062},0xf0bc7a);
 box(M(C),{-.18,0,.521},{.075,.68,.019},0xffda90);
 mat=0;
 float hop=sm(24.41,26.48,t);
 V K=C+V(.072+.327*hop+.75*leave,.054*hop+.065*sm(28.3,30,t),0);
 kitten(K,.0f,(hop>0&&hop<1)?hop*2:leave>0?leave*2.46f:-1,.13-.41*hop+.21*sm(28.5,30,t),-.07f+.21f*sm(26,27.54,t)-.23*sm(28,30,t),0);
 // umbrella
 float sl=sm(7.8,9.94,t)-sm(13.17,14.45,t);
 V top=umb+V(.52f*sl+.058f,-.122f*sl-.075f,1.135f-.08f*sl);
 if(t>19)top=umb+V(.058f-.15f*travel,-.075f-.43f*bend-.19f*sm(28.93,30,t),1.135f);
 mat=0;
 beam(I,umb-Z*.088,top,.026,.026,0x47314a);
 box(I,umb-Z*.082,{.055,.055,.091},0x74382a);
 M cap=M(top);
 for(int i=0;i<9;i++){
 float d=.097,i0=i;
 for(int j=-i;j<=i;j++)for(int k=-i;k<=i;k++){
 if(max(abs(j),abs(k))!=i)continue;
 float l=sqrtf(j*j+k*k);if(l>8.55)continue;
 int c= int((atan2f(k,j)+pi+.395)*4/pi)%2?0xc71a38:0xf33735;
 if(l>7.65)c=0xffe0a3;
 box(cap,{j*d,k*d,-floorf(l*l*.09f)*.045f},{.0974,.0974,.061},c);
 }}
 box(cap,{0,0,.055},{.086,.086,.101},0x452436);
 if(t<1.42)view({.07f,-.21f,.315f},{.367f,1,.493f},1.42+.17*t,.9);
 else if(t<3.54)view({1.76f,-.576f,1.16f},{.32f,1.19f,.627f},1.29-.16f*(t-1.42),1);
 else if(t<4.8)view(A+V(.55,-1.16,.183),A+V(.1,0,.216),1.48,.81);
 else if(t<6.34)view(A+V(1.09,-2.22,1.01),A+V(.033,.06,1),.983,.8);
 else if(t<7.54)view(A+V(1.27,-.45,1.27),A+V(.098,-.086,1.28),1.27,.77);
 else if(t<8.67)view(P+V(-.87,-.59,.753),P+V(-.245,-.157,.489),1.42,.8);
 else if(t<10.38)view({.27f,-.05f,4.16f},{.043f,1.33f,.88f},1.108,.37);
 else if(t<12.37)view(P+V(-.76,-.62,.428),P+V(-.243,-.169,.485),1.19,.81);
 else if(t<14.5)view({-.13f,-.7f,.763f},{.026f,1.335f,.907f},1.01+.066*(t-12.37),.8);
 else if(t<16.62)view({.15f,-1.353f,1.06f},{.37f,1.38f,1.04f},1.009,.81);
 else if(t<17.53)view(A+V(-.57,-1.59,1.373),A+V(.11,-.08,1.28),1.35,.8);
 else if(t<19.26)view(P+V(1.04,-.99,.45),P+V(.095,0,.499),1.25,.8);
 else if(t<21.44)view(P+V(-.76,-1.33,.49),P+V(-.04,.1,.456),1.13,.75);
 else if(t<22.98)view({-1.662f,1.29f,.381f},K+Z*.25,1.68+.21*(t-21.44),.83);
 else if(t<24.43)view({-2.48f,-.84f,1.37f},{-2.43f,1.12f,.831f},1.11,.81);
 else if(t<26.55)view({-2.55f,-.13f,.602f},{-2.49f,1.006f,.455f},1.18+.062*(t-24.43),.87);
 else if(t<28.84)view({-2.45f,-.542f,.786f},{-2.283f,1.123f,.864f},1.09,.91);
 else if(t<30.58)view(A+V(1.97,-.47,.59),A+V(-.087,-.424,.643),1.06,.84);
 else if(t<32.04)view(A+V(-.3,-1.92,1.4),A+V(-.12,-.5,.23),1.26,.85);
 else if(t<34)view(A+V(-2.28f-.6f*(t-32),-.92,1.21),A+V(.11,-.434,1),1.25,.64);
 else{
 float dist=sm(34,36,t);
 view({3.92f,1.23f,.439f},{2.39f,1.23f,.598f},.82+.065*dist,.72);
 mat=1;
 for(int k:{-1,1}){
 box(I,{2.235f,1.25f+k*.921f,1.35f},{.2,.242,2.44},0x683828);
 box(I,{2.344f,1.25f+k*.821f,1.35f},{.048,.064,2.44},0xffba6b);
 box(I,{2.235f,1.25f+k*1.6f,1.35f},{.17,1.37,2.44},0x925336);}
 for(int j=0;j<11;j++)box(I,{2.39f+j*.224f,1.22f,.088f},{.222f,3,.139},j%2?0xb86835:0xa75a2a);
 box(I,{2.26,1.25,.17},{.17,1.62,.031},0xffc377);
 }
 mat=0;
 for(int j=0;j<4600;j++){
 float x=rd(-5.7,7.5),y=rd(-1.8,5.1),z=fmodf(rd(0,5)+400-t*rd(4.6,7.9),5);
 if(t>=34&&x>2.03)continue;
 if(z<.69&&x<-2.65&&x>-3.34&&y>.76&&y<1.49)continue;
 if(z<top.z+.05f && hypotf(x-top.x,y-top.y)<.843)continue;
 if((V(x,y,z)-cam.p).len()<.57)continue;
 if(z>.2)box(at(x,y,z)*ry(-.054),{},{.005,.005,rd(.064,.154)},pick({0x7194bc,0x94bddd,0x627aa2}),7);
 else if(y>.71&&y<2.14&&z<.16){
 for(int k:{-1,1})box(I,{x+k*(.19f-z)*.327f,y,.158f},{.023,.015,.011},0x89abca,7);}
 }
}
int main(int argc,char** argv){
#ifdef _WIN32
 _setmode(_fileno(stdout),_O_BINARY);
#endif
 if(argc<3 || (argv[2][0]=='a' && argc<5)) return 2;
 int w=atoi(argv[1]),h=w*16/9;
 vector<float> times;
 if(argv[2][0]=='a'){for(int i=atoi(argv[3]);i<atoi(argv[4]);i++)times.push_back(i/24.f);}
 else if(argv[2][0]=='c'){for(int i=0;i<110;i++)times.push_back(i*.25f);}else for(int j=2;j<argc;j++)times.push_back(atof(argv[j]));
 double start=omp_get_wtime();
 #pragma omp parallel for schedule(dynamic,1) ordered
 for(int i=0;i<(int)times.size();i++){
 Props scene;scene.render(w,h,times[i]);
 vector<unsigned char> b(w*h*3);
 for(int k=0;k<w*h;k++){
 V v=scene.out[k];
 for(int l=0;l<3;l++){float a=(&v.x)[l];b[3*k+l]=clamp(int(a+.5f),0,255);}
 }
 #pragma omp ordered
 {fwrite(b.data(),1,b.size(),stdout);if(i%48==0)cerr<<i<<" "<<omp_get_wtime()-start<<"s\n";}
 }
 cerr<<omp_get_wtime()-start<<" sec\n";
}
