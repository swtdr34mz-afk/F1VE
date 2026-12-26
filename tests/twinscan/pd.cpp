#include "Engine.h"
#include "SyxImport.h"
#include "Params.h"
#include <cstdio>
#include <fstream>
#include <vector>
using namespace f5;
int main(int c,char**v){Program q; programInit(q); std::vector<uint8_t> d0; {std::ifstream b(v[1],std::ios::binary); d0.assign((std::istreambuf_iterator<char>(b)),{});} take5FromRaw(d0,q);
 for(int k=2;k<c;k++){ std::ifstream b(v[k],std::ios::binary); std::vector<uint8_t> d((std::istreambuf_iterator<char>(b)),{}); Program p; take5FromRaw(d,p); printf("%s:",v[k]); for(int i=0;i<NPARAM;i++) if(p.p[i]!=q.p[i]) printf(" %s=%d(%d)",PARAMS[i].id,p.p[i],q.p[i]); puts("");}}
