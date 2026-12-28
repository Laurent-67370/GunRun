// SPDX-License-Identifier: GPL-3.0-only
// The SDL host launches a second unprivileged copy of the upstream headless
// player. No settings, save paths, output files or emulated state are shared.
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <cstdio>
#include "../../margin/warm.h"
namespace ms3edge {
constexpr int COLUMNS = 3584;
struct Scenery {
    LONG version,stop,progress;
    trims::Store actors;
    LONG valid[2][COLUMNS];
    int offsetY[2][COLUMNS];
    uint32_t cells[2][COLUMNS][H];
};
struct Bridge {
    HANDLE buffer=nullptr,child=nullptr;
    Scenery* scene=nullptr;
    bool writer=false;
    int strips[2]{},hits[2]{},miss[2]{};
    ~Bridge(){
        if(scene){
            if(!writer)InterlockedExchange(&scene->stop,1);
            UnmapViewOfFile(scene);
        }
        if(child)CloseHandle(child);
        if(buffer)CloseHandle(buffer);
        if(std::getenv("NEOGEOMP_STATS"))
            std::fprintf(stderr,"MS3 scenery %s strips=%d/%d hits=%d/%d fallback=%d/%d\n",
                writer?"helper":"display",strips[0],strips[1],hits[0],hits[1],miss[0],miss[1]);
    }
    bool attach(){
        scene=(Scenery*)MapViewOfFile(buffer,FILE_MAP_ALL_ACCESS,0,0,sizeof(Scenery));
        return scene!=nullptr;
    }
};
static Bridge port;
constexpr LONG kProtocol = 0x4d53000a;
bool worker(const char* h){
    port.writer=true;
    port.buffer=reinterpret_cast<HANDLE>(static_cast<uintptr_t>(std::strtoull(h,nullptr,10)));
    if (!port.buffer || !port.attach() || port.scene->version != kProtocol) return false;
    trims::shared = &port.scene->actors;
    trims::worker = true;
    return true;
}
bool cancelled(){
    if(!port.writer||!port.scene)return false;
    auto step=InterlockedIncrement(&port.scene->progress);
    if (step == 2300) SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
    return InterlockedCompareExchange(&port.scene->stop,0,0)!=0;
}
void warm(const char* roms,bool test){
    if(port.writer||width()==320||!extended()||port.buffer)return;
    const char* mode=std::getenv("NEOGEOMP_CACHE");
    if((test&&(!mode||std::strcmp(mode,"test")))||(mode&&!std::strcmp(mode,"0")))return;
    wchar_t here[32768];
    DWORD n=GetModuleFileNameW(nullptr,here,32768);
    if(!n||n>=32768)return;
    std::wstring path(here,n);
    path.resize(path.find_last_of(L"\\/")+1);
    path+=L"neogecomp-headless.exe";
    if(GetFileAttributesW(path.c_str())==INVALID_FILE_ATTRIBUTES)return;
    n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,roms,-1,here,32768);
    if(!n||n>=32768)return;
    std::wstring dir(here,n-1);
    if(dir.find(L'"')!=std::wstring::npos)return;
    if(!dir.empty()&&dir.back()==L'\\')dir+=L"\\";
    SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
    port.buffer=CreateFileMappingW(INVALID_HANDLE_VALUE,&sa,PAGE_READWRITE,0,sizeof(Scenery),nullptr);
    if(!port.buffer||!port.attach())return;
    port.scene->version=kProtocol;
    trims::shared = new (&port.scene->actors) trims::Store{};
    std::wstring cmd = L"\"" + path + L"\" --roms \"" + dir +
        L"\" --frames 5601 --press 760:5:0:0:4 --press 900:4:0:0:10 --press 1000:8:10 --press 1240:1650:8 --press "
        L"2895:7:4 --press 3520:624:8 --press 4144:28:4 --press 4174:3:8 --press 4750:3800:8";
    for (int i = 920; i < 5601; i += 8) cmd += L" --press " + std::to_wstring(i) + L":3:10";
    for (int i = 1540; i < 2840; i += 70) cmd += L" --press " + std::to_wstring(i) + L":10:20";
    for (int i = 3520; i < 4100; i += 70) cmd += L" --press " + std::to_wstring(i) + L":10:20";
    for (int i = 2905; i <= 3310; i += 45) cmd += L" --press " + std::to_wstring(i) + L":3:40";
    for (int i = 4750; i < 5601; i += 70) cmd += L" --press " + std::to_wstring(i) + L":10:20";
    for (int i = 4190; i < 4680; i += 50) cmd += L" --press " + std::to_wstring(i) + L":3:40";
    for (int i : {4330, 4490, 4620, 4820, 5010, 5310})
        cmd += L" --press " + std::to_wstring(i) + L":5:0:0:4 --press " + std::to_wstring(i + 40) + L":5:0:0:10";
    cmd+=L" --scenery-channel "+std::to_wstring(reinterpret_cast<uintptr_t>(port.buffer));
    if(cmd.size()>=32767)return;
    // Whitelist this single handle. In particular no game files, CLI streams
    // or launcher pipes leak to the other process.
    SIZE_T bytes=0;
    InitializeProcThreadAttributeList(nullptr,1,0,&bytes);
    if(!bytes)return;
    std::vector<unsigned char> storage(bytes);
    STARTUPINFOEXW info{};
    info.StartupInfo.cb=sizeof(info);
    info.lpAttributeList=(LPPROC_THREAD_ATTRIBUTE_LIST)storage.data();
    if(!InitializeProcThreadAttributeList(info.lpAttributeList,1,0,&bytes))return;
    if(UpdateProcThreadAttribute(info.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,&port.buffer,sizeof(port.buffer),nullptr,nullptr)){
        PROCESS_INFORMATION proc{};
        if(CreateProcessW(path.c_str(),cmd.data(),nullptr,nullptr,TRUE,
                CREATE_NO_WINDOW|NORMAL_PRIORITY_CLASS|EXTENDED_STARTUPINFO_PRESENT,nullptr,nullptr,&info.StartupInfo,&proc)){
            CloseHandle(proc.hThread);
            port.child=proc.hProcess;
            // Only an explicit headless comparison is allowed to wait.
            if (test) WaitForSingleObject(port.child, 180000);
        }
    }
    if(std::getenv("NEOGEOMP_STATS")&&!port.child)
        std::fprintf(stderr,"MS3 helper unavailable, OS error %lu\n",GetLastError());
    DeleteProcThreadAttributeList(info.lpAttributeList);
    SetHandleInformation(port.buffer,HANDLE_FLAG_INHERIT,0);
}
static void publish(Streams& s){
    if(!port.writer||!port.scene||!s.active)return;
    if(std::abs(2*s.ring[0].world-s.ring[1].world)>2)return;
    static int active=0;
    if(++active<80)return;

    int bright=0;
    for (int k = 24; k < 290; k += 16) bright += (((s.shade(20, s.ring[0].index[20][B + k]) >> 8) & 255) > 80);
    if (bright < 4 && active < 160) return;
    for(int i=0;i<2;i++){
        Ring& r=s.ring[i];
        if(r.world<0||r.world+328>=COLUMNS)continue;
        // Publish each scenery column exactly once after the frame has settled.
        // Never copy the sprite-composited picture, FIX or input/HUD sprites.
        for (int x = r.lo; x <= r.hi - ((i ? r.world > 1320 : r.world > 660) ? 0 : 64); x++) {
            int u=x+r.world;
            if(u<0||port.scene->valid[i][u])continue;
            port.scene->offsetY[i][u] = r.vertical;
            auto *dst=port.scene->cells[i][u];
            for (int y = 0; y < H; y++) dst[y] = r.index[y][x + B];
            InterlockedExchange(&port.scene->valid[i][u],1);
            ++port.strips[i];
        }
    }
}
static int right(Ring& r,int i,int pad){
    if(!port.scene||port.writer||r.world<0||r.world+360>=COLUMNS)return 0;
    if(std::getenv("NEOGEOMP_TRACE")){
        DWORD status=0;
        if(port.child)GetExitCodeProcess(port.child,&status);
        std::fprintf(stderr, "request layer %d world %d @ %d helper=%ld status=%lu y=%d\n", i, r.world, r.hi,
            InterlockedCompareExchange(&port.scene->progress, 0, 0), status, r.vertical);
    }
    int start=r.hi+r.ahead+1;
    auto &db=*port.scene;
    int matches = 0, total = 0, nearMatches = 0, nearTotal = 0;
    // A wrapping strip coordinate is not a scene id. Require both the near
    // join and several interior columns to agree with the live frame.
    for(int x:{r.hi-1,r.hi-8,r.hi-20,r.hi-48,160,48}){
        int u=x+r.world;
        if(!InterlockedCompareExchange(&db.valid[i][u],0,0)){
            if(std::getenv("NEOGEOMP_TRACE"))std::fprintf(stderr,"missing %d\n",u);
            return 0;
        }
        for(int y=0;y<H;y+=3){
            int sy = y + db.offsetY[i][u] - r.vertical;
            if (sy < 0 || sy >= H) continue;
            auto a = r.index[y][x + B], b = db.cells[i][u][sy];
            if(!a&&!b)continue;
            ++total;
            matches += a == b;
            if (x >= r.hi - 8) {
                ++nearTotal;
                nearMatches += a == b;
            }
        }
    }
    if(std::getenv("NEOGEOMP_TRACE"))std::fprintf(stderr,"layer %d world %d ok=%d/%d\n",i,r.world,matches,total);
    const auto& sky=streams.ring[0];
    // Different water-animation phases can change every row of the foreground.
    // Match the independently moving sky as a second witness at the shoreline.
    bool beach=i==1&&r.world<128&&std::abs(2*sky.world-r.world)<=2;
    if(beach){
        int agree=0;
        for(int y=4;y<130;y+=8)for(int x=32;x<=304;x+=64){
            int u=x+sky.world;
            if(u<0||u>=COLUMNS||!InterlockedCompareExchange(&db.valid[0][u],0,0))continue;
            auto a = sky.index[y][x + B], b = db.cells[0][u][y];
            if (a && b && a == b) ++agree;
        }
        beach=agree>=60;
    }
    if (total < 16 ||
        (!beach && (matches * 100 < total * 65 || (i == 1 && r.world >= 1000 && nearMatches * 100 < nearTotal * 80)))) {
        ++port.miss[i];
        return 0;
    }
    int used=0;
    for(int x=start;x<320+pad;x++){
        int u=x+r.world;
        if(!InterlockedCompareExchange(&db.valid[i][u],0,0))break;
        int offset = db.offsetY[i][u] - r.vertical;
        for (int y = 0; y < H; y++) {
            int sy = y + offset;
            r.index[y][x + B] = (sy >= 0 && sy < H) ? db.cells[i][u][sy] : r.index[y][B + x - 48];
        }
        ++used;
    }
    port.hits[i]+=used;
    return used;
}
}
#else
namespace ms3edge {
void warm(const char*,bool){}
bool worker(const char*){return false;}
bool cancelled(){return false;}
static void publish(Streams&){}
static int right(Ring&,int,int){return 0;}
}
#endif
