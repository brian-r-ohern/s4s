// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/geojson.hpp"
#include "stanag4607/dwell.hpp"
#include "stanag4607/segments.hpp"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <limits>
#include <map>
#include <set>
#include <sstream>

namespace stanag4607 { namespace {
constexpr double EARTH=6371008.8, PI=3.14159265358979323846;
struct Date{int y,m,d;}; struct Point{double lat,lon;};
long long days(int y,unsigned m,unsigned d){y-=m<=2;int e=(y>=0?y:y-399)/400;unsigned yo=y-e*400;int mp=(int)m+(m>2?-3:9);unsigned doy=(153*mp+2)/5+d-1;unsigned doe=yo*365+yo/4-yo/100+doy;return (long long)e*146097+doe-719468;}
double rad(double x){return x*PI/180.0;} double deg(double x){return x*180.0/PI;}
double lon(double x){double v=std::fmod(x+180.0,360.0);if(v<0)v+=360.0;v-=180.0;return v==-180.0&&x>0?180.0:v;}
std::string esc(const std::string&s){std::ostringstream o;for(unsigned char c:s){switch(c){case'"':o<<"\\\"";break;case'\\':o<<"\\\\";break;case'\b':o<<"\\b";break;case'\f':o<<"\\f";break;case'\n':o<<"\\n";break;case'\r':o<<"\\r";break;case'\t':o<<"\\t";break;default:if(c<0x20)o<<"\\u"<<std::hex<<std::setw(4)<<std::setfill('0')<<(int)c<<std::dec;else o<<(char)c;}}return o.str();}
std::string num(double v){std::ostringstream o;o<<std::fixed<<std::setprecision(10)<<v;auto s=o.str();while(s.size()>1&&s.back()=='0')s.pop_back();if(s.back()=='.')s.pop_back();return s;}
std::string iso(std::optional<long long> ms){if(!ms)return"null";long long sec=*ms/1000,rem=*ms%1000;if(rem<0){rem+=1000;--sec;}std::time_t t=(std::time_t)sec;std::tm tm{};
#ifdef _WIN32
gmtime_s(&tm,&t);
#else
gmtime_r(&t,&tm);
#endif
char b[32];std::strftime(b,sizeof(b),"%Y-%m-%dT%H:%M:%S",&tm);std::ostringstream o;o<<'"'<<b<<'.'<<std::setw(3)<<std::setfill('0')<<rem<<"Z\"";return o.str();}
std::optional<std::pair<double,double>> target_pos(const TargetReport&t,const DwellSegment&d){if(t.latitude_deg&&t.longitude_deg)return{{*t.latitude_deg,lon(*t.longitude_deg)}};if(t.delta_latitude&&t.delta_longitude&&d.latitude_scale_deg&&d.longitude_scale_deg&&d.dwell_area_center_latitude_deg&&d.dwell_area_center_longitude_deg)return{{*d.dwell_area_center_latitude_deg+*t.delta_latitude**d.latitude_scale_deg,lon(*d.dwell_area_center_longitude_deg+*t.delta_longitude**d.longitude_scale_deg)}};return{};}
std::pair<double,double> bearing_range(Point a,Point b){double p1=rad(a.lat),p2=rad(b.lat),dl=rad(b.lon-a.lon);double y=sin(dl)*cos(p2),x=cos(p1)*sin(p2)-sin(p1)*cos(p2)*cos(dl);double br=fmod(deg(atan2(y,x))+360.0,360.0);double h=pow(sin((p2-p1)/2),2)+cos(p1)*cos(p2)*pow(sin(dl/2),2);return{br,2*EARTH*asin(std::min(1.0,sqrt(h)))};}
Point destination(Point o,double bearing,double distance){double p1=rad(o.lat),l1=rad(o.lon),b=rad(bearing),ad=distance/EARTH;double p2=asin(sin(p1)*cos(ad)+cos(p1)*sin(ad)*cos(b));double l2=l1+atan2(sin(b)*sin(ad)*cos(p1),cos(ad)-sin(p1)*sin(p2));return{deg(p2),lon(deg(l2))};}
std::optional<std::vector<Point>> wedge(const DwellSegment&d){if(!d.sensor_latitude_deg||!d.sensor_longitude_deg||!d.dwell_area_center_latitude_deg||!d.dwell_area_center_longitude_deg||!d.dwell_area_range_half_extent_km||!d.dwell_area_angle_half_extent_deg)return{};Point s{*d.sensor_latitude_deg,lon(*d.sensor_longitude_deg)},c{*d.dwell_area_center_latitude_deg,lon(*d.dwell_area_center_longitude_deg)};auto[br,r]=bearing_range(s,c);double hr=std::max(0.0,*d.dwell_area_range_half_extent_km*1000.0),n=std::max(0.0,r-hr),f=r+hr,a=std::max(0.0,*d.dwell_area_angle_half_extent_deg);std::vector<Point>q{destination(s,br-a,n),destination(s,br-a,f),destination(s,br+a,f),destination(s,br+a,n)};q.push_back(q.front());return q;}
std::string coords(const std::vector<Point>&p){std::ostringstream o;o<<'[';for(size_t i=0;i<p.size();++i){if(i)o<<',';o<<'['<<num(p[i].lon)<<','<<num(p[i].lat)<<']';}o<<']';return o.str();}
std::map<std::pair<std::string,uint32_t>,Date> dates(const std::vector<Packet>&ps){std::map<std::pair<std::string,uint32_t>,Date>r;for(const auto&p:ps)if(p.header.framing_family=="legacy")for(const auto&s:p.segments)if(s.header.segment_type_wire_value()==1)try{auto m=decode_mission_segment(s.payload,false,false);if(m.reference_year&&m.reference_month&&m.reference_day)r[{p.header.platform_id,p.header.mission_id}]={*m.reference_year,*m.reference_month,*m.reference_day};}catch(...){ }return r;}
std::optional<long long> timestamp(const Packet&p,std::optional<uint32_t> ms,const std::map<std::pair<std::string,uint32_t>,Date>&ds){if(p.header.framing_family=="edition-b"&&p.header.reference_year&&p.header.reference_month&&p.header.reference_day)return days(*p.header.reference_year,*p.header.reference_month,*p.header.reference_day)*86400000LL+(ms?*ms:p.header.timestamp_ms.value_or(0));auto it=ds.find({p.header.platform_id,p.header.mission_id});if(it!=ds.end()&&ms)return days(it->second.y,it->second.m,it->second.d)*86400000LL+*ms;return{};}
}

std::string filtered_geojson(const std::vector<Packet>&ps,const std::string&input,std::optional<long long>start,std::optional<long long>end,GeoJsonStats*sp){GeoJsonStats st;auto ds=dates(ps);std::string file=std::filesystem::path(input).filename().string();struct Job{uint32_t id;std::vector<Point>ring;};std::map<std::string,Job>jobs;std::map<std::pair<std::string,uint32_t>,std::vector<std::pair<std::optional<long long>,Point>>>nav;std::vector<std::pair<std::optional<long long>,std::vector<Point>>>dwells;std::vector<std::pair<std::optional<long long>,Point>>dets;std::set<uint32_t>active;std::vector<long long>alltimes;
for(const auto&p:ps){bool eb=p.header.framing_family=="edition-b"||(!p.header.version_id.empty()&&p.header.version_id[0]=='5');for(const auto&s:p.segments){int t=s.header.segment_type_wire_value();try{if(t==5){auto j=decode_job_definition_segment(s.payload,eb,false);if(j.bounding_area.size()<3){++st.omitted_missing_geometry;continue;}Job x;x.id=j.job_id.value_or(p.header.job_id);for(auto[a,b]:j.bounding_area)x.ring.push_back({a,lon(b)});x.ring.push_back(x.ring.front());std::ostringstream k;k<<x.id<<':'<<coords(x.ring);jobs[k.str()]=x;}else if((t==9&&eb)||(t==13&&!eb)){auto l=decode_platform_location_segment(s.payload,eb,false);auto ts=timestamp(p,l.location_time_ms,ds);if((start&&(!ts||*ts<*start))||(end&&(!ts||*ts>*end)))continue;if(l.latitude_deg<-90||l.latitude_deg>90){++st.omitted_missing_geometry;continue;}nav[{p.header.platform_id,p.header.mission_id}].push_back({ts,{l.latitude_deg,lon(l.longitude_deg)}});++st.nav_points;active.insert(p.header.job_id);if(ts)alltimes.push_back(*ts);}else if(t==2){auto d=decode_dwell_segment(s.payload,false,p.header.version_id,p.header.framing_family);auto ts=timestamp(p,d.dwell_time_ms,ds);if((start&&(!ts||*ts<*start))||(end&&(!ts||*ts>*end)))continue;auto w=wedge(d);if(w)dwells.push_back({ts,*w});else++st.omitted_missing_geometry;active.insert(p.header.job_id);if(ts)alltimes.push_back(*ts);for(const auto&tr:d.target_reports){auto q=target_pos(tr,d);if(!q||q->first<-90||q->first>90){++st.omitted_missing_geometry;continue;}dets.push_back({ts,{q->first,q->second}});}}}catch(...){++st.omitted_missing_geometry;}}}
std::optional<long long>fs,fe;if(!alltimes.empty()){fs=*std::min_element(alltimes.begin(),alltimes.end());fe=*std::max_element(alltimes.begin(),alltimes.end());}std::vector<std::string>features;
for(const auto&[k,j]:jobs){if(!active.empty()&&!active.count(j.id))continue;std::ostringstream o;o<<"{\"type\":\"Feature\",\"properties\":{\"feature_type\":\"job\",\"filename\":\""<<esc(file)<<"\",\"start_time\":"<<iso(fs)<<",\"stop_time\":"<<iso(fe)<<",\"job_id\":"<<j.id<<"},\"geometry\":{\"type\":\"Polygon\",\"coordinates\":["<<coords(j.ring)<<"]}}";features.push_back(o.str());++st.jobs;}
for(auto&[key,v]:nav){std::sort(v.begin(),v.end(),[](auto&a,auto&b){return a.first.value_or(std::numeric_limits<long long>::min())<b.first.value_or(std::numeric_limits<long long>::min());});if(v.size()<2){st.omitted_missing_geometry+=v.size();continue;}std::vector<Point>q;for(auto&x:v)q.push_back(x.second);std::ostringstream o;o<<"{\"type\":\"Feature\",\"properties\":{\"feature_type\":\"nav\",\"platform_id\":\""<<esc(key.first)<<"\",\"mission_id\":"<<key.second<<",\"start_time\":"<<iso(v.front().first)<<",\"stop_time\":"<<iso(v.back().first)<<"},\"geometry\":{\"type\":\"LineString\",\"coordinates\":"<<coords(q)<<"}}";features.push_back(o.str());++st.nav_tracks;}
for(auto&x:dwells){std::ostringstream o;o<<"{\"type\":\"Feature\",\"properties\":{\"feature_type\":\"dwell\",\"filename\":\""<<esc(file)<<"\",\"timestamp\":"<<iso(x.first)<<"},\"geometry\":{\"type\":\"Polygon\",\"coordinates\":["<<coords(x.second)<<"]}}";features.push_back(o.str());++st.dwells;}
for(auto&x:dets){std::ostringstream o;o<<"{\"type\":\"Feature\",\"properties\":{\"feature_type\":\"detection\",\"filename\":\""<<esc(file)<<"\",\"timestamp\":"<<iso(x.first)<<"},\"geometry\":{\"type\":\"Point\",\"coordinates\":["<<num(x.second.lon)<<','<<num(x.second.lat)<<"]}}";features.push_back(o.str());++st.detections;}
std::ostringstream out;out<<"{\"type\":\"FeatureCollection\",\"features\":[";for(size_t i=0;i<features.size();++i){if(i)out<<',';out<<features[i];}out<<"]}\n";if(sp)*sp=st;return out.str();}
}
