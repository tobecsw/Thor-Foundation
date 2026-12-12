#pragma once
// Thor Foundation algorithm selector v1: official cuBLASLt only.
// Linux C++17; caller owns descriptors, buffers, stream and GPU scheduling.
// v1 scope: single-batch, default epilogue, host scalars, beta=0.
// Tune on dedicated scratch, never inside CUDA graph capture.
#include <cuda_runtime.h>
#include <cublasLt.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <unistd.h>
#include <sys/stat.h>
namespace thor_foundation {
inline void lt(cublasStatus_t s){if(s!=CUBLAS_STATUS_SUCCESS)throw std::runtime_error("cuBLASLt status "+std::to_string(int(s)));}
inline void ck(cudaError_t s){if(s!=cudaSuccess)throw std::runtime_error(cudaGetErrorString(s));}
inline std::string hex(const void*p,size_t n){auto a=static_cast<const unsigned char*>(p);std::ostringstream s;s<<std::hex<<std::setfill('0');for(size_t i=0;i<n;i++)s<<std::setw(2)<<unsigned(a[i]);return s.str();}
inline std::string fingerprint(const cublasLtMatmulAlgo_t& a){
 std::string s;
 for(int i=0;i<=8;i++){
  std::array<unsigned char,16> v{};size_t n=0;
  auto rc=cublasLtMatmulAlgoConfigGetAttribute(&a,static_cast<cublasLtMatmulAlgoConfigAttributes_t>(i),v.data(),i>=7?2:4,&n);
  if(rc!=CUBLAS_STATUS_SUCCESS||n==0||n>v.size())return {};
  s+=std::to_string(i)+":"+hex(v.data(),n)+";";
 }return s;
}
inline uint32_t alignment(const void*p){if(!p)return 0;uintptr_t a=reinterpret_cast<uintptr_t>(p);uint32_t v=1;while(v<256&&a%(v*2)==0)v*=2;return v;}
template<class T>inline T desc(cublasLtMatmulDesc_t d,cublasLtMatmulDescAttributes_t a){T v{};size_t n=0;lt(cublasLtMatmulDescGetAttribute(d,a,&v,sizeof(v),&n));if(n!=sizeof(v))throw std::runtime_error("descriptor attribute size");return v;}
inline std::string layout(cublasLtMatrixLayout_t d){
 std::string s;
 for(int i=0;i<=8;i++){std::array<unsigned char,16> v{};size_t n=0;size_t len=(i==2||i==3||i==4||i==6||i==7)?8:4;
  auto rc=cublasLtMatrixLayoutGetAttribute(d,static_cast<cublasLtMatrixLayoutAttribute_t>(i),v.data(),len,&n);
  if(rc!=CUBLAS_STATUS_SUCCESS||n!=len)throw std::runtime_error("layout attribute "+std::to_string(i)+" status "+std::to_string(int(rc)));
  s+=std::to_string(i)+":"+hex(v.data(),n)+";";
 }return s;
}
struct Operation {
 cublasLtHandle_t handle;
 cublasLtMatmulDesc_t descriptor;
 cublasLtMatrixLayout_t a,b,c,d;
 const void *ap,*bp,*cp,*dp,*workspace;
 size_t workspace_bytes;
 cudaStream_t stream;
 // Change when runtime binary, power profile, operation semantics or caller contract changes.
 // Pass official library digest / deployment revision (not a machine path).
 std::string environment_tag;
 std::string operation_tag;
};
inline std::string key(const Operation& o){
 if(o.environment_tag.empty()||o.operation_tag.empty())throw std::runtime_error("environment and operation tags required");
 if(desc<int32_t>(o.descriptor,CUBLASLT_MATMUL_DESC_EPILOGUE)!=CUBLASLT_EPILOGUE_DEFAULT||
    desc<int32_t>(o.descriptor,CUBLASLT_MATMUL_DESC_POINTER_MODE)!=CUBLASLT_POINTER_MODE_HOST)
  throw std::runtime_error("v1 only default epilogue, host pointer mode");
 int dev=0,driver=0,runtime=0;cudaDeviceProp p{};ck(cudaGetDevice(&dev));ck(cudaGetDeviceProperties(&p,dev));ck(cudaDriverGetVersion(&driver));ck(cudaRuntimeGetVersion(&runtime));
 std::ostringstream s;
 s<<"TFALGO1.2|"<<driver<<'|'<<runtime<<'|'<<cublasLtGetVersion()<<'|'<<p.major<<'.'<<p.minor<<'|'<<p.multiProcessorCount<<'|'<<hex(&p.uuid,sizeof(p.uuid))<<'|'<<p.memoryBusWidth<<'|'<<o.workspace_bytes<<'|'<<hex(o.environment_tag.data(),o.environment_tag.size())<<'|'<<hex(o.operation_tag.data(),o.operation_tag.size());
 for(auto d:{o.a,o.b,o.c,o.d}){
  int32_t batches=0;size_t n=0;lt(cublasLtMatrixLayoutGetAttribute(d,CUBLASLT_MATRIX_LAYOUT_BATCH_COUNT,&batches,sizeof(batches),&n));if(batches!=1)throw std::runtime_error("v1 only single-batch");
  s<<'|'<<layout(d);
 }
 // Non-pointer descriptor attributes relevant to v1; include fast accumulation,
 // scale modes, and SM target. Unreadable attributes are not silently ignored.
 for(int i:{0,1,2,3,4,5,6,7,15,25,31,32,33,34,37}){
  std::array<unsigned char,16> v{};size_t n=0;size_t len=i==25?1:4;
  auto rc=cublasLtMatmulDescGetAttribute(o.descriptor,static_cast<cublasLtMatmulDescAttributes_t>(i),v.data(),len,&n);
  if(rc!=CUBLAS_STATUS_SUCCESS||n!=len)throw std::runtime_error("descriptor attribute "+std::to_string(i)+" status "+std::to_string(int(rc))+" size "+std::to_string(n));
  s<<'|'<<i<<':'<<hex(v.data(),n);
 }
 for(int i:{17,18,19,20,21,36}){
  const void* v=nullptr;size_t n=0;lt(cublasLtMatmulDescGetAttribute(o.descriptor,static_cast<cublasLtMatmulDescAttributes_t>(i),&v,sizeof(v),&n));if(n!=sizeof(v))throw std::runtime_error("scale pointer size");
  s<<'|'<<i<<':'<<alignment(v);
 }
 for(auto p:{o.ap,o.bp,o.cp,o.dp,o.workspace})s<<'|'<<alignment(p);
 s<<"|CDalias="<<(o.cp==o.dp)<<"|beta0|16candidates";
 return s.str();
}
inline std::string file_id(const std::string&s){uint64_t h=14695981039346656037ull;for(unsigned char c:s){h^=c;h*=1099511628211ull;}std::ostringstream o;o<<std::hex<<h;return o.str();}
struct Selected {cublasLtMatmulAlgo_t algo{};int index=-1;std::string config,source;float baseline_ms=0,selected_ms=0;int checked=0;};
// Keep the returned Selected in the caller's shape-specific plan. No per-inference
// filesystem access; no raw algorithm struct is serialized.
template<class Run,class Verify>
Selected choose(const Operation&o,const std::filesystem::path&dir,bool tune,Run run,Verify verify){
 cudaStreamCaptureStatus captured;ck(cudaStreamIsCapturing(o.stream,&captured));if(captured!=cudaStreamCaptureStatusNone)throw std::runtime_error("select before graph capture");
 auto k=key(o);std::filesystem::path path=dir/(file_id(k)+".txt");
 cublasLtMatmulPreference_t pref{};lt(cublasLtMatmulPreferenceCreate(&pref));
 struct P{cublasLtMatmulPreference_t p;~P(){cublasLtMatmulPreferenceDestroy(p);}} pg{pref};
 lt(cublasLtMatmulPreferenceSetAttribute(pref,CUBLASLT_MATMUL_PREF_MAX_WORKSPACE_BYTES,&o.workspace_bytes,sizeof(o.workspace_bytes)));
 auto setalign=[&](cublasLtMatmulPreferenceAttributes_t a,const void*p){uint32_t v=alignment(p);if(v==0)throw std::runtime_error("null matrix pointer");lt(cublasLtMatmulPreferenceSetAttribute(pref,a,&v,sizeof(v)));};
 setalign(CUBLASLT_MATMUL_PREF_MIN_ALIGNMENT_A_BYTES,o.ap);setalign(CUBLASLT_MATMUL_PREF_MIN_ALIGNMENT_B_BYTES,o.bp);setalign(CUBLASLT_MATMUL_PREF_MIN_ALIGNMENT_C_BYTES,o.cp);setalign(CUBLASLT_MATMUL_PREF_MIN_ALIGNMENT_D_BYTES,o.dp);
 std::array<cublasLtMatmulHeuristicResult_t,16> hs{};int count=0;
 lt(cublasLtMatmulAlgoGetHeuristic(o.handle,o.descriptor,o.a,o.b,o.c,o.d,pref,int(hs.size()),hs.data(),&count));
 std::vector<int> good;std::vector<std::string> ids(count);
 for(int i=0;i<count;i++){
  cublasLtMatmulHeuristicResult_t check{};
  if(hs[i].state!=CUBLAS_STATUS_SUCCESS||hs[i].workspaceSize>o.workspace_bytes||
     cublasLtMatmulAlgoCheck(o.handle,o.descriptor,o.a,o.b,o.c,o.d,&hs[i].algo,&check)!=CUBLAS_STATUS_SUCCESS||
     check.state!=CUBLAS_STATUS_SUCCESS||check.workspaceSize>o.workspace_bytes)continue;
  ids[i]=fingerprint(hs[i].algo);if(!ids[i].empty()){ids[i]+="ws="+std::to_string(hs[i].workspaceSize)+";waves="+hex(&hs[i].wavesCount,sizeof(hs[i].wavesCount));good.push_back(i);}
 }
 if(good.empty())throw std::runtime_error("no compatible official algorithm");
 auto result=[&](int i,const char*source,float base=0,float ms=0,int checked=0){return Selected{hs[i].algo,i,ids[i],source,base,ms,checked};};
 // Advisory cache. A full key comparison protects hash collisions. Rehydrate from
 // current heuristic list; never deserialize an opaque cuBLASLt algorithm.
 std::string oldkey,oldid;float base=0,ms=0;
 {std::ifstream f(path);if(f&&std::getline(f,oldkey)&&std::getline(f,oldid)&&f>>base>>ms&&oldkey==k&&std::isfinite(base)&&std::isfinite(ms)&&base>0&&ms>0){
   auto matches=std::count_if(good.begin(),good.end(),[&](int i){return ids[i]==oldid;});
   if(matches==1)for(int i:good)if(ids[i]==oldid){if(tune){run(hs[i].algo);ck(cudaStreamSynchronize(o.stream));if(!verify())break;}return result(i,"cache",base,ms);}
 }}
 if(!tune)return result(good.front(),"heuristic-unmeasured");
 // Ambiguous fingerprints are only a shortlist hint. Always include default,
 // execute and validate current candidates; never trust stale index or bytes.
 bool group_hint=oldkey==k&&std::isfinite(base)&&std::isfinite(ms)&&base>0&&ms>0&&
  std::count_if(good.begin(),good.end(),[&](int i){return ids[i]==oldid;})>1;
 std::vector<int> candidates=good;
 if(group_hint){candidates.clear();for(int i:good)if(i==good.front()||ids[i]==oldid)candidates.push_back(i);}
 struct Events {cudaEvent_t a{},b{};Events(){ck(cudaEventCreate(&a));try{ck(cudaEventCreate(&b));}catch(...){cudaEventDestroy(a);throw;}}~Events(){cudaEventDestroy(a);cudaEventDestroy(b);}} ev;
 auto timing=[&](int i){for(int j=0;j<3;j++)run(hs[i].algo);ck(cudaStreamSynchronize(o.stream));ck(cudaEventRecord(ev.a,o.stream));for(int j=0;j<8;j++)run(hs[i].algo);ck(cudaEventRecord(ev.b,o.stream));ck(cudaEventSynchronize(ev.b));float t=0;ck(cudaEventElapsedTime(&t,ev.a,ev.b));return t/8;};
 std::vector<int> valid;std::vector<float> cost(count,0);
 for(int i:candidates){run(hs[i].algo);ck(cudaStreamSynchronize(o.stream));if(!verify())continue;valid.push_back(i);cost[i]=timing(i);}
 if(valid.empty()||(group_hint&&valid.front()!=good.front()))throw std::runtime_error("no verified shortlist baseline; retune without cache");
 int first=valid.front(),best=*std::min_element(valid.begin(),valid.end(),[&](int a,int b){return cost[a]<cost[b];});
 std::array<float,3> x{},y{};
 for(int r=0;r<3;r++){if(r%2==0){x[r]=timing(first);y[r]=timing(best);}else{y[r]=timing(best);x[r]=timing(first);}}
 std::sort(x.begin(),x.end());std::sort(y.begin(),y.end());base=x[1];ms=y[1];if(ms>=base*.97f){best=first;ms=base;}
 // Persist verified fingerprint as a hint, not opaque bytes or candidate index.
 {
  std::filesystem::create_directories(dir);std::string tmp=path.string()+".XXXXXX";std::vector<char> name(tmp.begin(),tmp.end());name.push_back(0);int fd=mkstemp(name.data());
  if(fd>=0){std::ostringstream data;data<<k<<'\n'<<ids[best]<<'\n'<<std::setprecision(9)<<base<<' '<<ms<<'\n';auto b=data.str();ssize_t n=write(fd,b.data(),b.size());bool ok=n==ssize_t(b.size())&&fsync(fd)==0;close(fd);if(!ok||rename(name.data(),path.c_str())!=0)unlink(name.data());}
 }
 return result(best,group_hint?"group-retuned":"tuned",base,ms,int(valid.size()));
}
}
