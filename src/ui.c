/* 80x25 text-mode cell buffer with three output encodings:
 *   UM_CP437  raw IBM PC bytes (Linux console via ESC ( U, or a CP437 terminal)
 *   UM_UTF8   Unicode equivalents of the CP437 box/block characters
 *   UM_DEC    DEC special graphics + ASCII fallbacks (PuTTY default, old xterms)
 */
#include "checkit.h"
struct cell scr[H][W];
static struct cell prv[H][W];
static int first=1;
int ui_mode=UM_CP437, ui_is_console=0, ui_force_mode=-1;
static int was_utf8=0, raw_on=0;

void ui_clear(int at){int x,y;for(y=0;y<H;y++)for(x=0;x<W;x++){scr[y][x].ch=' ';scr[y][x].at=(u8)at;}}
void ui_put(int x,int y,int ch,int at){if(x<0||x>=W||y<0||y>=H)return;scr[y][x].ch=(u8)ch;scr[y][x].at=(u8)at;}
void ui_str(int x,int y,const char *s,int at){while(*s){ui_put(x++,y,(u8)*s++,at);}}
void ui_hfill(int x,int y,int n,int ch,int at){while(n-->0)ui_put(x++,y,ch,at);}
void ui_vfill(int x,int y,int n,int ch,int at){while(n-->0)ui_put(x,y++,ch,at);}
void ui_box_single(int x1,int y1,int x2,int y2,int at){
    ui_hfill(x1+1,y1,x2-x1-1,B_H,at);ui_hfill(x1+1,y2,x2-x1-1,B_H,at);
    ui_vfill(x1,y1+1,y2-y1-1,B_V,at);ui_vfill(x2,y1+1,y2-y1-1,B_V,at);
    ui_put(x1,y1,B_TL,at);ui_put(x2,y1,B_TR,at);ui_put(x1,y2,B_BL,at);ui_put(x2,y2,B_BR,at);
}
void ui_box_double(int x1,int y1,int x2,int y2,int at){
    ui_hfill(x1+1,y1,x2-x1-1,D_H,at);ui_hfill(x1+1,y2,x2-x1-1,D_H,at);
    ui_vfill(x1,y1+1,y2-y1-1,D_V,at);ui_vfill(x2,y1+1,y2-y1-1,D_V,at);
    ui_put(x1,y1,D_TL,at);ui_put(x2,y1,D_TR,at);ui_put(x1,y2,D_BL,at);ui_put(x2,y2,D_BR,at);
}

/* ---------- output ---------- */
static char ob[12288];static int on=0;
static void obflush(void){if(on){write_fd(1,ob,on);on=0;}}
static void oc(int c){if(on>=(int)sizeof(ob)-16)obflush();ob[on++]=(char)c;}
static void os(const char *s){while(*s)oc(*s++);}
static void onum(int n){char t[8];fmt_u(t,(u32)n,0);os(t);}

static const struct {u8 c;u16 u;} uni[]={
 {0xB3,0x2502},{0xC4,0x2500},{0xDA,0x250C},{0xBF,0x2510},{0xC0,0x2514},{0xD9,0x2518},
 {0xC3,0x251C},{0xB4,0x2524},{0xC2,0x252C},{0xC1,0x2534},{0xC5,0x253C},
 {0xBA,0x2551},{0xCD,0x2550},{0xC9,0x2554},{0xBB,0x2557},{0xC8,0x255A},{0xBC,0x255D},
 {0xCC,0x2560},{0xB9,0x2563},{0xCB,0x2566},{0xCA,0x2569},{0xCE,0x256C},
 {0xDB,0x2588},{0xDD,0x258C},{0xDE,0x2590},{0xDC,0x2584},{0xDF,0x2580},
 {0xB0,0x2591},{0xB1,0x2592},{0xB2,0x2593},{0xFE,0x25A0},{0xFB,0x221A},{0x18,0x2191},{0x19,0x2193},
 {0x1A,0x2192},{0x1B,0x2190},{0xF9,0x00B7},{0xFA,0x00B7},{0,0}};
