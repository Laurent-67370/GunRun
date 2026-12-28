/* score.inc (test only): how much of a halfway picture is found in neither neighbour, block by block, wherever it may have moved; and holes. */
static void score60(const uint32_t *a,const uint32_t *b,const uint32_t *m,int out[4]){
    int w=ng_screen_w;uint32_t back=s_pens[s_pal_bank][0xFFF];int h[3]={0};
    for(int i=0;i<w*224;i++){h[0]+=a[i]==back;h[1]+=b[i]==back;h[2]+=m[i]==back;}
    out[0]=h[2]-(h[0]>h[1]?h[0]:h[1]);out[1]=0;out[2]=out[3]=0;
    for(int y=0;y<224;y+=8)for(int x=0;x+8<=w;x+=8){
        int best=64;
        for(int k=0;k<33*17&&best>12;k++){
            int dx=k%33,dy=k/33;dx=dx&1?(dx+1)/2:-dx/2;dy=dy&1?(dy+1)/2:-dy/2;
            if(x+dx<0||x+dx+8>w||y+dy<0||y+dy+8>224)continue;
            for(int q=0;q<2;q++){const uint32_t *p=(q?b:a)+(y+dy)*w+x+dx,*z=m+y*w+x;int n=0;
                for(int j=0;j<8&&n<best;j++)for(int i=0;i<8;i++)n+=p[j*w+i]!=z[j*w+i];
                if(n<best)best=n;}
        }
        if(best>24){out[1]++;if(x<48||x>=w-48)out[2]++;if(best>out[3])out[3]=best;}
    }
}
