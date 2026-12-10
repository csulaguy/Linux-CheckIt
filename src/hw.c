/* Hardware discovery from /proc, the kernel log, CMOS and the BIOS ROM. Everything is
 * optional: when a source is missing the field says so instead of guessing. */
#include "checkit.h"
struct hw hw;
static char buf1[8192], buf2[16384];

const char *mem_path="/dev/mem";
static int physread(u32 addr,void *dst,int n){int fd=sys3(5,(iptr)mem_path,0,0),r;
    if(fd<0)return -1;
    if(sys3(19,fd,(iptr)addr,0)!=(int)addr){sys3(6,fd,0,0);return -1;}
    r=sys3(3,fd,(iptr)dst,n);sys3(6,fd,0,0);return r==n?0:-1;
}
static int inb(u16 port){u8 v;__asm__ volatile("inb %1,%0":"=a"(v):"d"(port));return v;}
static void outb(u16 port,u8 v){__asm__ volatile("outb %0,%1"::"a"(v),"d"(port):"memory");}
int cmos_read(u8 out[128]){int i;
    if(sys3(101,0x70,2,1)<0)return -1;          /* ioperm(0x70,2,1) */
    for(i=0;i<128;i++){outb(0x70,(u8)i);out[i]=(u8)inb(0x71);}
    outb(0x70,0x0F);                            /* leave index at the shutdown byte, NMI enabled */
    return 0;
}
/* value of "key:" or "key" in a /proc style "key : value" text, trimmed, into out */
static int getkey(const char *text,const char *key,char *out,int max){const char *p=text;int i;
    while(*p){const char *ln=p;
        while(*p&&*p!='\n')p++;
        if(begins(ln,key)){const char *q=ln+slen(key);
            while(*q==' '||*q=='\t')q++;
            if(*q==':'){q++;while(*q==' '||*q=='\t')q++;
                for(i=0;i<max-1&&q+i<p&&q[i]!='\r';i++)out[i]=q[i];
                while(i>0&&out[i-1]==' ')i--;
                out[i]=0;return 1;}}
        if(*p)p++;
    }
    return 0;
}
static u32 numof(const char *s){u32 n=0;while(*s==' ')s++;while(*s>='0'&&*s<='9')n=n*10+(u32)(*s++-'0');return n;}
static void kb(char *dst,u32 k){char *e=fmt_u(dst,k,0);*e++='K';*e=0;}

