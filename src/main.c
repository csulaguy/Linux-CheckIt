/* CheckIt for Linux 0.4 -- screens and command line.
 * Geometry (columns/rows, colours, glyphs) is taken from measured CheckIt 3.0 screenshots:
 * 80x25, double outer frame, single-line menu box, cyan menu text, grey labels, white values. */
#include "checkit.h"

#define NMENU 4
static const char *menus[NMENU]={"SysInfo","Benchmarks","Setup","Exit"};
static const int menu_x[NMENU]={10,26,46,64};
static const char *it_sys[]={"Configuration","Memory Map","Interrupts","CMOS Table","Device Drivers"};
static const char *it_bench[]={"Main System","Video","Hard Disk"};
static const char *it_setup[]={"Reference Systems","Calibration"};
static const char *it_exit[]={"Return to Linux"};
static const int it_n[NMENU]={5,3,2,1};
static const char **items(int m){switch(m){case 0:return it_sys;case 1:return it_bench;case 2:return it_setup;}return it_exit;}
static const char *describe(int m,int s){
    switch(m){
    case 0:switch(s){
        case 0:return "Displays information about the hardware and firmware on this PC.";
        case 1:return "Displays information about how the memory and reserved address space is used in your PC.";
        case 2:return "Displays the current interrupt and DMA assignments.";
        case 3:return "Displays the current settings of the non-volatile CMOS setup memory, if present.";
        default:return "Displays the device and driver information reported by the Linux kernel.";}
    case 1:switch(s){
        case 0:return "Measures processing and number calculation speed.";
        case 1:return "Measures how fast characters can be written directly to video memory.";
        default:return "Measures hard disk transfer rate and average and track-to-track seek times.";}
    case 2:return s==0?"Choose, save and remove the reference systems that benchmarks are compared against.":
                       "Shows the scale factors that convert Linux results to DOS CheckIt units.";
    }
    return "Quits CheckIt and returns to Linux.";
}

/* ------------------------------------------------------------------ frame pieces */
static int cur_menu=0;
static void frame(const char *title){int n=slen(title);
    ui_clear(A_NORM);
    ui_box_double(0,0,79,24,A_NORM);
    ui_put(2,0,' ',A_NORM);ui_str(3,0,title,A_NORM);ui_put(3+n,0,' ',A_NORM);
}
static void menubar(int active){int i;
    frame("Check\xFBIt 3.0");
    ui_box_single(4,1,75,3,A_NORM);
    for(i=0;i<NMENU;i++)ui_str(menu_x[i],2,menus[i],i==active?A_SEL:A_MENU);
}
static void rule(int y,int x1,int x2,int stubs){   /* grey rule with the gap/stub look of the original */
    ui_hfill(x1+2,y,x2-x1-3,B_H,A_NORM);
    if(stubs){ui_put(x1,y,0xCC,A_NORM);ui_put(x2,y,0xB9,A_NORM);}
}
static void statusbar(const char *desc){
    ui_put(0,19,0xCC,A_NORM);ui_put(79,19,0xB9,A_NORM);ui_hfill(2,19,76,B_H,A_NORM);
    ui_put(0,22,0xCC,A_NORM);ui_put(79,22,0xB9,A_NORM);ui_hfill(2,22,76,B_H,A_NORM);
    {int n=slen(desc),cut=n,i;                       /* wrap at 76 columns over rows 20-21 */
     if(n>76){for(i=76;i>0&&desc[i]!=' ';i--);cut=i?i:76;}
     for(i=0;i<cut;i++)ui_put(2+i,20,(u8)desc[i],A_NORM);
     if(cut<n){const char *r=desc+cut+1;for(i=0;r[i]&&i<76;i++)ui_put(2+i,21,(u8)r[i],A_NORM);}}
    ui_str(7,23,"Use Arrows to Point \xFE Return to Select \xFE F1 - Help \xFE ESC - Cancel",A_BRIGHT);
}
static void dropdown(int m,int sel){int i,n=it_n[m],w=0,l,x1;const char **t=items(m);
    for(i=0;i<n;i++){l=slen(t[i]);if(l>w)w=l;}
    x1=menu_x[m];if(x1+w+3>75)x1=75-(w+3);            /* keep the box inside the menu frame */
    ui_box_single(x1,3,x1+w+3,3+n+1,A_NORM);
    for(i=0;i<n;i++){int j;
        for(j=0;j<w;j++)ui_put(x1+2+j,4+i,' ',A_NORM);
        ui_str(x1+2,4+i,t[i],i==sel?A_SEL:A_MENU);}
}
static void panel(const char *title){int n=slen(title);
    ui_box_double(2,3,77,23,A_NORM);
    ui_put(4,3,' ',A_NORM);ui_str(5,3,title,A_NORM);ui_put(5+n,3,' ',A_NORM);
    ui_put(2,21,0xCC,A_NORM);ui_put(77,21,0xB9,A_NORM);ui_hfill(4,21,72,B_H,A_NORM);
}
static void footer(const char *keys){ui_str((80-slen(keys))/2,22,keys,A_BRIGHT);}
static void clip_str(int x,int y,const char *s,int max,int at){int i;
    for(i=0;s[i]&&i<max;i++)ui_put(x+i,y,(u8)s[i],at);
}
static void lab(int colon,int y,const char *label,const char *val,int max){
    ui_str(colon+1-slen(label),y,label,A_NORM);clip_str(colon+3,y,val,max,A_BRIGHT);
}

