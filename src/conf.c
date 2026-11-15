/* /usr/local/etc/checkit.conf -- calibration scales, reference machines, baseline.
 *   dhry_scale = 0.5838        Linux Dhrystones x scale = DOS-CheckIt-equivalent
 *   whet_scale = 0.7468
 *   baseline   = IBM PC-XT     which reference the bars compare against
 *   ref NAME | dhrystones | whetstone-K     ('-' = no value)
 */
#include "checkit.h"
struct conf cfg;
const char *conf_path="/usr/local/etc/checkit.conf";

void conf_defaults(void){
    cfg.dscale=5838;cfg.wscale=7468;cfg.vscale=10000;cfg.kscale=10000;   /* provisional: derived from ThinkPad 755C, DX4-75 */
    copystr(cfg.baseline,"IBM PC-XT",sizeof(cfg.baseline));
    cfg.nrefs=1;copystr(cfg.refs[0].name,"IBM PC-XT",sizeof(cfg.refs[0].name));
    cfg.refs[0].dhry=344;cfg.refs[0].whet10=66;
    cfg.refs[0].vid=5000;cfg.refs[0].disk10=850;cfg.refs[0].aseek10=870;cfg.refs[0].tseek10=210;   /* IBM PC-XT, from DOS CheckIt ratings */
}
struct ref *conf_find(const char *name){int i;
    for(i=0;i<cfg.nrefs;i++)if(streq(cfg.refs[i].name,name))return &cfg.refs[i];
    return 0;
}
struct ref *conf_slot(const char *name){struct ref *r=conf_find(name);
    if(!r){if(cfg.nrefs>=MAXREF)return 0;r=&cfg.refs[cfg.nrefs++];
        {char *p=(char *)r;int i;for(i=0;i<(int)sizeof *r;i++)p[i]=0;}
        copystr(r->name,name,sizeof(r->name));}
    return r;
}
int conf_add(const char *name,u32 dhry,u32 whet10){struct ref *r=conf_slot(name);
    if(!r)return -1;
    r->dhry=dhry;r->whet10=whet10;return 0;
}
void apply_scale(const struct bench_result *r,u32 *d,u32 *w10){
    *d=muldiv(r->dhrystones,cfg.dscale,10000);
    *w10=muldiv(r->whet_kips,cfg.wscale,1000);
}
/* "12.345" -> value*10^dec (rounded); returns pointer past number */
static const char *pdec(const char *p,int dec,u32 *out){u32 ip=0,fp=0,scale=1;int i,round=0;
    while(*p==' '||*p=='\t')p++;
    while(*p>='0'&&*p<='9'){ip=ip*10+(u32)(*p-'0');p++;}
    for(i=0;i<dec;i++)scale*=10;
    if(*p=='.'){p++;for(i=0;i<dec;i++){fp*=10;if(*p>='0'&&*p<='9'){fp+=(u32)(*p-'0');p++;}}
        if(*p>='5'&&*p<='9')round=1;
        while(*p>='0'&&*p<='9')p++;}
    *out=ip*scale+fp+(u32)round;return p;
}
static void trim(char *s){int n=slen(s);while(n>0&&(s[n-1]==' '||s[n-1]=='\t'||s[n-1]=='\r'))s[--n]=0;}
int conf_load(void){static char buf[8192];char *p;int n;
    conf_defaults();
    n=file_read(conf_path,buf,sizeof(buf));if(n<=0)return 0;
    p=buf;
    while(*p){char *line=p,*e;
        while(*p&&*p!='\n')p++;
        e=p;if(*p)p++;
        *e=0;
        while(*line==' '||*line=='\t')line++;
        if(!*line||*line=='#')continue;
        if(begins(line,"ref")&&(line[3]==' '||line[3]=='\t')){
            char name[28];int i=0,f;u32 v[6]={0,0,0,0,0,0};int have[6]={0,0,0,0,0,0};const char *q=line+3;
            static const int dec[6]={0,1,0,1,1,1};
            while(*q==' '||*q=='\t')q++;
            while(*q&&*q!='|'&&i<27)name[i++]=*q++;
            name[i]=0;trim(name);
            for(f=0;f<6&&*q=='|';f++){q++;while(*q==' '||*q=='\t')q++;
                if(*q=='-'){q++;}else if(*q>='0'&&*q<='9'){q=pdec(q,dec[f],&v[f]);have[f]=1;}
                while(*q==' '||*q=='\t')q++;}
            if(name[0]){struct ref *r=conf_slot(name);
                if(r){if(have[0]||f>0)r->dhry=v[0];if(f>1)r->whet10=v[1];
                    if(f>2)r->vid=v[2];if(f>3)r->disk10=v[3];if(f>4)r->aseek10=v[4];if(f>5)r->tseek10=v[5];}}
        }else{
            char key[24];int i=0;const char *q=line;
            while(*q&&*q!='='&&*q!=' '&&*q!='\t'&&i<23)key[i++]=*q++;
            key[i]=0;
            while(*q==' '||*q=='\t')q++;
            if(*q=='='){q++;while(*q==' '||*q=='\t')q++;
                if(streq(key,"dhry_scale")){u32 v;pdec(q,4,&v);if(v)cfg.dscale=v;}
                else if(streq(key,"whet_scale")){u32 v;pdec(q,4,&v);if(v)cfg.wscale=v;}
                else if(streq(key,"vid_scale")){u32 v;pdec(q,4,&v);if(v)cfg.vscale=v;}
                else if(streq(key,"disk_scale")){u32 v;pdec(q,4,&v);if(v)cfg.kscale=v;}
                else if(streq(key,"baseline")){char t[28];copystr(t,q,sizeof(t));trim(t);
                    if(t[0])copystr(cfg.baseline,t,sizeof(cfg.baseline));}
            }
        }
    }
    return 1;
}
static char *put4(char *d,u32 v){char t[4];u32 fp=v%10000;int i;
    d=fmt_u(d,v/10000,0);*d++='.';
    t[0]=(char)('0'+fp/1000);t[1]=(char)('0'+fp/100%10);t[2]=(char)('0'+fp/10%10);t[3]=(char)('0'+fp%10);
    for(i=0;i<4;i++)*d++=t[i];return d;
}
int conf_save(void){static char out[6144];char *d=out;int i;
    copystr(d,"# CheckIt for Linux configuration (written by checkit)\n"
        "# dhry_scale / whet_scale convert this Linux build's raw numbers into\n"
        "# DOS-CheckIt-equivalent units.  Derive them from a machine you have run\n"
        "# under both:   scale = DOS result / raw Linux result.\n",1024);d+=slen(d);
    copystr(d,"dhry_scale = ",32);d+=slen(d);d=put4(d,cfg.dscale);*d++='\n';
    copystr(d,"whet_scale = ",32);d+=slen(d);d=put4(d,cfg.wscale);*d++='\n';
    copystr(d,"vid_scale = ",32);d+=slen(d);d=put4(d,cfg.vscale);*d++='\n';
    copystr(d,"disk_scale = ",32);d+=slen(d);d=put4(d,cfg.kscale);*d++='\n';
    copystr(d,"baseline = ",32);d+=slen(d);copystr(d,cfg.baseline,32);d+=slen(d);*d++='\n';
    copystr(d,"\n# ref NAME | Dhrystones | Whetstone K | video cps | disk K/s | avg seek ms | track seek ms\n# (- for none; trailing fields may be left out).  Names show 10 chars.\n",256);d+=slen(d);
    for(i=0;i<cfg.nrefs;i++){struct ref *r=&cfg.refs[i];
        copystr(d,"ref ",8);d+=4;copystr(d,r->name,28);d+=slen(d);
        copystr(d," | ",8);d+=3;d=fmt_u(d,r->dhry,0);
        copystr(d," | ",8);d+=3;
        if(r->whet10)d=fmt_fixed(d,r->whet10,0,1);else *d++='-';
        copystr(d," | ",8);d+=3;if(r->vid)d=fmt_u(d,r->vid,0);else *d++='-';
        copystr(d," | ",8);d+=3;if(r->disk10)d=fmt_fixed(d,r->disk10,0,1);else *d++='-';
        copystr(d," | ",8);d+=3;if(r->aseek10)d=fmt_fixed(d,r->aseek10,0,1);else *d++='-';
        copystr(d," | ",8);d+=3;if(r->tseek10)d=fmt_fixed(d,r->tseek10,0,1);else *d++='-';
        *d++='\n';
    }
    *d=0;
    return file_write(conf_path,out,(int)(d-out));
}