static void scan_cpu(void){char t[80];
    copystr(hw.cpu,"Not identified",sizeof hw.cpu);copystr(hw.mhz,"Not reported",sizeof hw.mhz);
    copystr(hw.fpu,"Unknown",sizeof hw.fpu);hw.have_fpu=0;
    if(file_read("/proc/cpuinfo",buf1,sizeof buf1)<=0)return;
    if(!getkey(buf1,"model name",hw.cpu,sizeof hw.cpu)){
        char fam[16]="",mod[16]="",ven[24]="";
        getkey(buf1,"vendor_id",ven,sizeof ven);getkey(buf1,"cpu family",fam,sizeof fam);getkey(buf1,"model",mod,sizeof mod);
        if(fam[0]){hw.cpu[0]=0;catstr(hw.cpu,ven,sizeof hw.cpu);catstr(hw.cpu," family ",sizeof hw.cpu);
            catstr(hw.cpu,fam,sizeof hw.cpu);catstr(hw.cpu," model ",sizeof hw.cpu);catstr(hw.cpu,mod,sizeof hw.cpu);}
    }
    if(getkey(buf1,"cpu MHz",t,sizeof t)){copystr(hw.mhz,t,sizeof hw.mhz);catstr(hw.mhz," MHz",sizeof hw.mhz);}
    else if(getkey(buf1,"bogomips",t,sizeof t)||getkey(buf1,"BogoMIPS",t,sizeof t)){copystr(hw.mhz,t,sizeof hw.mhz);catstr(hw.mhz," BogoMIPS",sizeof hw.mhz);}
    if(getkey(buf1,"fpu",t,sizeof t)){hw.have_fpu=streq(t,"yes");copystr(hw.fpu,hw.have_fpu?"Present":"Not present",sizeof hw.fpu);}
}
static void scan_mem(void){char t[48];int n;const char *p;u32 inst=0,avail=0,usable=0;
    copystr(hw.installed,"Not reported",sizeof hw.installed);copystr(hw.usable,"Not reported",sizeof hw.usable);
    copystr(hw.swap,"None",sizeof hw.swap);
    if(file_read("/proc/meminfo",buf1,sizeof buf1)>0){
        if(getkey(buf1,"MemTotal",t,sizeof t)){usable=numof(t);kb(hw.usable,usable);}
        if(getkey(buf1,"SwapTotal",t,sizeof t)&&numof(t))kb(hw.swap,numof(t));
    }
    /* The boot message "Memory: 33928k/36864k available (...)" carries the installed size. */
    n=sys3(103,3,(iptr)buf2,(iptr)(sizeof buf2-1));          /* syslog(SYSLOG_ACTION_READ_ALL) */
    if(n<=0)n=file_read("/var/log/dmesg",buf2,sizeof buf2); else buf2[n]=0;
    if(n>0){p=buf2;
        while(*p){if(begins(p,"Memory: ")){const char *q=p+8;avail=numof(q);
                while(*q>='0'&&*q<='9')q++;
                if(q[0]=='k'&&q[1]=='/'){inst=numof(q+2);break;}}
            p++;}
    }
    if(inst>=usable&&inst)kb(hw.installed,inst);
}
/* model names first, then vendors: the first key that appears in the ROM wins */
static const char *vkeys[]={"WD90C","ET4000","ET3000","ET6000","TVGA","CL-GD","S3 Trio","S3 86C","Oak Tech","OTI-",
 "82C45","65545","65535","65530","Western Digital","WESTERN DIGITAL","Paradise","PARADISE","Tseng","Cirrus","CIRRUS",
 "Trident","TRIDENT","Chips and Tech","Matrox","Genoa","Video Seven","VIDEO 7","Realtek","Alliance","Avance","NeoMagic",
 "Acumos","Number Nine","Orchid","Headland","Weitek","ATI ",0};
