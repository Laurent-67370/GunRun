/* The game retires individual sprite columns of the first parked car
 * before they leave the wide frame. Reuse its current palette. */
static void parked45(const EdgeMap *p,int x,int y,uint32_t *pixel){
    if(p->m.map!=0x2643f4 || y<172 || y>=220)return;
    /* The other parked car is assembled right to left. Supply the two
     * rear columns until the sprite list includes them. */
    if(x>=320 && x<352 && p->x>=-41){
        int dx=x-320,dy=y-172;
        unsigned id=0x2c964;
        if(dx>=16){
            if(dy<16)return;
            dy-=16;id=0x2c962;
        }
        id+=dy>>4;
        int color=s_spr[((id&s_spr_tiles_mask)<<8)+(dy&15)*16+(dx&15)];
        if(color)*pixel=s_pens[s_pal_bank][0x5e0+color];
        return;
    }
    if(x< -17 || x>=79)return;
    int tx=x+17, ty=y-172;
    unsigned tile=0x2cc8f+(tx>>4)*3+(ty>>4);
    if(tx>=64){
        if(ty<16)return;
        tile=0x2cc9b+((tx-64)>>4)*2+((ty-16)>>4);
    }
    int pen=s_spr[((tile&s_spr_tiles_mask)<<8)+16*(ty&15)+(tx&15)];
    if(pen)*pixel=s_pens[s_pal_bank][0x600+pen];
}
/* The left edge of the city maps has no preceding columns. Keep these
 * samples in map coordinates so the new section moves with its plane.
 * temple_tex resolves the current palette and animated tile selection. */
static int start45(const EdgeMap *p,int u,int y,uint32_t *pixel){
    if(u < -48 || u >= 0)return 0;
    unsigned map=p->m.map;
    int x;
    if(map==0x2643f4){
        /* The next city block contains the continuation of this alley,
         * including its pavement and the small car parked in shadow. */
        x=u+(y>=224?256:768);
    }else if(map==0x256a58){
        x=u+128;
    }else if(map==0x2512d8){
        /* Turn the shop front into the shade of the adjoining block. */
        x=1098+u;
        if(y>=185 && y<203)x=198+u;
        if(y>=203)x=1096+u;
    }else return 0;
    unsigned pen=temple_tex(map,p->m.height,x,y);
    if(pen)*pixel=s_pens[s_pal_bank][pen];
    parked45(p,u,y,pixel);
    return 1;
}

