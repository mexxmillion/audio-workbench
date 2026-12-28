#pragma once
#include <array>
#include <algorithm>
#include <string>
#include <cmath>
using namespace std;
constexpr const char* keys[]={"C","Db","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
constexpr const char* modes[]={"Major","Minor","Dorian","Mixolydian","Lydian","Harmonic minor","Phrygian","Melodic minor"};
constexpr int scales[][7]={{0,2,4,5,7,9,11},{0,2,3,5,7,8,10},{0,2,3,5,7,9,10},{0,2,4,5,7,9,10},{0,2,4,6,7,9,11},{0,2,3,5,7,8,11},{0,1,3,5,7,8,10},{0,2,3,5,7,9,11}};
constexpr const char* colors[]={"Triad","7th","9th","Add 9","Sus 2","Sus 4","6th","11th","Major","Minor","Dom 7","Maj 7","Min 7","Min 9","Maj 9","Dim 7"};
constexpr const char* shapes[]={"Close","1st inv","2nd inv","Open","Drop 2","Bass +"};
struct Pad {int degree=0,color=0,shape=0,oct=0;};
struct N {int k=60,t=0,len=120,v=96;};
struct Clip {int count=-1,beats=0;N notes[64];};
struct Bank {Clip clips[8];int key=0,mode=0,length=4,tempo=100,beats=2,tone=0,pattern=0; Pad pads[8];};
struct Preset {const char* title;int mode;const char *degrees,*tints,*forms;int rhythm=0;};
constexpr Preset library[]={
{"Soul  /  Honey glass",0,"4365","2212","3031"},
{"Soul  /  Porch light",0,"2536","2112","0103",1},
{"Soul  /  Sunday rain",1,"4615","721a","3030"},
{"Soul  /  Velvet hour",2,"1414","2712","3051"},
{"Pop  /  Headlights",0,"1564","0033","0120",1},
{"Pop  /  Take flight",0,"4516","3011","0102"},
{"Pop  /  Afterglow",0,"6415","3305","0012",2},
{"Pop  /  Satellite",0,"16452511","31050130","02011010"},
{"House  /  Level up",2,"1474","2211","4343",1},
{"House  /  Night ferry",1,"1673","1211","0304",2},
{"House  /  Skylines",3,"1741","1353","3021",1},
{"House  /  Midnight",1,"4167","2113","4301",1},
{"Trance  /  Blue arc",1,"1637","0335","5503",2},
{"Trance  /  Solar wind",1,"6711","3305","3513",3},
{"Trance  /  Cirrus",0,"6451","3353","3102",2},
{"Trance  /  Lift",1,"14671635","30353138","53015031",3},
{"Jazz  /  Turnaround",0,"1625","1a22","4041"},
{"Jazz  /  Last train",0,"3625","121a","3434",1},
{"Jazz  /  Side street",1,"2511","1ad6","4431"},
{"Jazz  /  Changes",0,"14362511","121a2213","43104130"},
{"Score  /  Tides",4,"1215","3325","5353",3},
{"Score  /  Eclipse",5,"1645","031a","5335"},
{"Score  /  Dunes",6,"1217","0301","5353",2},
{"Score  /  Still water",0,"1546","3551","3335",3},
{"Indie  /  Field notes",3,"1741","0303","0130"},
{"Indie  /  Northbound",0,"1344","0319","0100",1},
{"Indie  /  Paper moon",1,"7314","3135","3012"},
{"Indie  /  Two rivers",2,"1473","3101","0301",3}
};
inline void preset(Bank& b,int i){
 for(auto& c:b.clips)c={};auto p=library[i];b.mode=p.mode;b.length=(int)string(p.degrees).size();b.pattern=p.rhythm;
 for(int j=0;j<8;j++){int k=j%b.length;char c=p.tints[k];b.pads[j]={p.degrees[k]-49,c>='a'?c-'a'+10:c-48,p.forms[k]-48,0};}
}
struct Notes {int n=0;int v[64]={};};
inline Notes chord(const Bank& b,Pad p){
 auto at=[&](int d){return scales[b.mode][d%7]+12*(d/7);};
 int d=p.degree,r=48+b.key+at(d)+p.oct*12;if(b.key+at(d)>11)r-=12;
 Notes a;auto add=[&](int x){a.v[a.n++]=r+x;};
 if(p.color<8){
 add(0);add(p.color==4?2:p.color==5?5:at(d+2)-at(d));add(at(d+4)-at(d));
 if(p.color==6)add(at(d+5)-at(d));
 if(p.color==1||p.color==2||p.color==7)add(at(d+6)-at(d));
 if(p.color==2||p.color==3||p.color==7)add(at(d+8)-at(d));
 if(p.color==7)add(at(d+10)-at(d));
 }else{
 constexpr int fixed[][5]={{0,4,7},{0,3,7},{0,4,7,10},{0,4,7,11},{0,3,7,10},{0,3,7,10,14},{0,4,7,11,14},{0,3,6,9}};
 for(int i=0;i<5;i++){int x=fixed[p.color-8][i];if(i&&x==0)break;add(x);}
 }
 if(p.shape==1||p.shape==2)for(int i=0;i<p.shape;i++)a.v[i]+=12;
 if(p.shape==3)a.v[1]+=12;
 if(p.shape==4)a.v[a.n-2]-=12;
 if(p.shape==5)add(-12);
 sort(a.v,a.v+a.n);a.n=int(unique(a.v,a.v+a.n)-a.v);return a;
}
inline string label(const Bank& b,Pad p){
 p.shape=0;auto a=chord(b,p);int t=a.v[1]-a.v[0],f=a.v[2]-a.v[0];
 string s=keys[a.v[0]%12];
 if(t==2||t==5)return s+(t==2?"sus2":"sus4")+(f==6?"b5":f==8?"#5":"");
 if(p.color==15)return s+"dim7";
 if(f==6&&a.n==3)return s+"dim";
 if(t==3)s+="m";
 if(p.color==6)s+=(a.v[3]-a.v[0]==8?"(b6)":"6");
 else if(p.color==3)s+=(a.v[3]-a.v[0]==13?"add b9":"add9");
 else if(a.n>=4){
 if(a.v[3]-a.v[0]==11)s+="Maj";
 s+=a.n==4?"7":a.v[4]-a.v[0]==13?"7b9":"9";
 if(a.n==6)s+=a.v[5]-a.v[0]==18?"#11":"(11)";
 }
 if(f!=7)s+=f==6?"b5":"#5";
 return s;
}
inline int countSteps(int pattern,int beats){return pattern==0?1:beats*2;}
inline int pitchIndex(int pattern,int step,int n){
 if(pattern<2)return -1;
 if(pattern==2)return step%n;
 int x=step%(2*n-2);return min(x,2*n-2-x);
}
inline void smooth(Bank& b){
 for(int j=1;j<b.length;j++){
 auto prev=chord(b,b.pads[j-1]);Pad best=b.pads[j];int score=100000;
 for(int o=-1;o<=1;o++)for(int i=0;i<5;i++){
 auto p=b.pads[j];p.shape=i;p.oct=o;auto a=chord(b,p);
 int cost=abs(a.v[0]-prev.v[0])+abs(a.v[a.n-1]-prev.v[prev.n-1])+abs(o)*2;
 for(int k=0;k<a.n;k++){
 int dist=127;for(int l=0;l<prev.n;l++)dist=min(dist,abs(a.v[k]-prev.v[l]));
 cost+=dist*2;
 }
 if(cost<score){best=p;score=cost;}
 }
 b.pads[j]=best;
 }
}
