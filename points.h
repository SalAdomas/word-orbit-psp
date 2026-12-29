#ifndef WORD_ORBIT_POINTS_H
#define WORD_ORBIT_POINTS_H
#include "game.h"
#include <stddef.h>
#ifdef __PSP__
#include <pspiofilemgr.h>
#endif

typedef struct { uint32_t version,serial,balance,check; } Balance;
typedef struct { char paths[2][96]; uint32_t serial; } Store;

static int readRecord(const char *path,void *buf,unsigned size) {
#ifdef __PSP__
    SceUID fd=sceIoOpen(path,PSP_O_RDONLY,0);
    if(fd<0) return 0;
    int count=sceIoRead(fd,buf,size);
    sceIoClose(fd);
    return count==(int)size;
#else
    FILE *f=fopen(path,"rb");
    if(!f) return 0;
    int ok=fread(buf,size,1,f)==1;
    fclose(f);
    return ok;
#endif
}
static int writeRecord(const char *path,const void *buf,unsigned size) {
#ifdef __PSP__
    SceUID fd=sceIoOpen(path,PSP_O_WRONLY|PSP_O_CREAT|PSP_O_TRUNC,0666);
    if(fd<0) return 0;
    int count=sceIoWrite(fd,buf,size);
    int status=sceIoClose(fd);
    return count==(int)size && status>=0;
#else
    FILE *f=fopen(path,"wb");
    if(!f) return 0;
    int ok=fwrite(buf,size,1,f)==1;
    return fclose(f)==0 && ok;
#endif
}
// Import the last usable balance from versions 2 and 3. Leave those files intact.
static int loadPoints(Store *s,const char *folder) {
    int points=0;
    s->serial=0;
    for(int i=0;i<2;i++) {
        snprintf(s->paths[i],sizeof(s->paths[i]),"%s/points%d.dat",folder,i);
        Balance b;
        if(readRecord(s->paths[i],&b,sizeof b) && b.version==1 && b.balance<1000000000U &&
            (b.serial^b.balance)==~b.check && b.serial>s->serial) {
            points=(int)b.balance;
            s->serial=b.serial;
        }
    }
    return points;
}

// Store only portable gameplay data. Rebuild derived colors when loading.
typedef struct {
    int32_t row,streak,edit,kx,ky;
    char input[6];
    char reserved[2];
} Round;
typedef struct {
    uint32_t points,selection;
    Round rounds[2];
    char start[5],path[ROWS][5],tip[5];
    char target[6],history[TRIES][6];
    uint32_t hints;
} Progress;
typedef struct {
    uint32_t version,serial;
    Progress progress;
    uint32_t check;
} Record;
typedef struct {
    Store files;
    Progress last;
    char folder[80];
    int dirty;
} Journal;