static int printable(u8 c){return c>=32&&c<127;}
static void vbios_name(void){static u8 rom[0x8000];int i,k;
    if(physread(0xC0000,rom,sizeof rom)<0||rom[0]!=0x55||rom[1]!=0xAA)return;
    for(k=0;vkeys[k];k++)for(i=0;i<(int)sizeof rom-8;i++){int n=slen(vkeys[k]),j;
        for(j=0;j<n&&rom[i+j]==(u8)vkeys[k][j];j++);
        if(j==n){int e=i,o=0;
            while(e<(int)sizeof rom&&e-i<44&&printable(rom[e]))e++;
            while(i<e&&o<44)hw.video[o++]=(char)rom[i++];
            while(o>0&&hw.video[o-1]==' ')o--;hw.video[o]=0;
            return;}
    }
}
void dump_vbios(void){static u8 rom[0x8000];int i=0,n;char t[8];
    if(physread(0xC0000,rom,sizeof rom)<0){putline("Cannot read video BIOS (needs root and /dev/mem).");return;}
    putstr("ROM signature: ");fmt_hex(t,rom[0],2);putstr(t);fmt_hex(t,rom[1],2);putline(t);
    while(i<(int)sizeof rom){int s=i;while(i<(int)sizeof rom&&printable(rom[i]))i++;n=i-s;
        if(n>=8){char l[80];int c=n>78?78:n;copystr(l,"",1);{int q;for(q=0;q<c;q++)l[q]=(char)rom[s+q];l[c]=0;}putline(l);}
        i++;}
}
void dump_vga_regs(void){int i,j;u16 crt;u8 misc,save;char t[8];
    if(sys3(101,0x3B0,0x30,1)<0){putline("Needs root (ioperm failed).");return;}
    misc=(u8)inb(0x3CC);crt=(misc&1)?0x3D4:0x3B4;
    putstr("Misc output: ");fmt_hex(t,misc,2);putline(t);
    save=(u8)inb(0x3C4);
    putline("Sequencer 00-1F");for(i=0;i<0x20;i++){outb(0x3C4,(u8)i);fmt_hex(t,(u8)inb(0x3C5),2);putstr(t);putstr((i&15)==15?"\n":" ");}
    outb(0x3C4,save);save=(u8)inb(0x3CE);
    putline("Graphics 00-1F");for(i=0;i<0x20;i++){outb(0x3CE,(u8)i);fmt_hex(t,(u8)inb(0x3CF),2);putstr(t);putstr((i&15)==15?"\n":" ");}
    outb(0x3CE,save);save=(u8)inb(crt);
    putline("CRTC 00-3F");for(i=0;i<0x40;i++){outb(crt,(u8)i);fmt_hex(t,(u8)inb(crt+1),2);putstr(t);putstr((i&15)==15?"\n":" ");}
    outb(crt,save);(void)j;
}
/* WD90C2x: ID text in CRTC 31h-3Fh ("WD90C24A" + "REV" + letter ...); PR1 (GR 0Bh) bits 7-6 = memory
 * (0,1 = 256K, 2 = 512K, 3 = 1M), valid only while PR5 (GR 0Fh) low bits = 5 (extended regs unlocked). */