/* ------------------------------------------------------------------ SysInfo screens */
static void scr_config(void){char t[80];int i;
    panel("Configuration Information");
    lab(20,4,"Kernel Version:",hw.kernel,24);       lab(59,4,"CPU Speed:",hw.mhz,15);
    lab(20,5,"Operating System:","GNU/Linux",24);   lab(59,5,"BIOS Date:",hw.bios_date,15);
    lab(20,7,"Processor Type:",hw.cpu,54);
    lab(20,8,"Math Coprocessor:",hw.fpu,54);
    lab(20,9,"Installed Memory:",hw.installed,24);  lab(59,9,"Linux Usable:",hw.usable,15);
    lab(20,10,"Swap Space:",hw.swap,24);
    lab(20,13,"Video Chipset:",hw.video,54);
    lab(20,14,"Video RAM Size:",hw.vram,54);
    if(hw.nhd)for(i=0;i<hw.nhd&&i<2;i++)lab(20,15+i,i?"":"Hard Drive(s):",hw.hd[i],54);
    else lab(20,15,"Hard Drive(s):","None",54);
    lab(20,18,"Parallel Port(s):",hw.par,54);
    lab(20,19,"Serial Port(s):",hw.ser,54);
    (void)t;
    footer("ESC - Cancel");
}
/* scrolling text panel fed from a /proc file */
static char lines_buf[16384];static char *lines[400];static int nlines;
static void load_lines(const char *path){char *p=lines_buf;int n;nlines=0;
    n=file_read(path,lines_buf,sizeof lines_buf);if(n<=0)return;
    while(*p&&nlines<400){lines[nlines++]=p;while(*p&&*p!='\n')p++;if(*p)*p++=0;}
}
static void scr_textfile(const char *title,const char *path,int off,const char *none){int i;
    panel(title);
    if(!nlines){ui_str(7,7,none,A_BRIGHT);}
    for(i=0;i<16&&i+off<nlines;i++)clip_str(5,5+i,lines[i+off],70,A_BRIGHT);
    footer("Up/Down - Scroll \xFE ESC - Cancel");
    (void)path;
}
static void scr_irq(void){int i,j;static char dma[1024];char *p;int y=5;
    panel("Interrupt Usage");
    ui_str(7,4,"INTERRUPT ASSIGNMENTS:",A_NORM);
    for(i=0;i<16;i++){char t[16],*e=t;const char *name="";int found=0;
        for(j=0;j<nlines;j++){const char *q=lines[j];u32 n=0;int d=0;
            while(*q==' ')q++;
            while(*q>='0'&&*q<='9'){n=n*10+(u32)(*q++-'0');d++;}
            if(d&&*q==':'&&n==(u32)i){const char *r=q;
                while(*r){if(begins(r,"PIC")||begins(r,"APIC")){while(*r&&*r!=' ')r++;break;}r++;}
                while(*r==' ')r++;name=r;found=1;break;}}
        e=t;*e++='I';*e++='R';*e++='Q';*e++=' ';e=fmt_u(e,(u32)i,2);*e=0;
        ui_str(i<8?7:41,5+(i&7)*2,t,A_NORM);
        clip_str(i<8?15:49,5+(i&7)*2,found?name:"(not in use)",24,A_BRIGHT);
    }
    (void)y;(void)p;
    ui_str(7,21-1,"",A_NORM);
    if(file_read("/proc/dma",dma,sizeof dma)>0){int k=0;char *q=dma;ui_str(7,21,"DMA:",A_NORM);
        while(*q&&k<60){if(*q=='\n')ui_put(12+k++,21,' ',A_BRIGHT);else ui_put(12+k++,21,(u8)*q,A_BRIGHT);q++;}
    }
    footer("ESC - Cancel");
}
static void scr_cmos(void){u8 c[128];int x,y;char h[4];
    panel("CMOS Table");
    if(cmos_read(c)<0){ui_str(7,7,"CMOS access needs root privileges.",A_BRIGHT);footer("ESC - Cancel");return;}
    ui_str(7,5,"    00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F",A_NORM);
    for(y=0;y<8;y++){fmt_hex(h,(u32)(y*16),2);ui_str(7,6+y,h,A_NORM);
        for(x=0;x<16;x++){fmt_hex(h,c[y*16+x],2);ui_str(11+x*3+(x>=8),6+y,h,A_BRIGHT);}}
    footer("ESC - Cancel");
}

/* ------------------------------------------------------------------ benchmark screen */
struct lvl { u32 cpu_step,cpu_sp,math_step10,math_sp; const char *name; };
static struct bstate {
    int level,have_d,have_w,step,done,aborted;
    u32 d,w10;          /* scaled results: Dhrystones, Whetstone K x10 */
    int ref_d_ok,ref_w_ok;
    char action[4],msg[60];
    int dialog;
} bs;
static int fake=0;static u32 fake_d,fake_w10;

static u32 nice_step(u32 v){u32 k=1,m;               /* smallest {1,2,5}x10^n >= v */
    for(;;){m=k;if(m>=v)return m;m=k*2;if(m>=v)return m;m=k*5;if(m>=v)return m;k*=10;}
}
static void level_scale(struct lvl *L){
    switch(bs.level){
    case 0:L->cpu_step=250;L->cpu_sp=10;L->math_step10=200;L->math_sp=8;L->name="Entry Level";break;
    case 1:L->cpu_step=1000;L->cpu_sp=12;L->math_step10=10000;L->math_sp=12;L->name="Intermediate Performance";break;
    default:{u32 d=bs.d,w=bs.w10/10;u32 sd=nice_step(d*10/52+1),sw=nice_step(w*10/52+1);
        L->cpu_step=sd;L->cpu_sp=12;L->math_step10=sw*10;L->math_sp=12;L->name="High Performance";}
    }
}
static void pick_level(void){        /* thresholds are the edge of each graph range seen in DOS CheckIt (guessed) */
    if(bs.d<=1575&&bs.w10<=1575)bs.level=0;
    else if(bs.d<=5250&&bs.w10<=52500)bs.level=1;
    else bs.level=2;
}
/* Bars: start cap (right half block) at x=13, full cells from x=14, optional end cap (left half block).
 * Body = whole cells of v*sp/step.  The end cap rule (present when body>0 and the remainder is < 0.5 cell)
 * is fitted to the four bars in the DOS 3.0 screenshots; it may need refining with more captures. */
