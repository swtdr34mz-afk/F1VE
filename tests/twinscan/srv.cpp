#include "Engine.h"
#include "SyxImport.h"
#include <cstdio>
#include <iostream>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <thread>
#include <atomic>
#include <string>
#include <vector>
#include <cmath>
using namespace f5;
struct J{int idx;Program p;int note;float vel;int nh;std::vector<float>t;};
int main(int c,char**v){ std::vector<J> js; std::ifstream f(v[1]); std::string l; while(std::getline(f,l)){ std::istringstream s(l); J j; std::string raw; s>>j.idx>>raw>>j.note>>j.vel>>j.nh; std::ifstream b(raw,std::ios::binary); std::vector<uint8_t> d((std::istreambuf_iterator<char>(b)),{}); take5FromRaw(d,j.p); js.push_back(j);} 
 std::vector<float> out; size_t tot=0; std::vector<size_t> off; for(auto&j:js){off.push_back(tot);tot+=j.nh;} out.resize(tot); std::string ln; float P[96];
 while(std::getline(std::cin,ln)){ std::istringstream s(ln); int n=0; float x; while(s>>x) TN[n++]=x; std::atomic<size_t> k{0}; auto w=[&]{ size_t i; while((i=k++)<js.size()){ auto&j=js[i]; auto*E=new Engine(); E->prepare(48000); E->setVoices(5); E->setQuality(1); E->setProgram(j.p); std::vector<float> L(24000),R(24000); E->noteOn(j.note,j.vel/127); E->render(L.data(),R.data(),24000); const int a=10000,m=14000; double f0=440*std::pow(2.0,(j.note-69)/12.0);
   for(int h=1;h<=j.nh;h++){ double w=2*M_PI*f0*h/48000, cr=0,ci=0, dr=std::cos(w),di=std::sin(w), pr=std::cos(w*a),pi=std::sin(w*a),W=0; for(int q=0;q<m;q++){ double win=.42-.5*std::cos(2*M_PI*q/(m-1))+.08*std::cos(4*M_PI*q/(m-1)); double xx=.5*(L[a+q]+R[a+q])*win; cr+=xx*pr; ci-=xx*pi; W+=win; double t=pr*dr-pi*di; pi=pr*di+pi*dr; pr=t; } out[off[i]+h-1]=20*std::log10(2*std::sqrt(cr*cr+ci*ci)/W+1e-6); } delete E; } };
   std::thread t1(w),t2(w); t1.join(); t2.join(); fwrite(out.data(),4,tot,stdout); fflush(stdout);} }
