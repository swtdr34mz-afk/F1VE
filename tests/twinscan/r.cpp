#include "Engine.h"
#include "SyxImport.h"
#include "Params.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
using namespace f5;
// jobs file: idx rawfile hold tail vel n1,n2..  [param=value]...
int main(int c,char**v){
#ifdef TUNE
 std::ifstream tf(getenv("TNF")?getenv("TNF"):"/tmp/w/tn.txt"); for(int i=0;i<96&&tf>>TN[i];i++);
#endif
 std::ifstream f(v[1]); std::string l; while(std::getline(f,l)){ std::istringstream s(l); int idx; std::string raw,ns,kv; double hold,tail,vel; s>>idx>>raw>>hold>>tail>>vel>>ns;
 Program p; std::ifstream b(raw,std::ios::binary); std::vector<uint8_t> d((std::istreambuf_iterator<char>(b)),{}); if(raw=="-") programInit(p); else if(!take5FromRaw(d,p)) {printf("bad %d\n",idx); continue;}
 while(s>>kv){ auto e=kv.find('='); std::string k=kv.substr(0,e); float x=atof(kv.c_str()+e+1); for(int i=0;i<NPARAM;i++) if(k==PARAMS[i].id) p.p[i]=(int16_t)x; }
 static Engine* E; delete E; E=new Engine(); E->prepare(48000); E->setVoices(5); E->setQuality(1); E->setProgram(p);
 std::vector<float> L(48000),R(48000); E->render(L.data(),R.data(),4800); std::vector<float> o; std::istringstream n(ns); std::string t; std::vector<int> N; while(std::getline(n,t,',')) N.push_back(atoi(t.c_str())); for(int x:N) E->noteOn(x,vel/127);
 auto rn=[&](double s){ size_t k=s*48000; while(k){ int m=k>4800?4800:k; E->render(L.data(),R.data(),m); for(int i=0;i<m;i++) o.push_back(.5f*(L[i]+R[i])); k-=m; } };
 rn(hold); for(int x:N) E->noteOff(x); rn(tail); FILE*q=fopen((std::string(v[2])+"/"+std::to_string(idx)+".f32").c_str(),"wb"); fwrite(o.data(),4,o.size(),q); fclose(q);} }
