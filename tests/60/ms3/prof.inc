// (tests) FPS60_PROF=1: where the drawing thread is, 2,000 times a millisecond apart -> prof.txt (offsets in the program)
}
extern "C" {
__declspec(dllimport) void *__stdcall OpenThread(unsigned long,int,unsigned long);__declspec(dllimport) unsigned long __stdcall GetCurrentThreadId();
__declspec(dllimport) unsigned long __stdcall SuspendThread(void*);__declspec(dllimport) unsigned long __stdcall ResumeThread(void*);
__declspec(dllimport) int __stdcall GetThreadContext(void*,struct _CONTEXT*);__declspec(dllimport) void *__stdcall GetModuleHandleA(const char*);
}
namespace fps60 {
static std::atomic<bool> drawing{false};
static void PROFILE(){
    if(!std::getenv("FPS60_PROF"))return;void *t=OpenThread(0x1FFFFF,0,GetCurrentThreadId());
    std::thread([t]{
        std::vector<uint64_t> at;alignas(16) static unsigned char c[4096];const uint64_t base=uint64_t(GetModuleHandleA(nullptr));
        auto t0=std::chrono::steady_clock::now();while(at.size()<6000){
            std::this_thread::yield();if(!drawing||std::chrono::steady_clock::now()-t0<std::chrono::microseconds(300))continue;t0=std::chrono::steady_clock::now();
            SuspendThread(t);std::memset(c,0,1232);*reinterpret_cast<uint32_t*>(c+0x30)=0x100001;if(GetThreadContext(t,reinterpret_cast<_CONTEXT*>(c)))at.push_back(*reinterpret_cast<uint64_t*>(c+0xF8)-base);ResumeThread(t);
        }
        FILE *f=fopen("prof.txt","w");for(uint64_t a:at)fprintf(f,"0x%llx\n",static_cast<unsigned long long>(a+0x140000000ull));fclose(f);
    }).detach();
}
