#include "checkit.h"
int sys3(int n, iptr a, iptr b, iptr c) {
#ifdef CK_HOST_TEST64
    long r; long sn = n;
    if (n==3) sn=0; else if (n==4) sn=1; else if (n==5) sn=2; else if (n==6) sn=3;
    else if (n==54) sn=16; else if (n==78) sn=96; else if (n==168) sn=7; else if (n==101) sn=173;
    __asm__ volatile("syscall":"=a"(r):"a"(sn),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");
    return (int)r;
#else
    int r;
    __asm__ volatile("int $0x80":"=a"(r):"0"(n),"b"(a),"c"(b),"d"(c):"memory","cc");
    return r;
#endif
}
int slen(const char *s){int i=0;while(s[i])i++;return i;}
int streq(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
int begins(const char *a,const char *b){while(*b){if(*a++!=*b++)return 0;}return 1;}
int contains(const char *a,const char *b){int i;while(*a){for(i=0;b[i]&&a[i]==b[i];i++);if(!b[i])return 1;a++;}return 0;}
void copystr(char *d,const char *s,int max){int i=0;if(max<1)return;while(s[i]&&i<max-1){d[i]=s[i];i++;}d[i]=0;}
void catstr(char *d,const char *s,int max){int n=slen(d);copystr(d+n,s,max-n);}
void write_fd(int fd,const char *p,int n){int r;while(n>0){r=sys3(4,fd,(iptr)p,n);if(r<=0)break;p+=r;n-=r;}}
void putstr(const char *s){write_fd(1,s,slen(s));}
void putline(const char *s){putstr(s);putstr("\n");}
int file_read(const char *path,char *buf,int max){int fd,r,t=0;
    if(max<2)return -1;
    fd=sys3(5,(iptr)path,0,0);if(fd<0)return -1;
    while(t<max-1){r=sys3(3,fd,(iptr)(buf+t),max-1-t);if(r<=0)break;t+=r;}
    sys3(6,fd,0,0);buf[t]=0;return t;
}
int file_write(const char *path,const char *buf,int n){int fd;
    fd=sys3(5,(iptr)path,0x241 /*O_WRONLY|O_CREAT|O_TRUNC*/,0644);if(fd<0)return -1;
    write_fd(fd,buf,n);sys3(6,fd,0,0);return n;
}
u32 now_us(void){
#ifdef CK_HOST_TEST64
    struct {long s;long us;} tv;
#else
    struct {int s;int us;} tv;
#endif
    if(sys3(78,(iptr)&tv,0,0)<0)return 0;
    return (u32)tv.s*1000000u+(u32)tv.us;
}
u32 muldiv(u32 a,u32 b,u32 c){ if(!c)return 0; return (a/c)*b+((a%c)*b)/c; }
u32 rate(u32 count,u32 us){if(!us)return 0;return (count/us)*1000000u+(((count%us)*1000u)/us)*1000u;}
char *fmt_u(char *d,u32 v,int width){char t[12];int i=0,j;
    do{t[i++]=(char)('0'+v%10);v/=10;}while(v);
    for(j=i;j<width;j++)*d++=' ';
    while(i)*d++=t[--i];
    *d=0;return d;
}
/* v is value*10^dec (dec 1 or 2) */
char *fmt_fixed(char *d,u32 v,int width,int dec){
    u32 p=dec==2?100:10,ip=v/p,fp=v%p;char t[24],*e=t;
    e=fmt_u(e,ip,0);*e++='.';
    if(dec==2){*e++=(char)('0'+fp/10);*e++=(char)('0'+fp%10);}else *e++=(char)('0'+fp);
    *e=0;
    {int n=slen(t),j;for(j=n;j<width;j++)*d++=' ';copystr(d,t,24);d+=n;}
    return d;
}
char *fmt_hex(char *d,u32 v,int n){static const char h[]="0123456789ABCDEF";int i;
    for(i=0;i<n;i++)d[i]=h[(v>>((n-1-i)*4))&15];d[n]=0;return d+n;
}
static char **envp_;
void set_env(char **e){envp_=e;}
const char *get_env(const char *name){char **e=envp_;int n=slen(name);
    if(!e)return 0;
    for(;*e;e++)if(begins(*e,name)&&(*e)[n]=='=')return *e+n+1;
    return 0;
}