static void emit_utf8(int ch){int i;unsigned u=0;
    if(ch>=0x20&&ch<0x7f){oc(ch);return;}
    for(i=0;uni[i].c;i++)if(uni[i].c==ch){u=uni[i].u;break;}
    if(!u){oc('?');return;}
    if(u<0x800){oc(0xC0|(u>>6));oc(0x80|(u&63));}
    else{oc(0xE0|(u>>12));oc(0x80|((u>>6)&63));oc(0x80|(u&63));}
}
/* DEC special graphics: returns glyph char, sets *g=1 when it lives in the ACS set */
static int dec_map(int ch,int *g){*g=1;
    switch(ch){
    case 0xB3:case 0xBA:return 'x';
    case 0xC4:case 0xCD:return 'q';
    case 0xDA:case 0xC9:return 'l';
    case 0xBF:case 0xBB:return 'k';
    case 0xC0:case 0xC8:return 'm';
    case 0xD9:case 0xBC:return 'j';
    case 0xC3:case 0xCC:return 't';
    case 0xB4:case 0xB9:return 'u';
    case 0xC2:case 0xCB:return 'w';
    case 0xC1:case 0xCA:return 'v';
    case 0xC5:case 0xCE:return 'n';
    case 0xDD:case 0xDE:case 0xB0:case 0xB1:case 0xB2:return 'a';
    }
    *g=0;
    if(ch==0xFE)return '*';
    if(ch==0xFB)return 'v';
    if(ch>=0x20&&ch<0x7f)return ch;
    return ' ';
}
static const u8 ansi_of[8]={0,4,2,6,1,5,3,7};
static void sgr(int fg,int bg,int brightbg){
    os("\033[0");
    if(fg>=8&&!brightbg)os(";1");
    os(";3");oc('0'+ansi_of[fg&7]);
    if(brightbg){os(";10");oc('0'+ansi_of[bg&7]);}
    else{os(";4");oc('0'+ansi_of[bg&7]);}
    oc('m');
}
static int cur_x=-1,cur_y=-1,cur_g=0,cur_key=-1;
static void gotoxy(int x,int y){
    os("\033[");onum(y+1);oc(';');onum(x+1);oc('H');cur_x=x;cur_y=y;
}
static void emit_cell(struct cell *c){
    int ch=c->ch,at=c->at,fg=at&15,bg=(at>>4)&7,brightbg=0,g=0,key;
    if(ui_mode==UM_DEC&&ch==G_FULL){ /* solid block = coloured space */
        bg=fg;brightbg=(fg>=8);ch=' ';
        key=0x1000|(bg<<4)|fg|(brightbg?0x2000:0);
        if(key!=cur_key){sgr(7,bg,brightbg);cur_key=key;}
        if(cur_g){os("\033(B");cur_g=0;}
        oc(' ');return;
    }
    key=(bg<<4)|fg;
    if(key!=cur_key){sgr(fg,bg,0);cur_key=key;}
    if(ui_mode==UM_CP437){
        if(ch<0x20||ch==0x7f||ch==0x9b)ch=' ';
        oc(ch);
    }else if(ui_mode==UM_UTF8){
        emit_utf8(ch);
    }else{
        int d=dec_map(ch,&g);
        if(g!=cur_g){os(g?"\033(0":"\033(B");cur_g=g;}
        oc(d);
    }
}
void ui_repaint(void){first=1;}
void ui_flush(void){int x,y,run;
    for(y=0;y<H;y++){run=0;
        for(x=0;x<W;x++){
            struct cell *c=&scr[y][x],*p=&prv[y][x];
            if(!first&&c->ch==p->ch&&c->at==p->at){run=0;continue;}
            if(!run||cur_x!=x||cur_y!=y)gotoxy(x,y);
            emit_cell(c);*p=*c;run=1;cur_x=x+1;
        }
    }
    if(cur_g){os("\033(B");cur_g=0;}
    obflush();first=0;
}
void ui_dump(void){int x,y;char t[4];
    for(y=0;y<H;y++){for(x=0;x<W;x++){fmt_hex(t,scr[y][x].ch,2);putstr(t);}putstr("\n");}
    for(y=0;y<H;y++){for(x=0;x<W;x++){fmt_hex(t,scr[y][x].at,2);putstr(t);}putstr("\n");}
}

