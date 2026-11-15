/*
 * Dhrystone C 2.1 benchmark port, based on the freely available
 * Weicker/Richardson C 2.1 algorithms; adapted for a freestanding
 * i386 Linux program. Dhrystone C 2.1 copyright (C) Reinhold Weicker;
 * dual GPL-2.0-only / BSD-2-Clause version reference:
 * https://github.com/torvalds/linux/tree/master/lib/dhry_1.c
 * BSD-2-Clause terms are preserved in the distribution's LICENSE-DHRYSTONE.
 *
 * Whetstone double-precision workload adapted from the C-converted
 * Whetstone 1.2 by Rich Painter (1998), reproduced with credit in
 * LICENSE-WHETSTONE. A native x87 implementation supplies math routines.
 * Exact equivalence to TouchStone CheckIt has NOT been established.
 */
#include "checkit.h"
#define NOINLINE __attribute__((noinline))
typedef enum {Ident_1,Ident_2,Ident_3,Ident_4,Ident_5} Enumeration;
typedef struct record {
    struct record *ptr;
    Enumeration discr;
    union {struct {Enumeration e;int n;char text[31];} v1;
           struct {Enumeration e;char text[31];} v2;
           struct {char a,b;} v3;} data;
} Record;
static Record R1,R2,*rg,*next_rg;
static int int_glob, bool_glob,arr1[50],arr2[50][50];
static char ch1,ch2;
static volatile int dhry_sink;
static NOINLINE void s_copy(char*d,const char*s){while((*d++=*s++));}
static NOINLINE int s_cmp(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return (unsigned char)*a-(unsigned char)*b;}
static NOINLINE Enumeration fun1(char a,char b){char x=a,y=x;if(y!=b)return Ident_1;ch1=x;return Ident_2;}
static NOINLINE int fun2(char*a,char*b){int i=2;char c=0;
    while(i<=2){if(fun1(a[i],b[i+1])==Ident_1){c='A';i++;}}
    if(c>='W'&&c<'Z')i=7;
    if(c=='R')return 1;
    if(s_cmp(a,b)>0){i+=7;int_glob=i;return 1;}return 0;
}
static NOINLINE int fun3(Enumeration x){return x==Ident_3;}
static NOINLINE void p6(Enumeration en,Enumeration *ref){*ref=en;
    if(!fun3(en))*ref=Ident_4;
    switch(en){case Ident_1:*ref=Ident_1;break;
    case Ident_2:*ref=(int_glob>100)?Ident_1:Ident_4;break;
    case Ident_3:*ref=Ident_2;break;
    case Ident_4:break;case Ident_5:*ref=Ident_3;break;}
}
static NOINLINE void p7(int a,int b,int*ref){int c=a+2;*ref=b+c;}
static NOINLINE void p8(int a[50],int b[50][50],int i,int j){int k=i+5,n;
    a[k]=j;a[k+1]=a[k];a[k+30]=k;
    for(n=k;n<=k+1;n++)b[k][n]=k;
    b[k][k-1]++;b[k+20][k]=a[k];int_glob=5;
}
static NOINLINE void p3(Record**ref){if(rg)*ref=rg->ptr;p7(10,int_glob,&rg->data.v1.n);}
static NOINLINE void p1(Record *p){Record *n=p->ptr;
    *p->ptr=*rg;p->data.v1.n=5;
    n->data.v1.n=p->data.v1.n;
    n->ptr=p->ptr;p3(&n->ptr);
    if(n->discr==Ident_1){n->data.v1.n=6;
        p6(p->data.v1.e,&n->data.v1.e);
        n->ptr=rg->ptr;p7(n->data.v1.n,10,&n->data.v1.n);
    } else *p=*p->ptr;
}
static NOINLINE void p2(int *ref){int x=*ref+10;Enumeration en=Ident_5;
    do{if(ch1=='A'){x--;*ref=x-int_glob;en=Ident_1;}}while(en!=Ident_1);
}
static NOINLINE void p4(void){int a=ch1=='A';bool_glob=a|bool_glob;ch2='B';}
static NOINLINE void p5(void){ch1='A';bool_glob=0;}
static NOINLINE int dhry_run(int times){int int1=0,int2=0,int3=0,k,r;char ch;
    Enumeration en=Ident_1;char a[31],b[31];
    for(k=0;k<50;k++){arr1[k]=0;for(r=0;r<50;r++)arr2[k][r]=0;}
    R1.ptr=&R2;R1.discr=Ident_1;R1.data.v1.e=Ident_3;R1.data.v1.n=40;
    s_copy(R1.data.v1.text,"DHRYSTONE PROGRAM, SOME STRING");
    R2.ptr=&R1;rg=&R1;next_rg=&R2;
    s_copy(a,"DHRYSTONE PROGRAM, 1'ST STRING");arr2[8][7]=10;
    for(k=1;k<=times;k++){
        p5();p4();int1=2;int2=3;
        s_copy(b,"DHRYSTONE PROGRAM, 2'ND STRING");en=Ident_2;
        bool_glob=!fun2(a,b);
        while(int1<int2){int3=5*int1-int2;p7(int1,int2,&int3);int1++;}
        p8(arr1,arr2,int1,int3);p1(rg);
        for(ch='A';ch<=ch2;ch++)if(en==fun1(ch,'C')){
            p6(Ident_1,&en);s_copy(b,"DHRYSTONE PROGRAM, 3'RD STRING");
            int2=k;int_glob=k;
        }
        int2=int2*int1;int1=int2/int3;
        int2=7*(int2-int3)-int1;p2(&int1);
    }
    dhry_sink=int1+int2+int3+R1.data.v1.n+arr2[8][7];
    return int_glob==5 && bool_glob==1 && ch1=='A'&&ch2=='B' &&
        arr1[8]==7 && arr2[8][7]==times+10 && R1.data.v1.n==17 &&
        R2.data.v1.n==18 && int1==5 && int2==13 && int3==7 && en==Ident_2 &&
        s_cmp(a,"DHRYSTONE PROGRAM, 1'ST STRING")==0 &&
        s_cmp(b,"DHRYSTONE PROGRAM, 2'ND STRING")==0;
}
int dhry_check(void){return dhry_run(1000);}
/* x87 implementations for 486DX, avoiding a dependency on glibc/libm. */
static NOINLINE double x_sin(double x){double r;__asm__ volatile("fldl %1; fsin; fstpl %0":"=m"(r):"m"(x):"st");return r;}
static NOINLINE double x_cos(double x){double r;__asm__ volatile("fldl %1; fcos; fstpl %0":"=m"(r):"m"(x):"st");return r;}
static NOINLINE double x_atan(double x){double r;__asm__ volatile("fldl %1; fld1; fpatan; fstpl %0":"=m"(r):"m"(x):"st");return r;}
static NOINLINE double x_sqrt(double x){double r;__asm__ volatile("fldl %1; fsqrt; fstpl %0":"=m"(r):"m"(x):"st");return r;}
static NOINLINE double x_log(double x){double r;__asm__ volatile("fldln2; fldl %1; fyl2x; fstpl %0":"=m"(r):"m"(x):"st");return r;}
static NOINLINE double x_exp(double x){ /* Accurate for Whetstone's small argument range. */
    double t=1.0,v=1.0;int i;for(i=1;i<=25;i++){t*=x/i;v+=t;}return v;
}
static double wt=0.499975,wt1=0.50025,wt2=2.0;
static double we[5];static int wj,wk,wl;
static volatile double whet_sink;
static NOINLINE void wpa(double *e){int i;
    for(i=0;i<6;i++){
        e[1]=(e[1]+e[2]+e[3]-e[4])*wt;
        e[2]=(e[1]+e[2]-e[3]+e[4])*wt;
        e[3]=(e[1]-e[2]+e[3]+e[4])*wt;
        e[4]=(-e[1]+e[2]+e[3]+e[4])/wt2;
    }
}
static NOINLINE void wp0(void){we[wj]=we[wk];we[wk]=we[wl];we[wl]=we[wj];}
static NOINLINE void wp3(double x,double y,double*z){double a=x,b=y;a=wt*(a+b);b=wt*(a+b);*z=(a+b)/wt2;}
static NOINLINE int whet_run(u32 loops){u32 i;double x1=1,x2=-1,x3=-1,x4=-1,x,y,z;
    we[1]=1;we[2]=-1;we[3]=-1;we[4]=-1;
    for(i=0;i<12*loops;i++){
        we[1]=(we[1]+we[2]+we[3]-we[4])*wt;
        we[2]=(we[1]+we[2]-we[3]+we[4])*wt;
        we[3]=(we[1]-we[2]+we[3]+we[4])*wt;
        we[4]=(-we[1]+we[2]+we[3]+we[4])*wt;
    }
    whet_sink=we[1]+we[2]+we[3]+we[4];
    for(i=0;i<14*loops;i++)wpa(we);
    whet_sink=we[1]+we[2]+we[3]+we[4];
    wj=1;
    for(i=0;i<345*loops;i++){
        if(wj==1)wj=2;else wj=3;
        if(wj>2)wj=0;else wj=1;
        if(wj<1)wj=1;else wj=0;
    }
    dhry_sink=wj; /* Preserve conditional-jump module under optimization. */
    wj=1;wk=2;wl=3;
    for(i=0;i<210*loops;i++){
        wj=wj*(wk-wj)*(wl-wk);
        wk=wl*wk-(wl-wj)*wk;
        wl=(wl-wk)*(wk+wj);
        we[wl-1]=(double)(wj+wk+wl);
        we[wk-1]=(double)(wj*wk*wl);
    }
    whet_sink=we[1]+we[2]+we[3]+we[4];
    x=0.5;y=0.5;
    for(i=0;i<32*loops;i++){
        x=wt*x_atan(wt2*x_sin(x)*x_cos(x)/(x_cos(x+y)+x_cos(x-y)-1.0));
        y=wt*x_atan(wt2*x_sin(y)*x_cos(y)/(x_cos(x+y)+x_cos(x-y)-1.0));
    }
    whet_sink=x+y;
    x=1;y=1;z=1;
    for(i=0;i<899*loops;i++)wp3(x,y,&z);
    whet_sink=z;
    wj=1;wk=2;wl=3;we[1]=1;we[2]=2;we[3]=3;
    for(i=0;i<616*loops;i++)wp0();
    whet_sink=we[1]+we[2]+we[3];
    x=0.75;
    for(i=0;i<93*loops;i++)x=x_sqrt(x_exp(x_log(x)/wt1));
    whet_sink=x+z+x1+x2+x3+x4+we[1];
    return (x>0.0 && x<4.0 && z>0.0);
}
static u32 bench_dhry(int target_ms,int *ok){u32 loops=5000,dt=0,start;int tries;
    *ok=0;
    for(tries=0;tries<21;tries++){
        start=now_us();*ok=dhry_run((int)loops);
        dt=(now_us()-start)/1000u;
        if(!*ok||dt>=(u32)target_ms||loops>10000000u)break;
        if(!dt)loops*=8;else {
            u32 mult=(u32)target_ms/dt; if(mult<2)mult=2;if(mult>8)mult=8;
            loops*=mult;
        }
    }
    if(dt==0 || !*ok)return 0;
    /* Divide 32-bit safely: loops*1000/dt without overflow. */
    return (loops/dt)*1000u+((loops%dt)*1000u)/dt;
}
static u32 bench_whet(int target_ms,int *ok){u32 loops=1,dt=0,start;int tries;
    *ok=0;
    for(tries=0;tries<16;tries++){
        start=now_us();*ok=whet_run(loops);
        dt=(now_us()-start)/1000u;
        if(!*ok||dt>=(u32)target_ms||loops>=8192u)break;
        if(!dt)loops*=8;else{
            u32 mult=(u32)target_ms/dt;if(mult<2)mult=2;if(mult>8)mult=8;loops*=mult;
        }
    }
    if(dt==0||!*ok)return 0;
    /* 100,000 Whetstone equivalent operations per major loop. KIPS: 100,000*loops/dt_ms. */
    return (loops/dt)*100000u+((loops%dt)*100000u)/dt;
}
void run_benchmarks(struct bench_result *r,int quick,int allow_fpu){
    r->dhrystones=bench_dhry(quick?200:1300,&r->dhry_ok);
    if(allow_fpu){
        r->whet_kips=bench_whet(quick?200:1300,&r->whet_ok);
    } else {
        r->whet_kips=0;
        r->whet_ok=0;
    }
}

/* ---- 0.4: stepwise API for the interactive benchmark screen ---- */
u32 bench_dhry_pass(u32 loops,int *ok){u32 s=now_us();*ok=dhry_run((int)loops);return now_us()-s;}
u32 bench_whet_pass(u32 loops,int *ok){u32 s=now_us();*ok=whet_run(loops);return now_us()-s;}
u32 bench_dhry_loops_for(u32 target_ms){u32 loops=1000,dt=0;int ok=0,i;
    for(i=0;i<12;i++){dt=bench_dhry_pass(loops,&ok)/1000u;if(!ok)return 0;
        if(dt>=40u||loops>=20000000u)break;loops*=4u;}
    if(!dt)dt=1;
    loops=muldiv(loops,target_ms,dt);return loops<1?1:loops;
}
u32 bench_whet_loops_for(u32 target_ms){u32 loops=1,dt=0;int ok=0,i;
    for(i=0;i<12;i++){dt=bench_whet_pass(loops,&ok)/1000u;if(!ok)return 0;
        if(dt>=40u||loops>=100000u)break;loops*=4u;}
    if(!dt)dt=1;
    loops=muldiv(loops,target_ms,dt);return loops<1?1:loops;
}
