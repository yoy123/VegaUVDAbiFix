#include <initializer_list>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
#include <cassert>
#define SYSLOG(...) ((void)0)
namespace VceGate {
using Start = bool (*)(void *);
using Init = uint32_t (*)(void *, const void *);
static Start originalStart {};
static Init originalInit {};
static bool ready {};
static bool lastInitSuccess {};
template <typename T> static T field(const void *base, size_t offset) {
    T value {}; if (base) memcpy(&value, static_cast<const uint8_t *>(base)+offset, sizeof(value)); return value;
}
static bool address(uint64_t a) { return a && !(a & 0xff) && (a >> 48)==0; }
static bool start(void *engine) {
    if (!__atomic_load_n(&ready, __ATOMIC_ACQUIRE) || !originalStart || !engine) return false;
    const auto mem=field<void *>(engine,0x1e8);
    const auto bytes=field<uint32_t>(engine,0x1dc);
    const auto started=field<uint8_t>(engine,0x10);
    const auto refs=field<uint32_t>(engine,0x138);
    const bool preflight=field<uint8_t>(engine,0x13d)==1 && bytes==774144 &&
        mem && address(field<uint64_t>(mem,0x20)) &&
        field<void *>(engine,0x1f0) && field<void *>(engine,0x1f8) && field<void *>(engine,0x200) &&
        field<void *>(engine,0x50) && field<void *>(engine,0x58) &&
        ((started==0 && refs==0) || (started==1 && refs>0 && lastInitSuccess));
    if (!preflight) { SYSLOG("vegauvd", "VCE start refused: allocation/ownership preflight bytes=%u started=%u refs=%u",bytes,started,refs); return false; }
    if (!started) lastInitSuccess=false;
    SYSLOG("vegauvd", "VCE native start admitted bytes=%u started=%u refs=%u",bytes,started,refs);
    const bool result=originalStart(engine);
    SYSLOG("vegauvd", "VCE native start returned=%u validated_init=%u",result,lastInitSuccess);
    // Native start already returns false on failed CAIL init. Never convert false to true.
    return result;
}
static uint32_t init(void *ctx,const void *input) {
    if (!originalInit || !ctx || !input) return 1;
    const auto fw=field<uint64_t>(ctx,0x9b8), reserved=field<uint64_t>(ctx,0x9b0);
    const auto inputBase=field<uint64_t>(input,8);
    const bool valid=field<uint32_t>(input,0)==0xd8 &&
        (field<uint8_t>(ctx,0xe49)&0x10)==0 &&
        (field<uint8_t>(ctx,0xe37)&0x40) && (field<uint8_t>(ctx,0x381)&1) && (field<uint8_t>(ctx,0x703)&0x10) &&
        field<uint32_t>(ctx,0x9a4)==3 &&
        field<uint32_t>(ctx,0x914)==0 && field<uint32_t>(ctx,0x918)==392960 &&
        field<uint32_t>(ctx,0x91c)==0 && field<uint32_t>(ctx,0x920)==65536 &&
        field<uint32_t>(ctx,0x924)==65536 && field<uint32_t>(ctx,0x928)==708608 &&
        address(fw) && address(reserved) && inputBase==reserved;
    if (!valid) { SYSLOG("vegauvd", "VCE CAIL init refused: size=%x state=%u windows=%u fw=%u reserved=%u input_match=%u",field<uint32_t>(input,0),(field<uint8_t>(ctx,0xe49)>>4)&1,field<uint32_t>(ctx,0x9a4),address(fw),address(reserved),inputBase==reserved); return 1; }
    SYSLOG("vegauvd", "VCE CAIL preflight passed; entering native firmware-ready wait");
    const auto status=originalInit(ctx,input);
    lastInitSuccess=status==0 && (field<uint8_t>(ctx,0xe49)&0x10);
    SYSLOG("vegauvd", "VCE CAIL native init status=%u verified=%u",status,lastInitSuccess);
    return status;
}
}


static int starts, inits;
static bool startResult=true;
static uint32_t initResult=0;
static bool nativeStart(void *) { ++starts; return startResult; }
static uint32_t nativeInit(void *c,const void *) { ++inits; if(!initResult) static_cast<uint8_t*>(c)[0xe49]|=0x10; return initResult; }
template<class T> void put(uint8_t *p,size_t o,T v){memcpy(p+o,&v,sizeof(v));}
int main(){
 uint8_t e[0x300]{}, m[0x40]{}, c[0x1400]{}, i[0xd8]{};
 put(e,0x13d,uint8_t(1));put(e,0x1dc,uint32_t(774144));put(e,0x1e8,(void*)m);put(m,0x20,uint64_t(0x123400));
 for(auto o: {0x1f0,0x1f8,0x200,0x50,0x58})put(e,o,(void*)m);
 VceGate::originalStart=nativeStart;VceGate::originalInit=nativeInit;
 assert(!VceGate::start(e)&&starts==0);VceGate::ready=true;
 assert(VceGate::start(e)&&starts==1);put(e,0x1dc,uint32_t(0));assert(!VceGate::start(e)&&starts==1);put(e,0x1dc,uint32_t(774144));
 put(m,0x20,uint64_t(0x123401));assert(!VceGate::start(e));put(m,0x20,uint64_t(0x123400));
 startResult=false;assert(!VceGate::start(e)&&starts==2);startResult=true;
 put(c,0x9b8,uint64_t(0x234500));put(c,0x9b0,uint64_t(0x123400));put(i,8,uint64_t(0x123400));put(i,0,uint32_t(0xd8));
 put(c,0xe37,uint8_t(0x40));put(c,0x381,uint8_t(1));put(c,0x703,uint8_t(0x10));put(c,0x9a4,uint32_t(3));
 put(c,0x918,uint32_t(392960));put(c,0x920,uint32_t(65536));put(c,0x924,uint32_t(65536));put(c,0x928,uint32_t(708608));
 assert(VceGate::init(c,i)==0&&inits==1&&VceGate::lastInitSuccess);assert(VceGate::init(c,i)==1&&inits==1);
 c[0xe49]=0;put(c,0x928,uint32_t(708609));assert(VceGate::init(c,i)==1&&inits==1);put(c,0x928,uint32_t(708608));
 put(i,8,uint64_t(0x123500));assert(VceGate::init(c,i)==1&&inits==1);put(i,8,uint64_t(0x123400));
 initResult=2;assert(VceGate::init(c,i)==2&&inits==2&&!VceGate::lastInitSuccess);
 puts("Gate mock tests passed: default deny, valid start, bad size/alignment, native failure, stale CAIL, bad window, address mismatch.");
}