static uint32_t recordCheck(const Record *r) {
    const unsigned char *p=(const unsigned char *)r;
    uint32_t n=1;
    for(size_t i=0;i<offsetof(Record,check);i++) n=n*31u+p[i];
    return n;
}
static void capture(Progress *p,const App *app) {
    memset(p,0,sizeof *p);
    p->selection=app->selection;
    p->points=app->games[0].points;
    for(int i=0;i<2;i++) {
        const Game *g=&app->games[i];
        Round *r=&p->rounds[i];
        r->row=g->row; r->streak=g->streak; r->edit=g->edit;
        r->kx=g->kx; r->ky=g->ky;
        strcpy(r->input,g->input);
    }
    const Game *l=&app->games[POOPLE], *w=&app->games[WORDLE];
    strcpy(p->start,four[l->start]);
    for(int i=0;i<ROWS && i<=l->row;i++) strcpy(p->path[i],four[l->path[i]]);
    if(l->tip>=0) strcpy(p->tip,four[l->tip]);
    strcpy(p->target,w->target);
    memcpy(p->history,w->history,sizeof p->history);
    p->hints=w->hints;
}
static int letters(const char *s,int n) {
    if(s[n]) return 0;
    for(int i=0;i<n;i++) if(s[i]<'A' || s[i]>'Z') return 0;
    return 1;
}
static int restore(App *out,const Progress *p) {
    if(p->selection>1 || p->points>=1000000000u || p->hints>=32) return 0;
    App a={0};
    a.menu=1; a.selection=(int)p->selection;
    for(int i=0;i<2;i++) {
        Game *g=&a.games[i];
        const Round *r=&p->rounds[i];
        int max=i==POOPLE?4:5;
        if(r->input[max] || r->row<0 || r->row>(i==POOPLE?100000000:TRIES) ||
           r->streak<0 || r->streak>1000000000 || r->ky<0 || r->ky>=3 ||
           r->kx<0 || r->kx>=(int)strlen(keys[r->ky])) return 0;
        int n=(int)strlen(r->input);
        if(!letters(r->input,n) || r->edit < -1 || r->edit>3 ||
            (r->edit!=-1 && (i!=POOPLE || n!=4))) return 0;
        g->points=(int)p->points;
        g->row=r->row; g->streak=r->streak; g->edit=r->edit;
        g->kx=r->kx; g->ky=r->ky; g->col=n; g->tip=-1;
        strcpy(g->input,r->input);
    }
    Game *l=&a.games[POOPLE], *w=&a.games[WORDLE];
    l->ladderMode=1; strcpy(l->target,"POOP");
    if(!letters(p->start,4) || (l->start=findFour(p->start))<0 || minimum[l->start]==255) return 0;
    for(int i=0;i<ROWS && i<=l->row;i++) {
        if(!letters(p->path[i],4) || (l->path[i]=findFour(p->path[i]))<0) return 0;
    }
    if(l->row<ROWS && l->path[0]!=l->start) return 0;
    for(int j=l->row;j>0 && j>l->row-ROWS+1;j--)
        if(changed(p->path[j%ROWS],p->path[(j-1)%ROWS])!=1) return 0;
    l->finished=!strcmp(four[lastWord(l)],l->target);
    if(p->tip[0] && (!letters(p->tip,4) || (l->tip=findFour(p->tip))<0 ||
                     changed(p->tip,four[lastWord(l)])!=1)) return 0;
    if(!letters(p->target,5) || !valid(p->target)) return 0;
    strcpy(w->target,p->target);
    w->hints=p->hints;
    for(int c=0;c<LEN;c++) if(w->hints&(1u<<c)) w->known[w->target[c]-'A']=HIT;
    for(int r=0;r<w->row;r++) {
        if(!letters(p->history[r],5) || !valid(p->history[r]) || w->finished) return 0;
        strcpy(w->history[r],p->history[r]);
        int hits=score(w->history[r],w->target,w->results[r]);
        for(int c=0;c<LEN;c++) {
            int k=w->history[r][c]-'A';
            if(w->known[k]<w->results[r][c]) w->known[k]=w->results[r][c];
        }
        if(hits==LEN) w->finished=1;
        else if(r==TRIES-1) w->finished=-1;
    }
    *out=a;
    return 1;
}
static void loadApp(Journal *j,App *app,const char *folder) {
    memset(j,0,sizeof *j);
    snprintf(j->folder,sizeof j->folder,"%s",folder);
    for(int i=0;i<2;i++) {
        char *path=j->files.paths[i];
        snprintf(path,sizeof j->files.paths[i],"%s/round%d.dat",folder,i);
        Record r;
        if(readRecord(path,&r,sizeof r) && r.version==4 && r.serial>j->files.serial &&
           (r.serial&1u)==(unsigned)i && r.check==recordCheck(&r) && restore(app,&r.progress))
            j->files.serial=r.serial;
    }
    if(!j->files.serial) {
        Store old;
        initApp(app,loadPoints(&old,folder));
    }
    capture(&j->last,app);
}
static int flushApp(Journal *j,App *app) {
    Record r={0};
    r.version=4; r.serial=j->files.serial+1;
    capture(&r.progress,app);
    r.check=recordCheck(&r);
    const char *path=j->files.paths[r.serial%2];
#ifdef __PSP__
    sceIoMkdir(j->folder,0777);
#endif
    Record verify;
    int ok=writeRecord(path,&r,sizeof r) && readRecord(path,&verify,sizeof verify) &&
           !memcmp(&verify,&r,sizeof r);
    if(ok) {
        j->files.serial=r.serial;
        memcpy(&j->last,&r.progress,sizeof j->last);
        j->dirty=0;
    } else j->dirty=180;
    app->games[0].saveFailed=app->games[1].saveFailed=!ok;
    return ok;
}
// Batch typing to reduce memory stick writes. Round and balance changes are immediate.
static void autoSave(Journal *j,App *app,unsigned ev) {
    if(ev & (GIVE_UP|ADD|ERASE|PREV|NEXT|MENU|ENTER|HINT)) {
        Progress p;
        capture(&p,app);
        if(!memcmp(&j->last,&p,sizeof p)) j->dirty=0;
        else if((ev&(GIVE_UP|MENU|ENTER|HINT)) || p.points!=j->last.points) {
            flushApp(j,app);
            return;
        } else j->dirty=30;
    }
    if(j->dirty && !--j->dirty) flushApp(j,app);
}
#endif