static void bar(int y,u32 v,u32 step,u32 sp,int at){u32 tot=muldiv(v,sp*100,step),body=tot/100,frac=tot%100;u32 x;
    ui_put(13,y,G_RIGHT,at);
    for(x=0;x<body&&14+x<=75;x++)ui_put((int)(14+x),y,G_FULL,at);
    if(14+body>76)ui_put(76,y,'>',at);                 /* off the end of the graph, as DOS CheckIt shows */
    else if(body>0&&frac<50&&14+body<=75)ui_put((int)(14+body),y,G_LEFT,at);
}
static void axis(int ybox,int yl,u32 step,u32 sp,int is_cpu){int k;char t[16],*e;
    ui_put(13,ybox,B_LT,A_NORM);
    ui_str(13,yl,"0",A_NORM);
    for(k=1;13+k*(int)sp<=75;k++){int x=13+k*(int)sp,n;u32 v=step*(u32)k;
        ui_put(x,ybox,B_X,A_NORM);
        e=t;
        if(is_cpu){u32 c100=v/10;           /* Dhrystones -> K, two decimals when needed */
            if(v%1000){e=fmt_u(e,v/1000,0);*e++='.';*e++=(char)('0'+c100%100/10);*e++=(char)('0'+c100%10);}else e=fmt_u(e,v/1000,0);
        }else e=fmt_u(e,v/10,0);
        *e++='K';*e=0;n=slen(t);
        ui_str(x-(n-1)/2,yl,t,A_NORM);
    }
}
static void ratingline(int y,u32 cur,u32 ref,const char *name,int is_cpu){char t[64],*e=t;(void)is_cpu;
    copystr(t,"Rating: ",sizeof t);e=t+8;
    e=fmt_fixed(e,muldiv(cur,100,ref),0,2);
    copystr(e," times ",20);e+=7;{int i;for(i=0;name[i]&&i<10;i++)*e++=name[i];*e=0;}
    ui_str(77-slen(t),y,t,A_BRIGHT);
}
static void draw_bench(void){
    struct lvl L;struct ref *ref=conf_find(cfg.baseline);char nm[16];int i;
    if(!ref)ref=&cfg.refs[0];
    for(i=0;i<10&&ref->name[i];i++)nm[i]=ref->name[i];nm[i]=0;
    frame("Main System Benchmark");
    level_scale(&L);
    ui_box_single(13,2,76,5,A_NORM);ui_str(15,2," CPU SPEED ",A_BRIGHT);
    ui_box_single(13,9,76,12,A_NORM);ui_str(15,9," MATH SPEED ",A_BRIGHT);
    ui_put(15,2,' ',A_NORM);
    ui_str(16,2,"CPU SPEED",A_BRIGHT);ui_put(25,2,' ',A_NORM);
    ui_put(15,9,' ',A_NORM);ui_str(16,9,"MATH SPEED",A_BRIGHT);ui_put(26,9,' ',A_NORM);
    axis(5,6,L.cpu_step,L.cpu_sp,1);axis(12,13,L.math_step10,L.math_sp,0);
    if(bs.done||bs.aborted){
        if(bs.aborted){ui_str(76-slen("[ Benchmarks Not Completed ]")+1,1,"[ Benchmarks Not Completed ]",A_BRIGHT);}
        else{char h[64];copystr(h,"[ ",sizeof h);catstr(h,L.name,sizeof h);catstr(h," System Board ]",sizeof h);
             ui_str(77-slen(h),1,h,A_BRIGHT);}
    }
    if(bs.done||bs.aborted){
    ui_str(3,3,nm,A_NORM);ui_str(5,4,"Current",A_BRIGHT);
    ui_str(3,10,nm,A_NORM);ui_str(5,11,"Current",A_BRIGHT);
    if(ref->dhry)bar(3,ref->dhry,L.cpu_step,L.cpu_sp,0x17);
    if(ref->whet10)bar(10,ref->whet10,L.math_step10,L.math_sp,0x17);
    if(bs.have_d)bar(4,bs.d,L.cpu_step,L.cpu_sp,0x1F);
    if(bs.have_w)bar(11,bs.w10,L.math_step10,L.math_sp,0x1F);
    }
    if(bs.done){
        if(bs.have_d&&ref->dhry)ratingline(7,bs.d,ref->dhry,nm,1);
        else if(bs.have_d){char t[40];copystr(t,"(",sizeof t);catstr(t,nm,sizeof t);catstr(t," has no value for comparision)",sizeof t);ui_str(77-slen(t),7,t,A_BRIGHT);}
        if(bs.have_w&&ref->whet10)ratingline(14,bs.w10,ref->whet10,nm,0);
        else if(bs.have_w){char t[40];copystr(t,"(",sizeof t);catstr(t,nm,sizeof t);catstr(t," has no value for comparision)",sizeof t);ui_str(77-slen(t),14,t,A_BRIGHT);}
        else ui_str(77-slen("(Rating not applicable)"),14,"(Rating not applicable)",A_BRIGHT);
    }
    /* test list: two stacked check boxes */
    ui_box_single(29,16,31,20,A_NORM);ui_put(29,18,B_LT,A_NORM);ui_hfill(30,18,1,B_H,A_NORM);ui_put(31,18,B_RT,A_NORM);
    if(bs.have_d){char t[32],*e=t;e=fmt_u(e,bs.d,0);copystr(e," Dhrystones",16);ui_str(28-slen(t),17,t,A_BRIGHT);ui_put(30,17,G_CHK,A_BRIGHT);}
    if(bs.have_w){char t[32],*e=t;e=fmt_fixed(e,bs.w10,0,1);copystr(e,"K Whetstones",16);ui_str(28-slen(t),19,t,A_BRIGHT);ui_put(30,19,G_CHK,A_BRIGHT);}
    {char t[100];
     copystr(t,"Determine CPU Speed (",sizeof t);{char c[23];copystr(c,hw.cpu,sizeof c);catstr(t,c,sizeof t);}catstr(t,")",sizeof t);ui_str(33,17,t,A_NORM);
     copystr(t,"Determine Math Speed (",sizeof t);catstr(t,hw.have_fpu?"x87 FPU":"no NPU",sizeof t);catstr(t,")",sizeof t);ui_str(33,19,t,A_NORM);}
    if(!bs.done&&!bs.aborted){
        char t[24],*e;
        ui_box_single(5,18,27,20,A_NORM);
        e=t;copystr(e,"Step ",8);e+=5;e=fmt_u(e,(u32)bs.step,0);copystr(e," of 10",8);
        ui_str(7,19,t,A_BRIGHT);
        ui_hfill(2,21,76,B_H,A_NORM);footer("ESC - Interrupt");
        ui_put(16+0,23,' ',A_NORM);
    }else{
        ui_hfill(2,21,76,B_H,A_NORM);
        ui_str(2,22,"Select Action:",A_NORM);
        if(bs.action[0])ui_str(17,22,bs.action,A_BRIGHT);
        if(bs.msg[0])ui_str(24,22,bs.msg,A_BRIGHT);
        {char t[16];int n=0;ui_put(2,23,'C',A_BRIGHT);ui_str(3,23,"-Compare to ",A_NORM);
         for(n=0;n<10&&ref->name[n];n++)t[n]=ref->name[n];t[n]=0;ui_str(15,23,t,A_NORM);}
        ui_put(27,23,'S',A_BRIGHT);ui_str(28,23,"-Save for Compare",A_NORM);
        ui_str(70,23,"ESC",A_BRIGHT);ui_str(73,23,"-Exit",A_NORM);
    }
}
/* count per second from a count and elapsed microseconds, safe in 32 bits */
static void run_bench_screen(void){
    int i,ok=0,k;u32 dl,wl,sumd=0,sumw=0;struct bench_result r;
    bs.level=0;bs.have_d=bs.have_w=0;bs.done=bs.aborted=0;bs.step=1;bs.action[0]=bs.msg[0]=0;bs.d=bs.w10=0;
    if(fake){bs.d=fake_d;bs.w10=fake_w10;bs.have_d=bs.have_w=1;bs.done=1;bs.step=10;pick_level();return;}
    ui_clear(A_NORM);draw_bench();ui_flush();
    dl=bench_dhry_loops_for(250);
    for(i=0;i<5;i++){u32 us;bs.step=i+1;draw_bench();ui_flush();
        if(ui_key_pending()&&ui_getkey()==K_ESC){bs.aborted=1;return;}
        us=bench_dhry_pass(dl,&ok);if(!ok||!us){bs.aborted=1;return;}
        sumd+=rate(dl,us);
    }
    r.dhrystones=sumd/5;r.dhry_ok=1;
    bs.d=muldiv(r.dhrystones,cfg.dscale,10000);bs.have_d=1;
    if(hw.have_fpu){
        wl=bench_whet_loops_for(250);
        for(i=0;i<5;i++){u32 us;bs.step=6+i;draw_bench();ui_flush();
            if(ui_key_pending()&&ui_getkey()==K_ESC){bs.aborted=1;return;}
            us=bench_whet_pass(wl,&ok);if(!ok||!us){bs.aborted=1;return;}
            sumw+=rate(wl*100u,us);   /* Whetstone K per second */
        }
        r.whet_kips=sumw/5;r.whet_ok=1;
        bs.w10=muldiv(r.whet_kips,cfg.wscale,1000);bs.have_w=1;
    }
    (void)k;
    bs.step=10;bs.done=1;pick_level();
}
static void notice(const char *l1,const char *l2){int w=slen(l1)>slen(l2)?slen(l1):slen(l2),x,y;
    x=(80-w-4)/2;y=10;
    for(int j=0;j<5;j++)ui_hfill(x,y+j,w+4,' ',A_NORM);
    ui_box_single(x,y,x+w+3,y+4,A_BRIGHT);ui_str(x+2,y+1,l1,A_BRIGHT);ui_str(x+2,y+2,l2,A_NORM);
    ui_str((80-20)/2,y+3,"Press any key",A_NORM);
}
static void draw_io(int cat);
static void draw_cat(int cat){if(cat==0)draw_bench();else draw_io(cat);}
static int prompt_name(int cat,char *out,int max){int n=0,k;out[0]=0;
    for(;;){int j;draw_cat(cat);
        for(j=0;j<5;j++)ui_hfill(10,9+j,60,' ',A_NORM);
        ui_box_single(10,9,69,13,A_BRIGHT);
        ui_str(12,10,"Enter description to save the result as:",A_BRIGHT);
        ui_hfill(12,11,40,'_',A_NORM);ui_str(12,11,out,A_BRIGHT);
        ui_str(12,12,"Return - Save \xFE ESC - Cancel",A_NORM);
        ui_flush();k=ui_getkey();
        if(k==K_ESC||k==K_QUIT)return 0;
        if(k==K_ENTER&&n>0)return 1;
        if(k==K_BS&&n>0)out[--n]=0;
        else if(k>=32&&k<127&&n<max-1&&n<27&&k!='|'){out[n++]=(char)k;out[n]=0;}
    }
}
static int pick_ref(int cat){int sel=0,i,k;
    for(i=0;i<cfg.nrefs;i++)if(streq(cfg.refs[i].name,cfg.baseline))sel=i;
    for(;;){int n=cfg.nrefs>12?12:cfg.nrefs,top=sel>=12?sel-11:0;
        draw_cat(cat);
        for(i=0;i<n+4;i++)ui_hfill(14,7+i,52,' ',A_NORM);
        ui_box_single(14,7,65,7+n+3,A_BRIGHT);ui_str(16,7," Compare to ",A_BRIGHT);
        for(i=0;i<n;i++){struct ref *r=&cfg.refs[top+i];char t[40],*e;int at=(top+i==sel)?A_SEL:A_MENU;
            ui_hfill(16,8+i,48,' ',at);clip_str(16,8+i,r->name,27,at);
            e=t;
            if(cat==0){e=fmt_u(e,r->dhry,0);ui_str(46,8+i,t,at);
                if(r->whet10){e=fmt_fixed(t,r->whet10,0,1);ui_str(56,8+i,t,at);}}
            else if(cat==1){if(r->vid){fmt_u(t,r->vid,0);ui_str(46,8+i,t,at);}}
            else{if(r->disk10){fmt_fixed(t,r->disk10,0,1);ui_str(46,8+i,t,at);}
                if(r->aseek10){fmt_fixed(t,r->aseek10,0,1);ui_str(56,8+i,t,at);}}
        }
        ui_str(16,8+n+1,"Return - Select \xFE ESC - Cancel",A_NORM);
        ui_flush();k=ui_getkey();
        if(k==K_ESC||k==K_QUIT)return -1;
        if(k==K_ENTER)return sel;
        if(k==K_UP&&sel>0)sel--;
        if(k==K_DOWN&&sel<cfg.nrefs-1)sel++;
    }
}
static void scr_bench(void){int k;
    run_bench_screen();
    for(;;){
        draw_bench();ui_flush();
        if(!bs.done&&!bs.aborted)return;
        k=ui_getkey();
        bs.msg[0]=0;
        if(k==K_ESC||k==K_QUIT)return;
        if(k=='r'||k=='R'){run_bench_screen();continue;}
        if(k=='c'||k=='C'){int s=pick_ref(0);bs.action[0]='C';bs.action[1]=0;
            if(s>=0){copystr(cfg.baseline,cfg.refs[s].name,sizeof cfg.baseline);
                if(conf_save()<0)copystr(bs.msg,"(could not write checkit.conf)",sizeof bs.msg);}}
        if((k=='s'||k=='S')&&bs.done){char nm[28];bs.action[0]='S';bs.action[1]=0;
            if(prompt_name(0,nm,28)){conf_add(nm,bs.d,bs.have_w?bs.w10:0);
                copystr(cfg.baseline,nm,sizeof cfg.baseline);
                if(conf_save()<0)copystr(bs.msg,"(could not write checkit.conf)",sizeof bs.msg);
                else copystr(bs.msg,"Saved.",sizeof bs.msg);}}
    }
}

