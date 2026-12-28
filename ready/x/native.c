#include <neogeorecomp/neogeo.h>
extern void ms2_video_profile(uint8_t *,size_t,int);
static const ng_game_t game={
.name="mslugx",.title="Metal Slug X",.prom_size=0x500000,
.prom={{"250-p1.bin",0,0,0x100000,1},{"250-p2.bin",0,0x100000,0x400000,1}},
.crom_size=0x3000000,.crom_pairs={{"250-c1.bin","250-c2.bin"},{"250-c3.bin","250-c4.bin"},{"250-c5.bin","250-c6.bin"}},
.srom="250-s1.bin",.m1="250-m1.bin",.vrom={"250-v1.bin","250-v2.bin","250-v3.bin"},.patch=ms2_video_profile};
extern const ng_func_entry_t ng_recomp_table[];
extern const size_t ng_recomp_count;
int main(int argc,char **argv){return ng_main(argc,argv,&game,ng_recomp_table,ng_recomp_count);}
