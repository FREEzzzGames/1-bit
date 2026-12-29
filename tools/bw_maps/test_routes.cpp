#include "../../firmware/FreezzzMaps/MapsCore.h"
#include <cstdio>
#include <string>
#include <vector>
#include <fstream>
#include <cassert>
#include <iostream>
using namespace BW;
struct Host{
 FILE* f[FILE_COUNT]{};uint64_t sizes[FILE_COUNT]{};
 bool open(const std::string&folder){for(int i=0;i<FILE_COUNT;i++){f[i]=fopen((folder+"/"+filenames[i]).c_str(),"rb");if(!f[i]){perror(filenames[i]);return false;}fseek(f[i],0,SEEK_END);sizes[i]=ftell(f[i]);}return true;}
 uint64_t size(int i){return sizes[i];}
 bool readAt(int i,uint32_t offset,void* p,size_t n){return i>=0&&i<FILE_COUNT&&f[i]&&uint64_t(offset)+n<=sizes[i]&&fseek(f[i],offset,SEEK_SET)==0&&fread(p,1,n,f[i])==n;}
 ~Host(){for(auto a:f)if(a)fclose(a);}
};
int main(int argc,char**argv){
 if(argc!=2)return 1;std::string folder=argv[1];Host io;assert(io.open(folder));Meta m;assert(validatePack(io,m));
 std::ifstream test(folder+"/reference.tsv");uint32_t from,to,expected,maxVisited=0,total=0,fail=0;
 while(test>>from>>to>>expected){std::vector<Pt> pts;auto emit=[&](Pt p){pts.push_back(p);return true;};auto keep=[](){return true;};Solver<Host,decltype(emit),decltype(keep)> solver(io,m,emit,keep);auto r=solver.run(from,to,8192);
  if(r.status!=OK||r.seconds!=expected||r.points<2){std::cerr<<"FAIL "<<from<<" "<<to<<" status "<<r.status<<" "<<r.seconds<<" vs "<<expected<<" visited "<<r.visited<<" points "<<r.points<<"\n";fail++;}else if(total<8)std::cout<<"route "<<total<<" "<<r.meters<<"m "<<r.seconds<<"sec "<<r.points<<" points "<<r.visited<<" labels\n";
  total++;maxVisited=std::max(maxVisited,r.visited);
 }
 std::cout<<"Routes "<<total<<" failed "<<fail<<" max labels "<<maxVisited<<"\n";assert(total==90&&fail==0);
 Snap s,t;uint32_t d1,d2;assert(nearest(io,m,project(48.8922,8.6946),s,d1));assert(nearest(io,m,project(48.7758,9.1829),t,d2));std::cout<<"Snaps "<<d1<<"m "<<d2<<"m\n";
}