/* ------------------------------------------------------------------ video and disk benchmark screens */
static struct iostate {
    int have_v,have_t,have_s,done,err,step,nsteps;
    u32 vid,k10,as10,ts10,dkb;
    char dev[8],action[4],msg[60];
} io;
static void boxtitle(int x,int y,const char *t){ui_put(x,y,' ',A_NORM);ui_str(x+1,y,t,A_BRIGHT);ui_put(x+1+slen(t),y,' ',A_NORM);}
/* kind 0: raw/1000 + "K";  1: raw/10 + "K";  2: raw/10 + "ms" */
static void axis2(int ybox,int yl,u32 step,int sp,int kind){int k;char t[16],*e;
    ui_put(13,ybox,B_LT,A_NORM);ui_str(13,yl,"0",A_NORM);
    for(k=1;13+k*sp<=75;k++){int x=13+k*sp,n;u32 v=step*(u32)k;
        ui_put(x,ybox,B_X,A_NORM);
        e=fmt_u(t,kind==0?v/1000:v/10,0);*e++=kind==2?'m':'K';if(kind==2)*e++='s';*e=0;n=slen(t);
        ui_str(x-(n-1)/2,yl,t,A_NORM);}
}
static void names(int y,const char *nm){ui_str(3,y,nm,A_NORM);ui_str(5,y+1,"Current",A_BRIGHT);}
static void nocmp(int y,const char *nm){char t[40];copystr(t,"(",sizeof t);catstr(t,nm,sizeof t);catstr(t," has no value for comparision)",sizeof t);ui_str(77-slen(t),y,t,A_BRIGHT);}
static void draw_io(int cat){
    struct ref *ref=conf_find(cfg.baseline);char nm[16],t[100],*e;int i;
    if(!ref)ref=&cfg.refs[0];
    for(i=0;i<10&&ref->name[i];i++)nm[i]=ref->name[i];nm[i]=0;
    frame(cat==1?"Video System Benchmark":"Hard Disk Benchmark");
    if(cat==1){
        ui_box_single(13,2,76,5,A_NORM);boxtitle(15,2,"BIOS VIDEO CPS");
        ui_box_single(13,9,76,12,A_NORM);boxtitle(15,9,"DIRECT VIDEO CPS");
        axis2(5,6,6000,12,0);axis2(12,13,40000,12,0);
    }else{
        ui_box_single(13,2,76,5,A_NORM);boxtitle(15,2,"TRANSFER SPEED");
        ui_box_single(13,8,76,11,A_NORM);boxtitle(15,8,"AVERAGE SEEK");
        ui_box_single(13,11,76,14,A_NORM);boxtitle(15,11,"TRACK SEEK");
        ui_put(13,11,B_LT,A_NORM);ui_put(76,11,B_RT,A_NORM);
        axis2(5,6,4000,12,1);axis2(14,15,200,12,2);
        for(i=1;13+i*12<=75;i++)ui_put(13+i*12,11,B_X,A_NORM);
    }
    if(io.done||io.err){
        const char *h=cat==1?"[ High Performance Display Adapter ]":"[ High Performance Hard Drive ]";
        if(io.done)ui_str(77-slen(h),1,h,A_BRIGHT);
        else ui_str(77-slen("[ Benchmarks Not Completed ]"),1,"[ Benchmarks Not Completed ]",A_BRIGHT);
        if(cat==1){
            names(3,nm);names(10,nm);
            if(streq(ref->name,"IBM PC-XT"))bar(3,677,6000,12,0x17);
            if(ref->vid)bar(10,ref->vid,40000,12,0x17);
            if(io.have_v)bar(11,io.vid,40000,12,0x1F);
            if(io.done){
                ui_str(77-slen("(Not measured by CheckIt for Linux)"),7,"(Not measured by CheckIt for Linux)",A_BRIGHT);
                if(io.have_v&&ref->vid){copystr(t,"Rating: ",sizeof t);e=fmt_fixed(t+8,muldiv(io.vid,100,ref->vid),0,2);
                    copystr(e," times ",20);e+=7;for(i=0;nm[i];i++)*e++=nm[i];*e=0;ui_str(77-slen(t),14,t,A_BRIGHT);}
                else if(io.have_v)nocmp(14,nm);}
        }else{
            names(3,nm);names(9,nm);names(12,nm);
            if(ref->disk10)bar(3,ref->disk10,4000,12,0x17);
            if(ref->aseek10)bar(9,ref->aseek10,200,12,0x17);
            if(ref->tseek10)bar(12,ref->tseek10,200,12,0x17);
            if(io.have_t)bar(4,io.k10,4000,12,0x1F);
            if(io.have_s){bar(10,io.as10,200,12,0x1F);bar(13,io.ts10,200,12,0x1F);}
            if(io.done){
                if(io.have_t&&ref->disk10){copystr(t,"Rating: ",sizeof t);e=fmt_fixed(t+8,muldiv(io.k10,100,ref->disk10),0,2);
                    copystr(e," times ",20);e+=7;for(i=0;nm[i];i++)*e++=nm[i];*e=0;ui_str(77-slen(t),7,t,A_BRIGHT);}
                else if(io.have_t)nocmp(7,nm);}
        }
    }
    /* result lines and check boxes */
    ui_box_single(29,16,31,20,A_NORM);ui_put(29,18,B_LT,A_NORM);ui_put(30,18,B_H,A_NORM);ui_put(31,18,B_RT,A_NORM);
    if(cat==1){
        copystr(t,"Determine BIOS Video Speed (not on Linux)",sizeof t);ui_str(33,17,t,A_NORM);
        copystr(t,"Determine Direct Video Speed (",sizeof t);
        if(hw.video[0]&&!begins(hw.video,"Not")){char c[17];copystr(c,hw.video,sizeof c);catstr(t,c,sizeof t);}else catstr(t,"VGA",sizeof t);
        catstr(t,")",sizeof t);ui_str(33,19,t,A_NORM);
        if(io.have_v){e=fmt_u(t,io.vid,0);copystr(e," Characters/Second",24);ui_str(28-slen(t),19,t,A_BRIGHT);ui_put(30,19,G_CHK,A_BRIGHT);}
    }else{
        copystr(t,"Determine Transfer Speed (",sizeof t);
        if(io.dev[0]){catstr(t,io.dev,sizeof t);catstr(t,": ",sizeof t);{char b[16];fmt_u(b,128,0);catstr(t,b,sizeof t);}catstr(t,"K blocks",sizeof t);}else catstr(t,"no disk",sizeof t);
        catstr(t,")",sizeof t);ui_str(33,17,t,A_NORM);
        ui_str(33,19,"Determine Average and Track Seek Times",A_NORM);
        if(io.have_t){e=fmt_fixed(t,io.k10,0,1);copystr(e,"K/Second",12);ui_str(28-slen(t),17,t,A_BRIGHT);ui_put(30,17,G_CHK,A_BRIGHT);}
        if(io.have_s){e=fmt_fixed(t,io.as10,0,1);copystr(e,"ms, ",6);e+=4;e=fmt_fixed(e,io.ts10,0,1);copystr(e,"ms",4);ui_str(28-slen(t),19,t,A_BRIGHT);ui_put(30,19,G_CHK,A_BRIGHT);}
    }
    if(!io.done&&!io.err){
        ui_box_single(5,18,27,20,A_NORM);
        e=t;copystr(e,"Step ",8);e+=5;e=fmt_u(e,(u32)io.step,0);copystr(e," of ",8);e+=4;e=fmt_u(e,(u32)io.nsteps,0);
        ui_str(7,19,t,A_BRIGHT);
        ui_hfill(2,21,76,B_H,A_NORM);footer("Please wait");
    }else{
        ui_hfill(2,21,76,B_H,A_NORM);
        ui_str(2,22,"Select Action:",A_NORM);
        if(io.action[0])ui_str(17,22,io.action,A_BRIGHT);
        if(io.msg[0])ui_str(24,22,io.msg,A_BRIGHT);
        ui_put(2,23,'C',A_BRIGHT);ui_str(3,23,"-Compare to ",A_NORM);ui_str(15,23,nm,A_NORM);
        ui_put(27,23,'S',A_BRIGHT);ui_str(28,23,"-Save for Compare",A_NORM);
        ui_str(70,23,"ESC",A_BRIGHT);ui_str(73,23,"-Exit",A_NORM);
    }
}
static int io_fake=0;
static void run_io(int cat){u32 v,a,b;int r;
    io.have_v=io.have_t=io.have_s=io.done=io.err=0;io.step=1;io.nsteps=cat==1?1:2;io.action[0]=io.msg[0]=0;io.dev[0]=0;
    if(io_fake){if(cat==1){io.vid=271087;io.have_v=1;}else{copystr(io.dev,"hda",8);io.k10=25687;io.as10=1;io.ts10=1;io.have_t=io.have_s=1;}io.done=1;return;}
    draw_io(cat);ui_flush();
    if(cat==1){
        r=iob_video(&v);ui_repaint();
        if(r<0){io.err=1;copystr(io.msg,r==-1?"(no access to video memory: run as root)":"(video test failed)",sizeof io.msg);return;}
        io.vid=muldiv(v,cfg.vscale,10000);io.have_v=1;io.done=1;return;
    }
    if(iob_disk_open(io.dev,&io.dkb)<0){io.err=1;io.dev[0]=0;copystr(io.msg,"(no readable hard disk: run as root)",sizeof io.msg);return;}
    draw_io(cat);ui_flush();
    if(iob_disk_transfer(&v)<0){io.err=1;copystr(io.msg,"(disk read failed)",sizeof io.msg);return;}
    io.k10=muldiv(v,cfg.kscale,10000);io.have_t=1;io.step=2;draw_io(cat);ui_flush();
    if(iob_disk_seek(&a,&b)<0){io.err=1;copystr(io.msg,"(seek test failed)",sizeof io.msg);return;}
    io.as10=a;io.ts10=b;io.have_s=1;io.done=1;
}
static void scr_io(int cat){int k;
    run_io(cat);
    for(;;){
        draw_io(cat);ui_flush();
        k=ui_getkey();io.msg[0]=0;
        if(k==K_ESC||k==K_QUIT)return;
        if(k=='r'||k=='R'){run_io(cat);continue;}
        if(k=='c'||k=='C'){int s=pick_ref(cat);io.action[0]='C';io.action[1]=0;
            if(s>=0){copystr(cfg.baseline,cfg.refs[s].name,sizeof cfg.baseline);
                if(conf_save()<0)copystr(io.msg,"(could not write checkit.conf)",sizeof io.msg);}}
        if((k=='s'||k=='S')&&io.done){char nm[28];io.action[0]='S';io.action[1]=0;
            if(prompt_name(cat,nm,28)){struct ref *r=conf_slot(nm);
                if(r){if(cat==1)r->vid=io.vid;else{r->disk10=io.k10;r->aseek10=io.as10;r->tseek10=io.ts10;}
                    copystr(cfg.baseline,nm,sizeof cfg.baseline);
                    if(conf_save()<0)copystr(io.msg,"(could not write checkit.conf)",sizeof io.msg);
                    else copystr(io.msg,"Saved.",sizeof io.msg);}}}
    }
}
static void scr_refs(void){int k,sel=0,i;
    for(;;){int n=cfg.nrefs>13?13:cfg.nrefs;
        menubar(2);panel("Reference Systems");
        ui_str(7,5,"Name",A_NORM);ui_str(40,5,"Dhrystones",A_NORM);ui_str(54,5,"Whetstones",A_NORM);
        for(i=0;i<n;i++){struct ref *r=&cfg.refs[i];char t[24];int at=i==sel?A_SEL:A_BRIGHT;
            ui_hfill(7,7+i,66,' ',at);clip_str(7,7+i,r->name,27,at);
            fmt_u(t,r->dhry,0);ui_str(40,7+i,t,at);
            if(r->whet10){fmt_fixed(t,r->whet10,0,1);catstr(t,"K",24);ui_str(54,7+i,t,at);}
            if(streq(r->name,cfg.baseline))ui_str(70,7+i,"*",at);
        }
        footer("Return - Make Baseline \xFE Del - Remove \xFE ESC - Cancel");
        ui_flush();k=ui_getkey();
        if(k==K_ESC||k==K_QUIT)return;
        if(k==K_UP&&sel>0)sel--;
        if(k==K_DOWN&&sel<cfg.nrefs-1)sel++;
        if(k==K_ENTER){copystr(cfg.baseline,cfg.refs[sel].name,sizeof cfg.baseline);conf_save();}
        if((k=='d'||k=='D'||k==0x7f)&&cfg.nrefs>1&&!streq(cfg.refs[sel].name,"IBM PC-XT")){
            for(i=sel;i<cfg.nrefs-1;i++)cfg.refs[i]=cfg.refs[i+1];cfg.nrefs--;
            if(!conf_find(cfg.baseline))copystr(cfg.baseline,"IBM PC-XT",sizeof cfg.baseline);
            if(sel>=cfg.nrefs)sel=cfg.nrefs-1;conf_save();}
    }
}
static void fmt4(char *d,u32 v){char *e=fmt_u(d,v/10000,0);u32 f=v%10000;
    *e++='.';*e++=(char)('0'+f/1000);*e++=(char)('0'+f/100%10);*e++=(char)('0'+f/10%10);*e++=(char)('0'+f%10);*e=0;}
