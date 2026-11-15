/* Video and disk measurements.  Everything here is read-only for disks; the video test saves and
 * restores the text-mode screen memory it borrows.  Needs root (/dev/mem, /dev/hdX). */
#include "checkit.h"

int iob_abort;
static const char *vmem="/dev/mem";

/* ---- direct video: write full 80x25 text screens (2000 cells) straight into 0xB8000 ---- */
int iob_video(u32 *cps){
    static u8 save[4000],buf[4000];int fd,i;u32 t0,t1,cells=0;
    fd=sys3(5,(iptr)vmem,2/*O_RDWR*/,0);if(fd<0)return -1;
    if(sys3(19,fd,0xB8000,0)!=0xB8000||sys3(3,fd,(iptr)save,4000)!=4000){sys3(6,fd,0,0);return -2;}
    for(i=0;i<2000;i++){buf[i*2]=(u8)(33+i%90);buf[i*2+1]=(u8)(0x07+(i&7));}
    t0=now_us();t1=t0;
    while(t1-t0<800000u){
        sys3(19,fd,0xB8000,0);
        if(sys3(4,fd,(iptr)buf,4000)!=4000){break;}
        cells+=2000;t1=now_us();
        if(iob_abort)break;
    }
    sys3(19,fd,0xB8000,0);sys3(4,fd,(iptr)save,4000);sys3(6,fd,0,0);
    if(!cells||t1==t0)return -3;
    *cps=rate(cells,t1-t0);return 0;
}

/* ---- disk ---- */
#define BLKGETSIZE 0x1260
#define BLKFLSBUF  0x1261
static int dfd=-1;static u32 dsect;        /* size in 512-byte sectors */
static int dseek(u32 kb){                    /* _llseek to kb kilobytes; 0 on success */
    u32 res[2];int r;
    __asm__ volatile("int $0x80":"=a"(r):"0"(140),"b"(dfd),"c"(kb>>22),"d"(kb<<10),"S"(res),"D"(0):"memory","cc");
    return r<0?-1:0;
}
int iob_disk_open(char *name,u32 *size_kb){
    static const char *cand[]={"hda","hdb","hdc","hdd","sda","sdb","vda"};int i;char path[16];
    if(dfd>=0){sys3(6,dfd,0,0);dfd=-1;}
    {const char *f=get_env("CHECKIT_DISK");         /* testing aid: read an image file instead of a drive */
     if(f){int n;dfd=sys3(5,(iptr)f,0,0);if(dfd<0)return -1;
         n=sys3(19,dfd,0,2);if(n<1048576){sys3(6,dfd,0,0);dfd=-1;return -1;}
         dsect=(u32)n/512;copystr(name,"file",8);*size_kb=(u32)n/1024;return 0;}}
    for(i=0;i<7;i++){u32 sz=0;
        copystr(path,"/dev/",sizeof path);catstr(path,cand[i],sizeof path);
        dfd=sys3(5,(iptr)path,0/*O_RDONLY*/,0);if(dfd<0)continue;
        if(sys3(54,dfd,BLKGETSIZE,(iptr)&sz)<0||sz<2048){sys3(6,dfd,0,0);dfd=-1;continue;}
        dsect=sz;copystr(name,cand[i],8);*size_kb=sz/2;return 0;
    }
    return -1;
}
static void flush(void){sys3(54,dfd,BLKFLSBUF,0);}
int iob_disk_transfer(u32 *kb10){
    static u8 buf[131072];u32 t0,t1,kb=0,pos=0,max=dsect/2;
    if(dfd<0)return -1;
    flush();
    if(dseek(0)<0)return -2;
    t0=now_us();t1=t0;
    while(t1-t0<1000000u&&kb<65536u){
        int r=sys3(3,dfd,(iptr)buf,sizeof buf);
        if(r<=0){pos=0;dseek(0);if(kb==0)return -3;continue;}   /* tiny disk: wrap */
        kb+=(u32)r/1024;pos+=(u32)r/1024;if(pos+128>=max){pos=0;dseek(0);}
        t1=now_us();
        if(iob_abort)break;
    }
    if(!kb||t1==t0)return -3;
    *kb10=rate(kb*10u,t1-t0);return 0;
}
static u32 rng=0x2545F491u;
static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng>>8;}
/* mean time (us) to read 512 bytes at a position `dist_kb` from the previous one, over n samples;
 * dist 0 = anywhere on the disk */
static u32 mean_read(u32 dist_kb,int n){static u8 b[1024];u32 total=0,max=dsect/2,cnt=0;int i;
    for(i=0;i<n;i++){u32 a,c,t0,t1;
        if(iob_abort)break;
        if(dist_kb){u32 span=max>dist_kb+64?max-dist_kb-64:1;a=rnd()%span;c=a+dist_kb;}
        else{a=rnd()%max;c=rnd()%max;}
        if(dseek(a)<0)break;sys3(3,dfd,(iptr)b,512);       /* untimed: park the head */
        if(dseek(c)<0)break;
        t0=now_us();sys3(3,dfd,(iptr)b,512);t1=now_us();
        total+=t1-t0;cnt++;
    }
    return cnt?total/cnt:0;
}
int iob_disk_seek(u32 *avg10,u32 *trk10){u32 base,avg,trk;
    if(dfd<0)return -1;
    flush();base=mean_read(48,40);     /* same area: rotation and overhead, no real seek */
    flush();avg=mean_read(0,60);
    flush();trk=mean_read(512,60);
    avg=avg>base?avg-base:0;trk=trk>base?trk-base:0;
    *avg10=avg/100;*trk10=trk/100;      /* us -> ms*10 */
    if(*avg10<1)*avg10=1;if(*trk10<1)*trk10=1;
    return 0;
}
