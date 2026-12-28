// mk OLD NEW OUT : the pieces and differences, not yet packed
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <unordered_map>
#include <vector>
using B=std::vector<uint8_t>;static B rd(const char*p){std::ifstream f(p,std::ios::binary);return B(std::istreambuf_iterator<char>(f),{});}
int main(int,char**v){B a=rd(v[1]),b=rd(v[2]);std::unordered_map<uint64_t,uint32_t> at;at.reserve(a.size()/2);
 auto h=[](const uint8_t*p){uint64_t x,y;memcpy(&x,p,8);memcpy(&y,p+8,8);return (x*0x9E3779B97F4A7C15ull)^(y*0xC2B2AE3D27D4EB4Full);};
 for(size_t i=0;i+16<=a.size();i+=4)at.emplace(h(&a[i]),uint32_t(i));
 auto score=[&](size_t n,int64_t d,int len){int s=0;for(int k=0;k<len&&n+k<b.size();k++){int64_t o=int64_t(n)+k+d;s+=o>=0&&o<int64_t(a.size())&&a[o]==b[n+k];}return s;};
 std::vector<std::pair<uint32_t,int64_t>> pc;int64_t d=0;std::vector<int64_t> recent{0};
 for(size_t i=0;i<b.size();i+=4){int s=score(i,d,96);if(s<80){int64_t best=d;int bs=s+6;auto t=[&](int64_t q){int c=score(i,q,96);if(c>bs)bs=c,best=q;};for(auto r:recent)t(r);for(int k=0;k<48;k+=4)if(i+k+16<=b.size()){auto f=at.find(h(&b[i+k]));if(f!=at.end())t(int64_t(f->second)-int64_t(i+k));}
   if(best!=d||pc.empty()){d=best;recent.insert(recent.begin(),d);if(recent.size()>24)recent.pop_back();}}
  uint32_t n=std::min<size_t>(4,b.size()-i);int64_t o=int64_t(i)+d;if(o<0||o+n>int64_t(a.size())){d=0;o=i;if(o+n>int64_t(a.size())){puts("range");return 1;}}
  if(!pc.empty()&&pc.back().second+pc.back().first==o)pc.back().first+=n;else pc.push_back({n,o});}
 B r;auto w=[&](uint32_t x){for(int k=0;k<4;k++)r.push_back(uint8_t(x>>8*k));};w(b.size());w(pc.size());for(auto&p:pc)w(p.first),w(uint32_t(p.second));size_t i=0,nz=0;for(auto&p:pc)for(uint32_t k=0;k<p.first;k++,i++){r.push_back(uint8_t(b[i]-a[p.second+k]));nz+=r.back()!=0;}
 std::ofstream(v[3],std::ios::binary).write((char*)r.data(),r.size());printf("pieces %zu, bytes that differ %zu of %zu\n",pc.size(),nz,b.size());}