static void scr_calib(void){char a[24],b[24];int k;
    for(;;){menubar(2);panel("Calibration");
        fmt4(a,cfg.dscale);fmt4(b,cfg.wscale);
        lab(30,7,"Dhrystone scale:",a,20);lab(30,8,"Whetstone scale:",b,20);
        fmt4(a,cfg.vscale);fmt4(b,cfg.kscale);lab(30,9,"Video scale:",a,20);lab(30,10,"Disk scale:",b,20);
        ui_str(7,12,"Raw Linux results are multiplied by these factors to give",A_NORM);
        ui_str(7,13,"DOS CheckIt units.",A_NORM);
        ui_str(7,15,"Set them in /usr/local/etc/checkit.conf:",A_NORM);ui_str(7,16,"dhry_scale, whet_scale, vid_scale, disk_scale.",A_NORM);
        ui_str(7,17,"scale = (DOS CheckIt result) / (raw Linux result),",A_NORM);
        ui_str(7,18,"measured on the same machine.",A_NORM);
        footer("ESC - Cancel");ui_flush();k=ui_getkey();if(k==K_ESC||k==K_QUIT)return;}
}

/* ------------------------------------------------------------------ interactive loop */
static void draw_menu_screen(int m,int sel,int open){
    menubar(m);
    statusbar(describe(m,sel));
    if(open)dropdown(m,sel);
}
static int run_item(int m,int s){int k,off=0;
    if(m==0){
        if(s==2)load_lines("/proc/interrupts");
        else if(s==1)load_lines("/proc/iomem");
        else if(s==4)load_lines("/proc/devices");
        for(;;){menubar(m);
            switch(s){case 0:scr_config();break;
                case 1:scr_textfile("Memory Map","/proc/iomem",off,"/proc/iomem is not available on this kernel.");break;
                case 2:scr_irq();break;case 3:scr_cmos();break;
                default:scr_textfile("Device Drivers","/proc/devices",off,"/proc/devices is not available.");}
            ui_flush();k=ui_getkey();
            if(k==K_ESC||k==K_QUIT||k==K_ENTER)return 0;
            if(k==K_DOWN&&off<nlines-16)off++;if(k==K_UP&&off>0)off--;
            if(k==K_PGDN&&off<nlines-16)off+=15;if(k==K_PGUP)off=off>15?off-15:0;
        }
    }
    if(m==1&&s==0){scr_bench();return 0;}
    if(m==1){scr_io(s);return 0;}
    if(m==2){if(s==0)scr_refs();else scr_calib();return 0;}
    if(m==3)return 1;
    menubar(m);statusbar(describe(m,s));notice("This benchmark is not available in","CheckIt for Linux yet.");ui_flush();
    k=ui_getkey();(void)k;return 0;
}
static int interactive(void){int m=0,sel=0,open=1,k;
    for(;;){
        draw_menu_screen(m,sel,open);ui_flush();k=ui_getkey();
        if(k==K_QUIT)return 0;
        if(k==K_LEFT){m=(m+NMENU-1)%NMENU;sel=0;}
        else if(k==K_RIGHT){m=(m+1)%NMENU;sel=0;}
        else if(k==K_DOWN){if(!open)open=1;else sel=(sel+1)%it_n[m];}
        else if(k==K_UP){if(open)sel=(sel+it_n[m]-1)%it_n[m];}
        else if(k==K_ESC){if(open)open=0;}
        else if(k==K_ENTER){if(!open)open=1;else if(run_item(m,sel))return 0;}
        else if(k=='\t'){m=(m+1)%NMENU;sel=0;}
    }
}

