#pragma once
inline int spanOf(const Bank& b,int j){return (b.clips[j].beats?b.clips[j].beats:b.beats)*480;}
inline Clip material(const Bank& b,int j,bool original=false){
 Clip c=b.clips[j];if(!original&&c.count>=0)return c;
 c.count=0;int beats=spanOf(b,j)/480,steps=countSteps(b.pattern,beats),dur=480*beats/steps;
 auto a=chord(b,b.pads[j]);
 for(int s=0;s<steps;s++){
 int which=pitchIndex(b.pattern,s,a.n);
 for(int k=0;k<a.n;k++)if(which<0||which==k)c.notes[c.count++]={a.v[k],s*dur,int(dur*(b.pattern==1?.48:.94)),s?78:96};
 }
 return c;
}
inline bool validClip(const Clip& c,int span){
 for(int i=0;i<c.count;i++){
 auto n=c.notes[i];if(n.k<0||n.k>127||n.t<0||n.t>=span||n.len<1||n.len>span-n.t||n.v<1||n.v>127)return false;
 for(int j=0;j<i;j++){auto m=c.notes[j];if(n.k==m.k&&n.t<m.t+m.len&&m.t<n.t+n.len)return false;}
 }
 return true;
}
inline bool changeSpan(Bank& b,int j,int beats){
 auto& c=b.clips[j];int old=spanOf(b,j);c.beats=beats;int now=spanOf(b,j);
 for(int i=0;i<c.count;i++){auto& n=c.notes[i];int end=round((n.t+n.len)*double(now)/old);n.t=round(n.t*double(now)/old);n.len=end-n.t;}
 return validClip(c,now);
}
struct Edge{int t,k,v;};
struct Score{
 Edge edges[1024];int count=0,start[9]={};
 void build(const Bank& b){
 count=0;
 for(int j=0;j<b.length;j++){
 auto c=material(b,j);start[j+1]=start[j]+spanOf(b,j);
 for(int i=0;i<c.count;i++){auto n=c.notes[i];edges[count++]={start[j]+n.t,n.k,n.v};edges[count++]={start[j]+n.t+n.len,n.k,0};}
 }
 sort(edges,edges+count,[](Edge a,Edge z){return a.t==z.t?a.v<z.v:a.t<z.t;});
 }
};
inline String identify(const Bank& b,int j){
 auto& c=b.clips[j];if(c.count<0)return label(b,b.pads[j]);if(!c.count)return "Rest";
 int mask=0,bass=128;for(int i=0;i<c.count;i++){int k=c.notes[i].k;mask|=1<<(k%12);bass=min(bass,k);}
 auto base=b.pads[j];base.shape=0;int pref=chord(b,base).v[0]%12;
 for(int a=-2;a<12;a++){
 int root=a==-2?pref:a==-1?bass%12:a;
 int bits=((mask|(mask<<12))>>root)&4095;
 if(!(bits&1))continue;
 for(auto pair:initializer_list<pair<int,const char*>>{{1,""},{129,"5"},{145,""},{137,"m"},{73,"dim"},{273,"aug"},{133,"sus2"},{161,"sus4"},{657,"6"},{649,"m6"},{1169,"7"},{1161,"m7"},{2193,"Maj7"},{2185,"mMaj7"},{1097,"m7b5"},{585,"dim7"},{149,"add9"},{141,"madd9"},{1173,"9"},{1165,"m9"},{2197,"Maj9"},{1163,"m7b9"},{1197,"m11"},{1205,"11"},{2261,"Maj9#11"},{1185,"7sus4"}})
 if(bits==pair.first)return String(keys[root])+pair.second;
 }
 return "Custom";
}
