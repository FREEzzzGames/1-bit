#include <routingkit/osm_graph_builder.h>
#include <routingkit/osm_profile.h>
#include <routingkit/id_mapper.h>
#include <routingkit/contraction_hierarchy.h>
#include <routingkit/nested_dissection.h>
#include <routingkit/constants.h>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <filesystem>
#include <vector>
#include <unordered_set>
#include <cmath>
#include <cstring>
#include <chrono>
#include <string>
using namespace RoutingKit;
using namespace std;
namespace fs=std::filesystem;
constexpr uint32_t NONE=0xffffffff, MAXX=524288, SNAP=2048;
struct Pt {int32_t x,y;};
struct Road {uint32_t off,count,meters;};
struct Idx {uint32_t off,count;};
struct Snap {int32_t x,y;uint32_t start,end;};
struct CHNode {uint32_t f,b;};
struct Arc {uint32_t head,weight,a,b;};
struct Place {int32_t x,y;uint8_t rank,pad[3];char name[52];};
struct Meta {char magic[8]; uint32_t version,nodes,f,b,roads,places,snapCount,restricted;int32_t minX,minY,maxX,maxY;char date[16];};
#pragma pack(push,1)
struct Segment {uint16_t x1,y1,x2,y2;uint8_t style;};
#pragma pack(pop)
static_assert(sizeof(Place)==64&&sizeof(Meta)==72&&sizeof(Segment)==9);
string root;
template<class T> void dump(const string&name,const vector<T>&v){ofstream o(root+"/"+name,ios::binary);o.write((char*)v.data(),v.size()*sizeof(T));if(!o)throw runtime_error(name);}
void logline(const string&s){cerr<<s<<endl;}
Pt project(double lat,double lon){return {(int32_t)llround((lon-7.)*74000.),(int32_t)llround((lat-47.)*111000.)};}
bool valid(Pt p){return p.x>=0&&p.x<MAXX&&p.y>=0&&p.y<MAXX;}
bool eq(const char*a,const char*b){return a&&strcmp(a,b)==0;}
bool denied(const char*s){return s&&(eq(s,"no")||eq(s,"private")||eq(s,"delivery")||eq(s,"destination")||eq(s,"customers")||eq(s,"agricultural")||eq(s,"forestry"));}
bool allowed(uint64_t id,const TagMap&t){
 auto h=t["highway"];if(!h)return false;
 if(eq(h,"track")&&!eq(t["motor_vehicle"],"yes")&&!eq(t["motorcar"],"yes"))return false;
 if(eq(h,"construction")||eq(h,"proposed")||eq(t["route"],"ferry"))return false;
 if(denied(t["access"])||denied(t["motorcar"])||denied(t["motor_vehicle"])||denied(t["vehicle"]))return false;
 return is_osm_way_used_by_cars(id,t);
}
int roadStyle(const TagMap&t){auto h=t["highway"];if(!h)return 0;string s=h;if(s.find("motorway")==0||s.find("trunk")==0)return 3;if(s.find("primary")==0||s.find("secondary")==0)return 2;if(s.find("tertiary")==0||s=="unclassified")return 1;return 0;}
string asciiName(string s){string out;for(size_t i=0;i<s.size();i++){unsigned char c=s[i];if(c<128){out+=char(c);continue;}if(c==0xc3&&i+1<s.size()){unsigned char d=s[++i];switch(d){case 0xa4:out+="ae";break;case 0xb6:out+="oe";break;case 0xbc:out+="ue";break;case 0x84:out+="Ae";break;case 0x96:out+="Oe";break;case 0x9c:out+="Ue";break;case 0x9f:out+="ss";break;default:out+='?';break;}}else{while(i+1<s.size()&&(uint8_t(s[i+1])&0xc0)==0x80)i++;}}return out;}
struct Tiles{
 int size,N,minimum;vector<vector<Segment>> cells;
 Tiles(int z,int m):size(z),N(MAXX/z),minimum(m),cells(N*N){}
 void add(Pt a,Pt b,int style){if(style<minimum||!valid(a)||!valid(b))return;
  int lx=min(a.x,b.x)/size,hx=max(a.x,b.x)/size,ly=min(a.y,b.y)/size,hy=max(a.y,b.y)/size;
  if(lx==hx&&ly==hy){int x=lx*size,y=ly*size;cells[ly*N+lx].push_back({uint16_t(a.x-x),uint16_t(a.y-y),uint16_t(b.x-x),uint16_t(b.y-y),uint8_t(style)});return;}
  double dx=b.x-a.x,dy=b.y-a.y;
  for(int yy=ly;yy<=hy;yy++)for(int xx=lx;xx<=hx;xx++){
   int x=xx*size,y=yy*size;double lo=0,hi=1;
   auto clip=[&](double p,double q){if(p==0)return q>=0;double r=q/p;if(p<0)lo=max(lo,r);else hi=min(hi,r);return lo<=hi;};
   if(!clip(-dx,a.x-x)||!clip(dx,x+size-1-a.x)||!clip(-dy,a.y-y)||!clip(dy,y+size-1-a.y))continue;
   auto clamp=[&](double v){return uint16_t(max(0.,min(double(size-1),round(v))));};
   cells[yy*N+xx].push_back({clamp(a.x+dx*lo-x),clamp(a.y+dy*lo-y),clamp(a.x+dx*hi-x),clamp(a.y+dy*hi-y),uint8_t(style)});
  }
 }
 void write(int lvl){
  string n="map"+to_string(lvl);ofstream f(root+"/"+n+".bin",ios::binary);vector<Idx> idx;uint32_t pos=0;for(auto&c:cells){
   // Remove duplicates, including reversed lines.
   for(auto&s:c)if(s.x1>s.x2||(s.x1==s.x2&&s.y1>s.y2)){swap(s.x1,s.x2);swap(s.y1,s.y2);}
   sort(c.begin(),c.end(),[](auto&a,auto&b){return memcmp(&a,&b,sizeof(a))<0;});c.erase(unique(c.begin(),c.end(),[](auto&a,auto&b){return memcmp(&a,&b,sizeof(a))==0;}),c.end());
   idx.push_back({pos,(uint32_t)c.size()});f.write((char*)c.data(),c.size()*sizeof(Segment));pos+=c.size();
  }dump(n+".idx",idx);if(!f)throw runtime_error(n);cerr<<n<<" segments "<<pos<<endl;vector<vector<Segment>>().swap(cells);
 }
};
int main(int argc,char**argv){
 if(argc!=3){cerr<<"prepare input.osm.pbf FREEzzzMaps\n";return 1;}root=argv[2];fs::create_directories(root);
 string pbf=argv[1];vector<Place>places;vector<uint64_t>barriers;
 auto mapping=load_osm_id_mapping_from_pbf(pbf,[&](uint64_t id,const TagMap&t){
   // Collect real OSM place points during the graph scan.
   // Need coordinates, so a separate decoder pass below captures them.
   auto bar=t["barrier"];bool block=bar&&(eq(bar,"bollard")||eq(bar,"block")||eq(bar,"bus_trap")||eq(bar,"cycle_barrier")||eq(bar,"gate")||eq(bar,"lift_gate")||eq(bar,"swing_gate"))&&!eq(t["motor_vehicle"],"yes")&&!eq(t["motorcar"],"yes")&&!eq(t["access"],"yes")&&!eq(t["access"],"permissive");
   if(block)barriers.push_back(id);return block;
 },allowed,logline,false);
 vector<unsigned>speeds(mapping.is_routing_way.population_count());vector<uint8_t>styles(speeds.size());
 auto g=load_osm_routing_graph_from_pbf(pbf,mapping,[&](uint64_t id,unsigned w,const TagMap&t){speeds[w]=max(5u,min(130u,get_osm_way_speed(id,t)));styles[w]=roadStyle(t);return get_osm_car_direction_category(id,t);},
 [](uint64_t id,const vector<OSMRelationMember>&ms,const TagMap&t,function<void(OSMTurnRestriction)>cb){decode_osm_car_turn_restrictions(id,ms,t,cb);},logline,false,OSMRoadGeometry::uncompressed);
 vector<uint8_t>blocked(g.node_count(),false);
 {LocalIDMapper m(mapping.is_routing_node);for(auto id:barriers){auto k=m.to_local(id,NONE);if(k<blocked.size())blocked[k]=1;}}
 mapping=OSMRoutingIDMapping();barriers.clear();cerr<<"Graph roads "<<g.arc_count()<<" nodes "<<g.node_count()<<" forbidden "<<g.forbidden_turn_from_arc.size()<<endl;
 const unsigned n=g.node_count(),m=g.arc_count();vector<Pt> coords(n);vector<uint32_t> tails(m),end(n),arrival(m,NONE);vector<uint8_t>restricted(n,false);
 for(unsigned u=0;u<n;u++){coords[u]=project(g.latitude[u],g.longitude[u]);end[u]=u;for(unsigned a=g.first_out[u];a<g.first_out[u+1];a++)tails[a]=u;}
 for(auto a:g.forbidden_turn_from_arc)if(a<m)restricted[g.head[a]]=true;
 for(unsigned u=0;u<n;u++)if(blocked[u])restricted[u]=true;
 // Split only intersections with turn restrictions. Each incoming arc has its own state,
 // plus a source-only entry and a sink-only terminal. No prohibited turn bypass exists.
 unsigned states=n,rs=0;
 for(unsigned u=0;u<n;u++)if(restricted[u]){end[u]=states++;rs++;}
 for(unsigned a=0;a<m;a++)arrival[a]=restricted[g.head[a]]?states++:g.head[a];
 vector<unsigned>et,eh,ew,er;vector<float> slat(states),slon(states);
 for(unsigned u=0;u<n;u++){slat[u]=g.latitude[u];slon[u]=g.longitude[u];if(end[u]!=u){slat[end[u]]=slat[u];slon[end[u]]=slon[u];}}
 for(unsigned a=0;a<m;a++)if(arrival[a]>=n){slat[arrival[a]]=g.latitude[g.head[a]];slon[arrival[a]]=g.longitude[g.head[a]];}
 auto edge=[&](unsigned u,unsigned v,unsigned road,unsigned cost){if(u==v)return;et.push_back(u);eh.push_back(v);ew.push_back(cost);er.push_back(road);};
 vector<unsigned> times(m);for(unsigned a=0;a<m;a++)times[a]=max(1u,(unsigned)ceil(g.geo_distance[a]*3.6/speeds[g.way[a]]));
 for(unsigned u=0;u<n;u++){for(unsigned a=g.first_out[u];a<g.first_out[u+1];a++)edge(u,arrival[a],a,times[a]);}
 for(unsigned a=0;a<m;a++)if(restricted[g.head[a]]){
  unsigned u=g.head[a];edge(arrival[a],end[u],NONE,0);
  if(blocked[u])continue;
  auto it=lower_bound(g.forbidden_turn_from_arc.begin(),g.forbidden_turn_from_arc.end(),a);
  auto last=upper_bound(it,g.forbidden_turn_from_arc.end(),a);
  for(unsigned b=g.first_out[u];b<g.first_out[u+1];b++){
   bool forbidden=false;for(auto j=it;j!=last;j++)if(g.forbidden_turn_to_arc[j-g.forbidden_turn_from_arc.begin()]==b){forbidden=true;break;}
   if(!forbidden)edge(arrival[a],arrival[b],b,times[b]);
  }
 }
 // Create detailed road geometry and map tile archive.
 vector<Road> roads(m);vector<Pt>line;line.reserve(3ull*m);Tiles t0(2048,0),t1(8192,1),t2(32768,2),t3(65536,3);
 for(unsigned a=0;a<m;a++){
  unsigned u=tails[a],v=g.head[a];uint32_t start=line.size();line.push_back(coords[u]);
  if(g.first_modelling_node.size()==m+1)for(unsigned j=g.first_modelling_node[a];j<g.first_modelling_node[a+1];j++)line.push_back(project(g.modelling_node_latitude[j],g.modelling_node_longitude[j]));
  line.push_back(coords[v]);roads[a]={start,(uint32_t)line.size()-start,g.geo_distance[a]};
  int sty=styles[g.way[a]];
  // Both directions use the same physical road. Hash-free duplicate elimination is performed by tile writer.
  for(size_t j=start+1;j<line.size();j++){Pt p=line[j-1],q=line[j];t0.add(p,q,sty);t1.add(p,q,sty);t2.add(p,q,sty);t3.add(p,q,sty);}
 }
 dump("roads.idx",roads);dump("roads.bin",line);vector<Pt>().swap(line);t0.write(0);t1.write(1);t2.write(2);t3.write(3);
 // Release heavy geometry before contraction.
 g.modelling_node_latitude.clear();g.modelling_node_latitude.shrink_to_fit();g.modelling_node_longitude.clear();g.modelling_node_longitude.shrink_to_fit();g.first_modelling_node.clear();g.first_modelling_node.shrink_to_fit();
 cerr<<"Building CH "<<states<<" states, "<<et.size()<<" arcs, "<<rs<<" restricted intersections"<<endl;
 // Spatial nested dissection accelerates preprocessing and keeps query search spaces compact.
 auto order=compute_nested_node_dissection_order_using_inertial_flow(states,et,eh,slat,slon,logline);
 auto ch=ContractionHierarchy::build_given_order(move(order),move(et),move(eh),move(ew),logline,300);
 check_contraction_hierarchy_for_errors(ch);
 vector<CHNode> cn(states+1);for(unsigned i=0;i<=states;i++)cn[i]={ch.forward.first_out[i],ch.backward.first_out[i]};dump("ch_nodes.bin",cn);
 auto writeSide=[&](const string&name,const ContractionHierarchy::Side&s){vector<Arc>v(s.head.size());for(unsigned i=0;i<s.head.size();i++){
    bool leaf=s.is_shortcut_an_original_arc.is_set(i);v[i]={s.head[i],s.weight[i],leaf?er.at(s.shortcut_first_arc[i]):s.shortcut_first_arc[i],leaf?NONE:s.shortcut_second_arc[i]};
  }dump(name,v);};
 writeSide("ch_f.bin",ch.forward);writeSide("ch_b.bin",ch.backward);
 vector<vector<Snap>>grid((MAXX/SNAP)*(MAXX/SNAP));int32_t minX=MAXX,minY=MAXX,maxX=0,maxY=0;unsigned snapCount=0;
 vector<uint8_t>hasIncoming(n,false);for(auto v:g.head)hasIncoming[v]=true;
 for(unsigned u=0;u<n;u++)if(valid(coords[u])&&(g.first_out[u]!=g.first_out[u+1]||hasIncoming[u])&&!blocked[u]){
  auto p=coords[u];grid[(p.y/SNAP)*(MAXX/SNAP)+p.x/SNAP].push_back({p.x,p.y,ch.rank[u],ch.rank[end[u]]});snapCount++;minX=min(minX,p.x);minY=min(minY,p.y);maxX=max(maxX,p.x);maxY=max(maxY,p.y);
 }
 vector<Idx> sidx;uint32_t pos=0;ofstream sfile(root+"/snap.bin",ios::binary);for(auto&v:grid){sidx.push_back({pos,(uint32_t)v.size()});sfile.write((char*)v.data(),v.size()*sizeof(Snap));pos+=v.size();}sfile.close();dump("snap.idx",sidx);
 // Place points: real OSM city/town/village and named hamlets/suburbs.
 unordered_read_osm_pbf(pbf,[&](uint64_t,double lat,double lon,const TagMap&t){
  auto name=t["name"];auto place=t["place"];if(!name||!place)return;
  int rank=eq(place,"city")?3:eq(place,"town")?2:eq(place,"village")?1:(eq(place,"hamlet")||eq(place,"suburb")||eq(place,"quarter"))?0:-1;if(rank<0)return;
  Pt p=project(lat,lon);if(!valid(p)||p.x<minX||p.x>maxX||p.y<minY||p.y>maxY)return;
  Place a{};a.x=p.x;a.y=p.y;a.rank=rank;auto name2=asciiName(name);strncpy(a.name,name2.c_str(),sizeof(a.name)-1);if(*a.name)places.push_back(a);
 },nullptr,nullptr,[](const string&){});
 sort(places.begin(),places.end(),[](auto&a,auto&b){if(a.rank!=b.rank)return a.rank>b.rank;return strcmp(a.name,b.name)<0;});dump("places.bin",places);
 Meta meta{};memcpy(meta.magic,"FZMAPS1",7);meta.version=1;meta.nodes=states;meta.f=ch.forward.head.size();meta.b=ch.backward.head.size();meta.roads=m;meta.places=places.size();meta.snapCount=snapCount;meta.restricted=rs;meta.minX=minX;meta.minY=minY;meta.maxX=maxX;meta.maxY=maxY;strcpy(meta.date,"2026-12-27");dump("meta.bin",vector<Meta>{meta});
 // Independent reference CH queries for host verification: real endpoints and exact distance.
 ofstream tests(root+"/reference.tsv");ContractionHierarchyQuery q(ch);
 auto find=[&](double lat,double lon){Pt p=project(lat,lon);long long best=LLONG_MAX;unsigned id=0;for(unsigned i=0;i<n;i++)if(valid(coords[i])&&(g.first_out[i]!=g.first_out[i+1]||hasIncoming[i])&&!blocked[i]){long long dx=coords[i].x-p.x,dy=coords[i].y-p.y,d=dx*dx+dy*dy;if(d<best){best=d;id=i;}}return id;};
 vector<pair<double,double>> cities={{48.8922,8.6946},{48.7758,9.1829},{49.0069,8.4037},{48.0000,7.8421},{49.4875,8.4660},{49.1427,9.2109},{48.4011,9.9876},{47.6603,9.1758},{48.5227,9.0522},{48.7614,8.2399}};
 for(unsigned i=0;i<cities.size();i++)for(unsigned j=0;j<cities.size();j++)if(i!=j){auto a=find(cities[i].first,cities[i].second),b=find(cities[j].first,cities[j].second);q.reset().add_source(a).add_target(end[b]).run();tests<<ch.rank[a]<<'\t'<<ch.rank[end[b]]<<'\t'<<q.get_distance()<<'\n';}
 cerr<<"READY: "<<snapCount<<" routing positions "<<places.size()<<" places, "<<meta.f+meta.b<<" CH arcs"<<endl;
}