/* ------------------------------------------------------------------ command line */
static void say_num(const char *label,u32 v,const char *suffix){char t[16];putstr(label);fmt_u(t,v,0);putstr(t);putline(suffix);}
static void cli_info(void){int i;
    putline("CheckIt for Linux " VERSION " -- hardware reported by this system");
    putstr("Kernel version : ");putline(hw.kernel);
    putstr("Processor type : ");putline(hw.cpu);
    putstr("CPU speed      : ");putline(hw.mhz);
    putstr("Math coprocessor: ");putline(hw.fpu);
    putstr("Installed memory: ");putline(hw.installed);
    putstr("Linux usable   : ");putline(hw.usable);
    putstr("Swap space     : ");putline(hw.swap);
    putstr("BIOS date      : ");putline(hw.bios_date);
    putstr("Video chipset  : ");putline(hw.video);
    putstr("Video RAM size : ");putline(hw.vram);
    for(i=0;i<hw.nhd;i++){putstr("Hard drive      : ");putline(hw.hd[i]);}
    putstr("Parallel ports : ");putline(hw.par);
    putstr("Serial ports   : ");putline(hw.ser);
}
static void cli_bench(int quick,const char *save){struct bench_result r;u32 d=0,w10=0;char t[24];
    putline("Running Dhrystone 2.1 and Whetstone ...");
    run_benchmarks(&r,quick,hw.have_fpu);
    putstr("Raw Linux   : ");fmt_u(t,r.dhrystones,0);putstr(t);putstr(" Dhrystones/s, ");
    if(r.whet_ok){fmt_u(t,r.whet_kips,0);putstr(t);putline("K Whetstones");}else putline("no Whetstone result");
    apply_scale(&r,&d,&w10);
    putstr("CheckIt units: ");fmt_u(t,d,0);putstr(t);putstr(" Dhrystones, ");
    if(r.whet_ok){fmt_fixed(t,w10,0,1);putstr(t);putline("K Whetstones");}else putline("n/a");
    if(save){if(conf_add(save,d,r.whet_ok?w10:0)<0||conf_save()<0)putline("Could not write the configuration file.");
        else{putstr("Saved reference \"");putstr(save);putstr("\" in ");putline(conf_path);}}
}
static void cli_list(void){int i;char t[24];
    putstr("Configuration: ");putline(conf_path);
    for(i=0;i<cfg.nrefs;i++){struct ref *r=&cfg.refs[i];
        putstr(streq(r->name,cfg.baseline)?"* ":"  ");putstr(r->name);putstr(" | ");fmt_u(t,r->dhry,0);putstr(t);
        putstr(" | ");if(r->whet10){fmt_fixed(t,r->whet10,0,1);putline(t);}else putline("-");}
    (void)say_num;
}
static int cli_io(int cat){u32 a,b,c;char t[24],dev[8];u32 kb;
    if(cat==1){
        if(iob_video(&a)<0){putline("Cannot test video: needs root and /dev/mem.");return 1;}
        putstr("Direct video: ");fmt_u(t,a,0);putstr(t);putstr(" chars/s raw, ");fmt_u(t,muldiv(a,cfg.vscale,10000),0);putline(t);return 0;}
    if(iob_disk_open(dev,&kb)<0){putline("No readable hard disk (needs root).");return 1;}
    putstr("Disk: /dev/");putstr(dev);putstr("  ");fmt_u(t,kb,0);putstr(t);putline("K");
    if(iob_disk_transfer(&a)<0){putline("Transfer test failed.");return 1;}
    putstr("Transfer: ");fmt_fixed(t,a,0,1);putstr(t);putstr("K/s raw, ");fmt_fixed(t,muldiv(a,cfg.kscale,10000),0,1);putline(t);
    if(iob_disk_seek(&b,&c)<0){putline("Seek test failed.");return 1;}
    putstr("Average seek: ");fmt_fixed(t,b,0,1);putstr(t);putstr("ms   Track seek: ");fmt_fixed(t,c,0,1);putstr(t);putline("ms");
    return 0;
}
static u32 atou(const char *s){u32 n=0;while(*s>='0'&&*s<='9')n=n*10+(u32)(*s++-'0');return n;}
static int selftest(void){int ok=1;
    if(!dhry_check()){putline("FAIL: Dhrystone self-check");ok=0;}else putline("ok: Dhrystone self-check");
    if(muldiv(4604,100,344)!=1338){putline("FAIL: rating arithmetic");ok=0;}else putline("ok: rating arithmetic (4604/344 = 13.38)");
    {   /* WD90C24A on the ThinkPad 755C: CRTC 31h-3Fh, GR 0Fh and GR 0Bh exactly as dumped */
        static const u8 id[15]={0x57,0x44,0x39,0x30,0x43,0x32,0x34,0x41,0x52,0x45,0x56,0x42,0x32,0x39,0x33};
        char nm[40],vr[40];wd_decode(id,0x05,0xC5,nm,sizeof nm,vr,sizeof vr);
        if(!streq(nm,"WD90C24A rev B")||!streq(vr,"1024K")){putline("FAIL: WD90C24A decode");ok=0;}
        else putline("ok: WD90C24A decode (755C register dump -> WD90C24A rev B, 1024K)");
        wd_decode(id,0x00,0xC5,nm,sizeof nm,vr,sizeof vr);
        if(!begins(vr,"Not detected")){putline("FAIL: locked registers must not report a size");ok=0;}
    }
    return ok?0:1;
}
static void usage(void){
    putline("CheckIt for Linux " VERSION);
    putline("  checkit                     interactive screen");
    putline("  checkit --info              hardware summary");
    putline("  checkit --bench [--quick]   run benchmarks, print results");
    putline("  checkit --save NAME         run benchmarks and store as reference NAME");
    putline("  checkit --baseline NAME     choose the reference benchmarks compare against");
    putline("  checkit --list              show reference systems");
    putline("  checkit --conf FILE         use FILE instead of /usr/local/etc/checkit.conf");
    putline("  checkit --mode cp437|utf8|dec   force the terminal drawing mode");
    putline("  checkit --detect            report the terminal type");
    putline("  checkit --vbios             print text strings from the video BIOS ROM (root)");
    putline("  checkit --vga-regs          dump VGA registers, read only (root)");
    putline("  checkit --video             measure direct video speed (root)");
    putline("  checkit --disk              measure disk transfer and seek times (root, read only)");
    putline("  checkit --selftest");
}
int main(int argc,char **argv,char **envp){int i;const char *save=0,*dump=0;int do_bench=0,quick=0,info=0,list=0,test=0,detect=0;const char *base=0;
    set_env(envp);
    for(i=1;i<argc;i++){const char *a=argv[i];
        if(streq(a,"--info"))info=1;
        else if(streq(a,"--bench"))do_bench=1;
        else if(streq(a,"--quick"))quick=1;
        else if(streq(a,"--list"))list=1;
        else if(streq(a,"--video")){conf_load();hw_scan();return cli_io(1);}
        else if(streq(a,"--disk")){conf_load();hw_scan();return cli_io(2);}
        else if(streq(a,"--selftest"))test=1;
        else if(streq(a,"--detect"))detect=1;
        else if(streq(a,"--vbios")){dump_vbios();return 0;}
        else if(streq(a,"--vga-regs")){dump_vga_regs();return 0;}
        else if(streq(a,"--mem")&&i+1<argc)mem_path=argv[++i];
        else if(streq(a,"--version")){putline("checkit-linux " VERSION);return 0;}
        else if(streq(a,"--save")&&i+1<argc){save=argv[++i];do_bench=1;}
        else if(streq(a,"--baseline")&&i+1<argc)base=argv[++i];
        else if(streq(a,"--conf")&&i+1<argc)conf_path=argv[++i];
        else if(streq(a,"--mode")&&i+1<argc){const char *m=argv[++i];
            ui_force_mode=streq(m,"cp437")?UM_CP437:streq(m,"utf8")?UM_UTF8:streq(m,"dec")?UM_DEC:-1;}
        else if(streq(a,"--dump-screen")&&i+1<argc)dump=argv[++i];
        else if(streq(a,"--fake")&&i+2<argc){fake=1;fake_d=atou(argv[i+1]);fake_w10=atou(argv[i+2]);i+=2;}
        else{usage();return streq(a,"--help")?0:2;}
    }
    conf_load();hw_scan();
    if(base){if(!conf_find(base)){putline("No such reference system. Use --list.");return 1;}
        copystr(cfg.baseline,base,sizeof cfg.baseline);if(conf_save()<0){putline("Could not write the configuration file.");return 1;}
        putstr("Baseline is now ");putline(base);return 0;}
    if(test)return selftest();
    if(detect){char name[40],rep[40];ui_detect_terminal(name,sizeof name,rep,sizeof rep);
        putstr("Terminal: ");putline(name);return 0;}
    if(info){cli_info();return 0;}
    if(list){cli_list();return 0;}
    if(do_bench){cli_bench(quick,save);return 0;}
    if(dump){   /* render one screen to stdout as hex (used to verify geometry against screenshots) */
        ui_clear(A_NORM);
        if(streq(dump,"config")){menubar(0);scr_config();}
        else if(begins(dump,"menu")){int m=dump[4]==':'?dump[5]-'0':0,sl=dump[4]==':'?dump[7]-'0':0;draw_menu_screen(m,sl,1);}
        else if(streq(dump,"bench")){if(!fake){fake=1;fake_d=4604;fake_w10=22429;}run_bench_screen();draw_bench();}
        else if(streq(dump,"video")){io_fake=1;run_io(1);draw_io(1);}
        else if(streq(dump,"disk")){io_fake=1;run_io(2);draw_io(2);}
        else if(streq(dump,"bench-run")){bs.level=0;bs.have_d=1;bs.d=4604;bs.have_w=0;bs.step=8;bs.done=bs.aborted=0;draw_bench();}
        else{usage();return 2;}
        ui_dump();return 0;
    }
    if(!ui_open()){putline("CheckIt needs an interactive terminal.");return 1;}
    interactive();
    ui_close();
    return 0;
}
