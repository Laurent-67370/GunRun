static double part60[3]={}; // (never counted in this tree: these three times read 0)
static int env(const char *n,int v){const char *e=std::getenv(n);return e?std::atoi(e):v;}
static void test(bool tried){
    static const int pipe=env("FPS60_PIPE",0);static long a_=0,b_=0,c_=0; // (the halfway picture made beside the game against the same made after it)
    if(pipe&&tried&&(have||why=="the sprites changed while shown")){
        static std::vector<uint32_t> h;h=halfWide;const bool had=have;const std::string y=why;bool again=false;sync([&]{again=make(false);});
        size_t d=0;for(size_t i=0;i<h.size();i++)d+=((h[i]^halfWide[i])&0xffffff)!=0;a_++;b_+=again&&d;c_+=!had;halfWide=h;have=had;why=y;
        fprintf(stderr,"[pipe] %ld made, %ld different from the same made afterwards, %ld put aside; now %llu: %zu pixels\n",a_,b_,c_,static_cast<unsigned long long>(now().frame),d);
    }
    static const int proof=env("FPS60_PROOF",0),from=env("FPS60_FROM",0);static int n=0;static FILE *f=nullptr;if(!proof||++n<from)return;
    Kept &k=now();std::vector<uint32_t> a,b,real;wideof(k.picture.data(),real);double u=0;sync([&]{const double t=ms();drawing=true;redraw(k,k.ram,a,b);drawing=false;u=ms()-t;});
    int in=0,out=0,first=-1;for(size_t i=0;i<a.size();i++)in+=a[i]!=k.picture[i];
    for(size_t i=0;i<b.size()&&b.size()==real.size();i++)if((b[i]^real[i])&0xffffff){out++;if(first<0)first=int(i);}
    int upload=0;for(const auto &e:k.log)upload+=!e.kind&&(e.address&0xE)==2&&e.line>=14&&e.line<240;
    if(!f)f=fopen("log60.csv","w");fprintf(f,"%llu,%d,%d,%d,%.2f,%d,%zu\n",static_cast<unsigned long long>(k.frame),in,out,first,u,upload,k.log.size());fflush(f);
}
// blocks of a halfway picture found in neither neighbour, wherever they may have moved (score.inc)
static void score(const uint32_t *a,const uint32_t *b,const uint32_t *m,int w,int out[3]){
    out[0]=out[1]=out[2]=0;
    for(int y=0;y<224;y+=8)for(int x=0;x+8<=w;x+=8){
        int best=64;
        for(int k=0;k<33*17&&best>12;k++){
            int dx=k%33,dy=k/33;dx=dx&1?(dx+1)/2:-dx/2;dy=dy&1?(dy+1)/2:-dy/2;
            if(x+dx<0||x+dx+8>w||y+dy<0||y+dy+8>224)continue;
            for(const uint32_t *q:{a,b}){const uint32_t *p=q+(y+dy)*w+x+dx,*z=m+y*w+x;int n=0;
                for(int j=0;j<8&&n<best;j++)for(int i=0;i<8;i++)n+=((p[j*w+i]^z[j*w+i])&0xffffff)!=0;
                if(n<best)best=n;}
        }
        if(best>24){out[0]++;if(x<48||x>=w-48)out[1]++;out[2]=std::max(out[2],best);}
    }
}
void hash(const uint32_t *p){ // (every picture of the game's own, off and on, to compare)
    static const int h=env("FPS60_HASH",0);if(!h)return;static FILE *f=fopen("hash.txt","w");std::vector<uint32_t> w;wideof(p,w);
    uint64_t v=0xCBF29CE484222325ull;for(uint32_t x:w)v=(v^x)*0x100000001B3ull;for(int i=0;i<320*224;i++)v=(v^p[i])*0x100000001B3ull;fprintf(f,"%016llx\n",static_cast<unsigned long long>(v));fflush(f);
}
// columns of one single colour nearly from top to bottom that neither neighbour has near there: a gap between two strips
static int gaps(const uint32_t *a,const uint32_t *b,const uint32_t *m,int w,int &at){
    auto most=[&](const uint32_t *p,int x,uint32_t c){int n=0;for(int y=16;y<208;y++)n+=((p[y*w+x]^c)&0xffffff)==0;return n;};
    int n=0;at=-1;
    for(int x=0;x<w;x++)for(int y0:{40,100,160}){
        const uint32_t c=m[y0*w+x];const int have_=most(m,x,c);if(have_<70)continue;
        bool side=x>0&&x<w-1&&most(m,x-1,c)+most(m,x+1,c)>=2*have_-20;bool there=false;
        for(int u=std::max(0,x-24);u<=std::min(w-1,x+24)&&!there;u++)there=most(a,u,c)>=have_*2/3||most(b,u,c)>=have_*2/3;
        if(!there){(void)side;n++;if(at<0)at=x;break;}
    }
    return n;
}
// The colours of a halfway picture (FPS60_HUE=1): all of one real picture beside it, never some of the one and some of the other (a flash)
static void hues(const uint32_t *A,const uint32_t *B,const uint32_t *H,int w){
    const size_t n=size_t(w)*224;std::set<uint32_t> a(A,A+n),b(B,B+n);long onlyA=0,onlyB=0,none=0;int differ=0;for(auto c:a)differ+=!b.count(c);
    for(size_t i=0;i<n;i++){const bool x=a.count(H[i])!=0,y=b.count(H[i])!=0;onlyA+=x&&!y;onlyB+=y&&!x;none+=!x&&!y;}
    if(differ*3>int(a.size()))fprintf(stderr,"[hue] %llu flash: of %d colours before %d are gone now; halfway, pixels in a colour only before %ld, only now %ld, in neither %ld\n",static_cast<unsigned long long>(now().frame),int(a.size()),differ,onlyA,onlyB,none);
    else if(none||onlyA>int(n)/50||env("FPS60_HUE",0)>1)fprintf(stderr,"[hue] %llu quiet: only before %ld, only now %ld, neither %ld\n",static_cast<unsigned long long>(now().frame),onlyA,onlyB,none);
}
// The added sides of the game's own picture (FPS60_RIM=1): rows whose outer 36 pixels repeat every 12 (the guess of widen()) and are no plain pattern
static void rim(const uint32_t *P,int w){
    int bad[2]={};for(int y=0;y<224;y++)for(int s=0;s<2;s++){
        const uint32_t *r=P+size_t(w)*y;const int from=s?w-24:12;bool same=true;for(int x=from;same&&x<from+12;x++)same=r[x]==r[x+12]&&r[x]==r[s?x-12:x-12];
        if(!same)continue;bool plain=false;for(int d:{1,2,3,4,6}){bool q=true;const int o=s?w-36:0;for(int x=o;q&&x<o+36-d;x++)q=r[x]==r[x+d];plain|=q;}bad[s]+=!plain;}
    if(bad[0]>=24||bad[1]>=24)fprintf(stderr,"[rim] %llu left %d right %d rows\n",static_cast<unsigned long long>(now().frame),bad[0],bad[1]);
}
// Things drawn twice (FPS60_DOUBLE=1): where a thing stood in the older picture (or stands in the newer one), outside every place
// it has halfway, the halfway picture must not show that picture's pixels where the other one shows something else.
static void doubles(const uint32_t *A,const uint32_t *B,const uint32_t *H,int w){
    struct Box { int x,y,h,id,ox,oy; };const Kept &k=now(),&o=before();const int pad=(w-320)/2;std::vector<Box> was,is,half;
    auto list=[&](const Kept &q,const std::vector<Item> &items_,std::vector<Box> &z,bool moved_){
        int own[381];std::fill_n(own,381,-1);uint64_t f=0;
        for(size_t i=0;i<items_.size();i++)for(const auto *c:items_[i].c){own[c->slot]=int(i);f=std::max<uint64_t>(f,c->frame);}
        for(int s=1;s<381;s++){
            const int h=std::min(32,q.mid[0][s]&63);if(!h||(q.mid[0][s]&64))continue;
            bool strip=false;for(int g=0;g<3;g++)strip|=rings[g]&&s>=rings[g]&&s<rings[g]+32&&own[s]<0;if(strip)continue;
            const int x=((q.mid[1][s]>>7)+128&511)-128,y=((512-(q.mid[0][s]>>7)+128)&511)-128-16;
            z.push_back({x+(moved_?dxT[s]:0),y-(moved_?dyT[s]:0),16*h,own[s]>=0?own[s]:1000+s,0,0});
        }
        for(uint64_t i=q.midTotal;i-->0&&q.midTotal-i<=2048;){ // (beside the old picture: what the game clipped away)
            const auto &c=preclip::ring[i&8191];if(c.frame+8<q.frame)break;if(!c.clipped||c.frame!=f)continue;
            int u=0,v=0,id=2000;for(size_t t=0;t<items_.size();t++)if(items_[t].obj==of[i&8191].obj){id=int(t);u=items_[t].dx;v=items_[t].dy;break;}
            z.push_back({c.x-(moved_?halfof(u):0),((d9(c.y,128)+128+128)&511)-128-16+(moved_?halfof(v):0),16*c.h,id,0,0});
        }
    };
    list(o,itemsA,was,false);list(k,itemsB,is,false);list(k,itemsB,half,true);
    // (fps60/DOUBLES.md, rule "near": the same column twice less than 16 dots apart, oftener than in either real picture)
    struct Col { uint32_t t; int h,x,y; };auto near60=[&](int kind){ // 0 before, 1 now, 2 halfway
        std::map<std::pair<uint32_t,int>,std::vector<std::pair<int,int>>> m;std::map<std::pair<uint32_t,int>,int> n;
        for(int s=1;s<381;s++){const Kept &q=kind==0||(kind==2&&backT[s])?o:k;const int h=q.mid[0][s]&63;if(!h||(q.mid[0][s]&64))continue;
            const int x=((q.mid[1][s]>>7)+(kind==2?dxT[s]:0)+128&511)-128,y=((512-(q.mid[0][s]>>7)-(kind==2?dyT[s]:0)+128)&511)-128;if(x<-16-pad||x>=320+pad+16)continue;
            auto &v=m[{q.tiles[64*s]<<16|q.tiles[64*s+1],h}];for(const auto &[u,w_]:v)if(std::abs(u-x)<16&&std::abs(w_-y)<16)n[{q.tiles[64*s]<<16|q.tiles[64*s+1],h}]++;v.push_back({x,y});}
        return n;};
    {auto a=near60(0),b=near60(1),c=near60(2);int more=0;for(const auto &[q,n]:c)more+=std::max(0,n-std::max(a.count(q)?a[q]:0,b.count(q)?b[q]:0));if(more)fprintf(stderr,"[near] %llu: %d columns twice\n",static_cast<unsigned long long>(k.frame),more);}
    static std::vector<uint32_t> fake;if(env("FPS60_FAKE",0)&&!was.empty()){ // (does this check see it? every thing left standing at its old place too)
        fake.assign(H,H+size_t(w)*224);for(const auto &b:was)if(b.id<1000)for(int y=std::max(0,b.y);y<std::min(224,b.y+b.h);y++)for(int x=std::max(0,b.x+pad);x<std::min(w,b.x+pad+16);x++)fake[size_t(w)*y+x]=A[size_t(w)*y+x];H=fake.data();}
    static std::vector<uint8_t> cover;cover.assign(size_t(w)*224,0);
    for(const auto &b:half)for(int y=std::max(0,b.y-1);y<std::min(224,b.y+b.h+1);y++)for(int x=std::max(0,b.x+pad-1);x<std::min(w,b.x+pad+17);x++)cover[size_t(w)*y+x]=1;
    int most=0,of_=0,mx=0,my=0;const char *which="";
    for(int side=0;side<2;side++){
        static std::vector<uint8_t> other;other.assign(size_t(w)*224,0); // (where the other picture has a thing, this one may well show what is behind it)
        for(const auto &b:side?was:is)for(int y=std::max(0,b.y);y<std::min(224,b.y+b.h);y++)for(int x=std::max(0,b.x+pad);x<std::min(w,b.x+pad+16);x++)other[size_t(w)*y+x]=1;
        const auto &L=side?is:was;const uint32_t *P=side?B:A,*Q=side?A:B;std::map<int,std::array<int,4>> n;
        for(const auto &b:L){auto &t=n[b.id];if(!t[0]&&!t[1]){t[2]=b.x;t[3]=b.y;}
            for(int y=std::max(0,b.y);y<std::min(224,b.y+b.h);y++)for(int x=std::max(0,b.x+pad);x<std::min(w,b.x+pad+16);x++){const size_t i=size_t(w)*y+x;if(cover[i]||other[i]||P[i]==Q[i])continue;
                bool scenery=false;for(int g=0;g<3&&!scenery;g++)if(rings[g]){const int u=x+(side?-layerdx[g]:layerdx[g]),v=y+(side?layerdy[g]:-layerdy[g]);scenery=u<0||u>=w||v<0||v>=224||Q[size_t(w)*v+u]==P[i];}
                if(scenery)continue; // (what stands there is scenery, a step on)
                t[1]++;t[0]+=H[i]==P[i];}}
        for(const auto &[id,t]:n)if(t[0]>=24&&2*t[0]>=t[1]&&t[0]>most){most=t[0];of_=t[1];mx=t[2];my=t[3];which=side?"new":"old";}
    }
    static long all_=0,hits=0;static int index=-1;index++;all_++;hits+=most>0;
    if(most)fprintf(stderr,"[double] %llu picture %d: %d of %d pixels of a thing at its %s place, x %d y %d\n",static_cast<unsigned long long>(k.frame),index,most,of_,which,mx,my);
    if(!(all_&31))fprintf(stderr,"[doubles] %ld of %ld\n",hits,all_);
}
static void each(){
    static const bool what=env("FPS60_WHAT",0);
    if(what){ // per frame: is it the same picture, pixels that differ, slots moved (their x or y) and slots of other tiles only, scroll records, drawings put into the list
        const Kept &k=now(),&o=before();static uint64_t had=0;int px=0,mv=0,ti=0,sc=0;
        if(!o.tiles.empty()&&!k.tiles.empty()&&o.picture.size()==k.picture.size()&&o.ram.size()==65536&&k.ram.size()==65536){
            for(size_t i=0;i<k.picture.size();i++)px+=k.picture[i]!=o.picture[i];
            for(int s=1;s<381;s++){if(!(k.mid[0][s]&63)&&!(o.mid[0][s]&63))continue;const bool m=k.mid[0][s]!=o.mid[0][s]||k.mid[1][s]!=o.mid[1][s];mv+=m;ti+=!m&&std::memcmp(&k.tiles[64*s],&o.tiles[64*s],128)!=0;}
            for(uint32_t a:{0xA0A0,0xC120,0xE1A0})sc+=std::memcmp(&k.ram[a+0x14],&o.ram[a+0x14],8)!=0;
        }
        fprintf(stderr,"[what] %llu same %d px %d moved %d tiles %d scroll %d drawn %llu\n",static_cast<unsigned long long>(k.frame),k.run>1,px,mv,ti,sc,static_cast<unsigned long long>(orders-had));had=orders;
    }
    static FILE *all=std::getenv("FPS60_ALL")?fopen("all.raw","wb"):nullptr; // (for gap.exe: before, halfway, after)
    static const char *raws=std::getenv("FPS60_RAW");static const int sc=env("FPS60_SCORE",0),gap_=env("FPS60_GAPS",0);static const int twice=env("FPS60_DOUBLE",0),hue=env("FPS60_HUE",0),rims=env("FPS60_RIM",0);if(!raws&&!sc&&!gap_&&!all&&!twice&&!hue&&!rims)return;
    static std::vector<uint32_t> prev,cur;wideof(now().picture.data(),cur);
    if(rims&&cur.size()>320*224)rim(cur.data(),int(cur.size()/224));
    const auto f=static_cast<unsigned long long>(now().frame);
    if(have&&prev.size()==cur.size()&&halfWide.size()==cur.size()){
        const int w=int(cur.size()/224);if(all)for(auto *v:{&prev,&halfWide,&cur})fwrite(v->data(),4,v->size(),all);
        if(hue&&env("FPS60_MIX",0))std::copy_n(prev.begin(),prev.size()/2,halfWide.begin()); // (a fault put in: the upper half in the colours of before)
        if(hue)hues(prev.data(),cur.data(),halfWide.data(),w);
        if(twice)doubles(prev.data(),cur.data(),halfWide.data(),w);
        if(gap_){static long seen_=0,bad=0;int x;const int g=gaps(prev.data(),cur.data(),halfWide.data(),w,x);seen_++;bad+=g!=0;
            if(g){fprintf(stderr,"[gap] %llu: %d columns from x %d; ground %s; strips there:",f,g,x-(w-320)/2,why.c_str());const Kept &k=now(),&o=before();const int q=x-(w-320)/2;
                for(int z=1;z<381;z++)for(int v=0;v<2;v++){const Kept &e=v?k:o;const int h=e.mid[0][z]&63,u=((e.mid[1][z]>>7)+128&511)-128;if(h>=8&&u>q-24&&u<q+24)fprintf(stderr," %s%d x%d h%d",v?"now ":"old ",z,u,h);}fprintf(stderr,"\n");}
            if(!(seen_&15)||g)fprintf(stderr,"[gaps] %ld of %ld halfway pictures\n",bad,seen_);}
        if(sc){int o[3];score(prev.data(),cur.data(),halfWide.data(),w,o);fprintf(stderr,"[score] %llu %d %d %d %s\n",f,o[0],o[1],o[2],why.c_str());}
        if(raws&&(","+std::string(raws)+",").find(","+std::to_string(f)+",")!=std::string::npos){char n[40];snprintf(n,40,"s%llu.raw",f);if(FILE *q=fopen(n,"wb")){for(auto *v:{&prev,&halfWide,&cur})fwrite(v->data(),4,v->size(),q);fclose(q);}}
    }
    prev=cur;
}
static void note(){ // (tests: how often a halfway picture was made, and why not)
    if(env("FPS60_LOG",0)&&!(now().frame&63))fprintf(stderr,"[top] %d\n",top);
    static std::map<std::string,int> no;static const bool log=env("FPS60_LOG",0);static int n=0;if(!log)return;
    if(env("FPS60_PIC",0)){ // (survey5.py: what is unusual about each picture)
        static double before_=0;const Kept &k=now();int bend=0,line=-1,colours=0,big=0,unknown=0,shown=0,cols=0;std::set<int> lines;
        for(const auto &e:k.log)if(e.line>=48&&e.line<NeoVideo::kBlankLine){if(e.kind)colours++;else if((e.address&0xE)==2){bend++;if(e.line!=line)lines.insert(line=e.line);}}
        for(const auto &t:itemsB)if(std::abs(t.x-160)<240){shown++;unknown+=!t.known;big=std::max({big,std::abs(t.dx),std::abs(t.dy)});}
        for(int s=1;s<381;s++)cols+=(k.mid[0][s]&63)!=0;int far=0;for(int g=0;g<3;g++)far=std::max({far,std::abs(layerdx[g]),std::abs(layerdy[g])});
        fprintf(stderr,"[pic] %llu bent %d lines %d colours %d objects %d unknown %d columns %d scenery %d own %d writes %d ms %.1f %s\n",(unsigned long long)k.frame,bend,int(lines.size()),colours,shown,unknown,cols,far,big,int(k.log.size()),spent-before_,have?"ok":why.c_str());before_=spent;
    }
    if(!have)no[why]++;std::string all;for(const auto &q:no)all+=" | "+std::to_string(q.second)+" "+q.first;
    fprintf(stderr,"[60] %d wanted, %ld made, %.1f ms each; last: %s%s\n",++n,pictures,spent/(pictures?pictures:1),why.c_str(),all.c_str());
    const double z=redraws?redraws:1,m=double(now().frame);static const double m0=m-1;fprintf(stderr,"[part] keep a frame %.2f, the game's whole frame %.2f | a redraw: memory %.2f lists %.2f writes %.2f first line %.2f before it %.2f lines %.2f widen %.2f (waited for the game's lines %.2f) | the game waits %.2f a halfway picture; within the lines: resolve %.2f objects %.2f show %.2f\n",copying/(m-m0),whole/(m-m0),parts[1]/z,parts[2]/z,parts[3]/z,parts[4]/z,parts[5]/z,parts[6]/z,parts[7]/z,waitgame/z,waited/(pictures?pictures:1),part60[0]/z,part60[1]/z,part60[2]/z);
}