void wd_decode(const u8 id[15],u8 pr5,u8 pr1,char *name,int nmax,char *vram,int vmax){int n=7;
    name[0]=0;
    if(!(id[0]=='W'&&id[1]=='D'&&id[2]=='9'&&id[3]>='0'&&id[3]<='9'&&id[4]=='C'))return;   /* WD90C24A (755C), WD92C24A (755CE) */
    if(id[7]>='A'&&id[7]<='Z'&&id[8]=='R')n=8;
    {int i;for(i=0;i<n&&i<nmax-1;i++)name[i]=(char)id[i];name[n<nmax-1?n:nmax-1]=0;}
    if(id[n]=='R'&&id[n+1]=='E'&&id[n+2]=='V'&&id[n+3]>='A'&&id[n+3]<='Z'){
        catstr(name," rev ",nmax);{char r[2];r[0]=(char)id[n+3];r[1]=0;catstr(name,r,nmax);}}
    if((pr5&7)!=5){copystr(vram,"Not detected (registers locked)",vmax);return;}
    switch(pr1>>6){case 0:case 1:copystr(vram,"256K",vmax);break;case 2:copystr(vram,"512K",vmax);break;default:copystr(vram,"1024K",vmax);}
}
static int gr_read(u8 idx){u8 save=(u8)inb(0x3CE),v;outb(0x3CE,idx);v=(u8)inb(0x3CF);outb(0x3CE,save);return v;}
static void wd_probe(void){u8 id[15],misc;u16 crt;int i;char name[40],vram[40];
    if(sys3(101,0x3B0,0x30,1)<0)return;                /* needs root; reads only */
    misc=(u8)inb(0x3CC);crt=(misc&1)?0x3D4:0x3B4;
    {u8 save=(u8)inb(crt);for(i=0;i<15;i++){outb(crt,(u8)(0x31+i));id[i]=(u8)inb(crt+1);}outb(crt,save);}
    wd_decode(id,(u8)gr_read(0x0F),(u8)gr_read(0x0B),name,sizeof name,vram,sizeof vram);
    if(name[0]){copystr(hw.video,name,sizeof hw.video);copystr(hw.vram,vram,sizeof hw.vram);}
}
static void scan_video(void){char *p=buf1;
    copystr(hw.video,"Not reported by kernel",sizeof hw.video);
    copystr(hw.vram,"Not detected",sizeof hw.vram);
    if(file_read("/proc/pci",buf1,sizeof buf1)<=0){vbios_name();if(streq(hw.video,"Not reported by kernel"))wd_probe();return;}
    while(*p){char *e=p;int i=0;
        while(*e&&*e!='\n')e++;
        if(contains(p,"VGA compatible controller")||contains(p,"VGA")){
            const char *q=p;const char *c=0;
            while(*q&&*q!='\n'){if(*q==':'&&!c&&begins(q,": VGA"))c=q;q++;}
            if(c){c+=2;while(i<(int)sizeof hw.video-1&&c+i<e){hw.video[i]=c[i];i++;}hw.video[i]=0;return;}
        }
        p=*e?e+1:e;
    }
    vbios_name();
    if(streq(hw.video,"Not reported by kernel"))wd_probe();
}
static void scan_disks(void){int i;static const char L[4]={'a','b','c','d'};char path[40],t[64];
    hw.nhd=0;
    for(i=0;i<4;i++){
        copystr(path,"/proc/ide/hd",sizeof path);path[12]=L[i];path[13]=0;catstr(path,"/model",sizeof path);
        if(file_read(path,t,sizeof t)>0){int n=slen(t);while(n>0&&(t[n-1]=='\n'||t[n-1]==' '))t[--n]=0;
            copystr(path,"/proc/ide/hd",sizeof path);path[12]=L[i];path[13]=0;catstr(path,"/media",sizeof path);
            { char m[24];int isdisk=1;if(file_read(path,m,sizeof m)>0)isdisk=begins(m,"disk");
              if(isdisk&&hw.nhd<4){char sz[24]="",*e;u32 blocks;
                copystr(path,"/proc/ide/hd",sizeof path);path[12]=L[i];path[13]=0;catstr(path,"/capacity",sizeof path);
                if(file_read(path,sz,sizeof sz)>0){blocks=numof(sz);
                    hw.hd[hw.nhd][0]='h';hw.hd[hw.nhd][1]='d';hw.hd[hw.nhd][2]=L[i];hw.hd[hw.nhd][3]=0;
                    catstr(hw.hd[hw.nhd],": ",64);catstr(hw.hd[hw.nhd],t,64);catstr(hw.hd[hw.nhd]," = ",64);
                    e=hw.hd[hw.nhd]+slen(hw.hd[hw.nhd]);e=fmt_u(e,blocks/2048,0);*e++='M';*e=0;
                }else{hw.hd[hw.nhd][0]='h';hw.hd[hw.nhd][1]='d';hw.hd[hw.nhd][2]=L[i];hw.hd[hw.nhd][3]=0;
                    catstr(hw.hd[hw.nhd],": ",64);catstr(hw.hd[hw.nhd],t,64);}
                hw.nhd++;}
            }
        }
    }
}
static void scan_bios(void){int fd;char d[9];
    copystr(hw.bios_date,"Not readable",sizeof hw.bios_date);
    fd=sys3(5,(iptr)"/dev/mem",0,0);if(fd<0)return;
    if(sys3(19,fd,0xFFFF5,0)==0xFFFF5&&sys3(3,fd,(iptr)d,8)==8){d[8]=0;
        if(d[2]=='/'&&d[5]=='/')copystr(hw.bios_date,d,sizeof hw.bios_date);}
    sys3(6,fd,0,0);
}
static void ports_bda(void){u16 w[8];int i,np=0,ns=0;char h[8];
    hw.par[0]=0;hw.ser[0]=0;
    if(physread(0x400,w,16)<0)return;
    for(i=0;i<4;i++)if(w[i]){if(ns)catstr(hw.ser,", ",sizeof hw.ser);catstr(hw.ser,"COM",sizeof hw.ser);
        {char n[2];n[0]=(char)('1'+i);n[1]=0;catstr(hw.ser,n,sizeof hw.ser);}catstr(hw.ser,"=",sizeof hw.ser);
        fmt_hex(h,w[i],4);{const char *s=h;while(*s=='0'&&s[1])s++;catstr(hw.ser,s,sizeof hw.ser);}catstr(hw.ser,"h",sizeof hw.ser);ns++;}
    for(i=4;i<7;i++)if(w[i]){if(np)catstr(hw.par,", ",sizeof hw.par);catstr(hw.par,"LPT",sizeof hw.par);
        {char n[2];n[0]=(char)('1'+i-4);n[1]=0;catstr(hw.par,n,sizeof hw.par);}catstr(hw.par,"=",sizeof hw.par);
        fmt_hex(h,w[i],3);{const char *s=h;while(*s=='0'&&s[1])s++;catstr(hw.par,s,sizeof hw.par);}catstr(hw.par,"h",sizeof hw.par);np++;}
    if(!np)copystr(hw.par,"None",sizeof hw.par);
    if(!ns)copystr(hw.ser,"None",sizeof hw.ser);
}
static void scan_ports(void){char *p;int par=0,ser=0;u32 a;char h[8];
    ports_bda();if(hw.par[0]&&hw.ser[0])return;
    hw.par[0]=0;hw.ser[0]=0;
    if(file_read("/proc/ioports",buf1,sizeof buf1)<=0){copystr(hw.par,"Not reported",sizeof hw.par);copystr(hw.ser,"Not reported",sizeof hw.ser);return;}
    p=buf1;
    while(*p){char *e=p;
        while(*e&&*e!='\n')e++;
        { char sv=*e;*e=0;
          a=0;{const char *q=p;while(*q==' ')q++;
              while((*q>='0'&&*q<='9')||(*q>='a'&&*q<='f')){a=a*16+(u32)(*q<='9'?*q-'0':*q-'a'+10);q++;} }
          if(contains(p,"parport")||contains(p," lp")){if(par<3&&a){if(par)catstr(hw.par,", ",sizeof hw.par);
              catstr(hw.par,"LPT",sizeof hw.par);{char n[2];n[0]=(char)('1'+par);n[1]=0;catstr(hw.par,n,sizeof hw.par);}
              catstr(hw.par,"=",sizeof hw.par);fmt_hex(h,a,3);{const char *s=h;while(*s=='0'&&s[1])s++;catstr(hw.par,s,sizeof hw.par);}catstr(hw.par,"h",sizeof hw.par);par++;}}
          else if(contains(p,"serial")){if(ser<4&&a){if(ser)catstr(hw.ser,", ",sizeof hw.ser);
              catstr(hw.ser,"COM",sizeof hw.ser);{char n[2];n[0]=(char)('1'+ser);n[1]=0;catstr(hw.ser,n,sizeof hw.ser);}
              catstr(hw.ser,"=",sizeof hw.ser);fmt_hex(h,a,4);{const char *s=h;while(*s=='0'&&s[1])s++;catstr(hw.ser,s,sizeof hw.ser);}catstr(hw.ser,"h",sizeof hw.ser);ser++;}}
          *e=sv;}
        p=*e?e+1:e;
    }
    if(!par)copystr(hw.par,"None",sizeof hw.par);
    if(!ser)copystr(hw.ser,"None",sizeof hw.ser);
}
void hw_scan(void){
    copystr(hw.kernel,"Not reported",sizeof hw.kernel);
    if(file_read("/proc/sys/kernel/osrelease",buf1,sizeof buf1)>0){int n=slen(buf1);while(n>0&&buf1[n-1]=='\n')buf1[--n]=0;copystr(hw.kernel,buf1,sizeof hw.kernel);}
    scan_cpu();scan_mem();scan_video();scan_disks();scan_bios();scan_ports();
}
