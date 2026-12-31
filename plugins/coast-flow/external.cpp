#include "Engine.h"
#include "MaxTempo.h"
#include "ext.h"
#include "ext_obex.h"
#include "z_dsp.h"
struct State{
 flow::Engine e;
 std::atomic<double> settings[flow::N],hostTempo{120},meter{4},pos{0};
 std::atomic<int> midi{-1};
 std::atomic<bool> playing{false},fire{false},updated{false};
 State(){for(int i=0;i<flow::N;i++)settings[i]=flow::spec[i].def;}
};
struct Object{t_pxobject ob;State* s;};
static t_class* cls;
static void perform(Object* o,t_object*,double** in,long,double** out,long,long n,long,void*){
 auto& s=*o->s;auto& e=s.e;
 for(int i=0;i<flow::N;i++)e.p[i]=s.settings[i].load();
 double pos=s.updated.exchange(false)?s.pos.load():NAN;
 const double bpm=flow::maxTempo(s.hostTempo.load(),e.sr,e.bpm);
 if(std::abs(pos-e.clock)<n*1.6*bpm/(60*e.sr))pos=NAN;
 e.begin(bpm,s.meter,s.playing,pos);
 int note=s.midi.exchange(-1);if(note>=0)e.midi(note/128,(note%128)/127.);
 if(s.fire.exchange(false))e.trigger();
 for(int i=0;i<n;i++){
  double a=in[0][i],b=in[1][i];e.tick(a,b,std::abs(in[2][i]));
  out[0][i]=a;out[1][i]=b;out[2][i]=e.env;out[3][i]=e.bpm;
 }
}
static void dsp(Object* o,t_object* chain,short*,double sr,long,long){
 o->s->e.prepare(sr);object_method(chain,gensym("dsp_add64"),o,perform,0,nullptr);
}
static void receive(Object* o,t_symbol* sym,long n,t_atom* a){
 auto& s=*o->s;
 if(sym==gensym("strike")){s.fire=true;return;}
 if(n<1)return;
 double x=atom_getfloat(a);
 if(sym==gensym("setting")&&n==2){
  int i=int(x);if(i<0||i>=flow::N)return;
  auto b=flow::spec[i];double value=atom_getfloat(a+1);
  if(!std::isfinite(value))return;
  if(*b.options||i==flow::steps)value=std::round(value);
  double hi=i==flow::filter?7.:b.hi;
  if(i==flow::span||i==flow::every||i==flow::base)hi+=7;
  s.settings[i]=std::clamp(value,b.lo,hi);
 }else if(sym==gensym("play"))s.playing=x!=0;
 else if(sym==gensym("hosttempo")&&x>0)s.hostTempo=x;
 else if(sym==gensym("position")){s.pos=x;s.updated=true;}
 else if(sym==gensym("signature")&&n==2&&atom_getfloat(a+1)>0)s.meter=x*4/atom_getfloat(a+1);
 else if(sym==gensym("note")&&n>=2&&atom_getlong(a+1)>0)s.midi=int(x)*128+int(atom_getlong(a+1));
}
static void dispose(Object* o){dsp_free(&o->ob);delete o->s;}
static void* create(){
 auto* o=(Object*)object_alloc(cls);if(!o)return nullptr;
 o->s=new State;dsp_setup(&o->ob,3);o->ob.z_misc|=Z_NO_INPLACE;
 for(int i=0;i<4;i++)outlet_new(o,"signal");return o;
}
extern "C" void C74_EXPORT ext_main(void*){
 cls=class_new("plcoastflow4~",(method)create,(method)dispose,sizeof(Object),nullptr,0);
 class_addmethod(cls,(method)dsp,"dsp64",A_CANT,0);
 for(auto name:{"play","hosttempo","position","signature","note","setting","strike"})class_addmethod(cls,(method)receive,name,A_GIMME,0);
 class_dspinit(cls);class_register(CLASS_BOX,cls);
}