/* ---------- terminal ---------- */
struct ktermios{u32 iflag,oflag,cflag,lflag;u8 line,cc[19];};
static struct ktermios saved;
int ui_pick_mode(void){int kd=0;const char *l;
    ui_is_console=(sys3(54,0,0x4B44,(iptr)&kd)>=0);   /* KDGKBMODE only works on a VT */
    was_utf8=(ui_is_console&&kd==3);
    if(ui_force_mode>=0)return ui_force_mode;
    if(ui_is_console)return UM_CP437;
    l=get_env("LC_ALL");if(!l||!*l)l=get_env("LC_CTYPE");if(!l||!*l)l=get_env("LANG");
    if(l&&(contains(l,"UTF-8")||contains(l,"utf8")||contains(l,"UTF8")))return UM_UTF8;
    return UM_DEC;
}
static int poll_in(int ms){struct{int fd;short ev,rev;}p;p.fd=0;p.ev=1;p.rev=0;return sys3(168,(iptr)&p,1,ms)>0;}
int ui_open(void){struct ktermios t;
    if(sys3(54,0,0x5401,(iptr)&saved)<0)return 0;
    t=saved;t.lflag&=~(2u|8u|1u|0x8000u);  /* ICANON ECHO ISIG */
    t.iflag&=~(0x400u|0x100u|0x40u);        /* IXON ICRNL INLCR */
    t.cc[6]=1;t.cc[5]=0;
    if(sys3(54,0,0x5402,(iptr)&t)<0)return 0;
    raw_on=1;ui_mode=ui_pick_mode();
    if(ui_is_console&&ui_mode==UM_CP437)os("\033%@\033(U");
    else if(ui_mode==UM_DEC)os("\033(B");
    os("\033[0m\033[?7l\033[?25l\033[2J");obflush();
    first=1;cur_x=cur_y=-1;cur_key=-1;cur_g=0;
    return 1;
}
void ui_close(void){
    if(!raw_on)return;
    os("\033(B");if(ui_is_console&&was_utf8)os("\033%G");
    os("\033[0m\033[?7h\033[?25h\033[2J\033[H");obflush();
    sys3(54,0,0x5402,(iptr)&saved);raw_on=0;
}
static int rd(void){u8 b;if(sys3(3,0,(iptr)&b,1)!=1)return -1;return b;}
int ui_getkey(void){int b=rd(),c,n;
    if(b<0||b==3)return K_QUIT;
    if(b=='\r'||b=='\n')return K_ENTER;
    if(b==127)return K_BS;
    if(b!=27)return b;
    if(!poll_in(80))return K_ESC;
    c=rd();if(c!='['&&c!='O')return K_ESC;
    if(!poll_in(80))return K_ESC;
    b=rd();
    if(b=='['){ /* Linux console: ESC [ [ A..E = F1..F5 */
        if(!poll_in(80))return K_ESC;b=rd();
        if(b>='A'&&b<='E')return K_F1+(b-'A');
        return K_ESC;
    }
    switch(b){case 'A':return K_UP;case 'B':return K_DOWN;case 'C':return K_RIGHT;case 'D':return K_LEFT;
      case 'H':return K_HOME;case 'F':return K_END;case 'P':return K_F1;case 'Q':return K_F2;case 'R':return K_F3;case 'S':return K_F4;}
    if(b>='0'&&b<='9'){n=b-'0';
        while(poll_in(50)){b=rd();if(b=='~'||b<0)break;if(b>='0'&&b<='9')n=n*10+b-'0';else break;}
        switch(n){case 1:case 7:return K_HOME;case 4:case 8:return K_END;case 5:return K_PGUP;case 6:return K_PGDN;
          case 11:return K_F1;case 12:return K_F2;case 13:return K_F3;case 14:return K_F4;case 15:return K_F5;}
    }
    return K_ESC;
}
/* Secondary Device Attributes: PuTTY identifies itself as 0;136;0 */
void ui_detect_terminal(char *name,int max,char *reply,int rmax){
    struct ktermios t;int n=0,b;const char *term=get_env("TERM");
    reply[0]=0;
    if(!term)term="";
    if(sys3(54,0,0x4B44,(iptr)&n)>=0){copystr(name,"Linux console",max);return;}
    n=0;
    if(sys3(54,0,0x5401,(iptr)&t)>=0){struct ktermios r=t;r.lflag&=~(2u|8u);r.cc[6]=0;r.cc[5]=2;
        sys3(54,0,0x5402,(iptr)&r);
        os("\033[>c");obflush();
        while(n<rmax-1&&poll_in(300)){b=rd();if(b<0)break;reply[n++]=(char)b;if(b=='c')break;}
        reply[n]=0;sys3(54,0,0x5402,(iptr)&t);
    }
    if(begins(reply+(reply[0]==27?3:0),"0;136"))copystr(name,"PuTTY",max);
    else if(reply[0])copystr(name,"xterm-compatible",max);
    else copystr(name,term[0]?term:"unknown",max);
}
int ui_key_pending(void){return poll_in(0);}
