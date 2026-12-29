#ifndef WORD_ORBIT_GAME_H
#define WORD_ORBIT_GAME_H
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { int offset,x,y,w,h,advance; } Glyph;
typedef struct { const Glyph *info; const unsigned char *pixels; } Font;
#include "generated/data.h"

#define COUNT(a) ((int)(sizeof(a)/sizeof((a)[0])))
enum { UNKNOWN, MISS, CLOSE, HIT };
enum { UP=1, DOWN=2, LEFT=4, RIGHT=8, ADD=16, ERASE=32, ENTER=64, HINT=128, HELP=256, MENU=512, PREV=1024, NEXT=2048, GIVE_UP=4096 };
enum { SILENT, TICK, TYPE, BACK, SUBMIT, ERROR_FX, HINT_FX, WIN, LOSS };
enum { TRIES=7, LEN=5, ROWS=6 };
enum { POOPLE, WORDLE };
static const char *keys[]={"QWERTYUIOP","ASDFGHJKL","ZXCVBNM"};
static const int indent[]={0,14,43};
typedef struct {
    char target[6], input[6], history[TRIES][6];
    int results[TRIES][LEN],known[26];
    int row,col,kx,ky,reveal,points,help,streak,finished,flash;
    unsigned hints;
    int saveFailed, ladderMode;
    int start, path[ROWS], edit, tip;
    const char *notice;
    char skipped[56];
} Game;

typedef struct { Game games[2]; int selection,menu; } App;
static Game *current(App *app) { return &app->games[app->selection]; }
static uint32_t seed;
static unsigned randomIndex(unsigned count) {
    seed=1664525u*seed+1013904223u;
    return (seed>>8)%count;
}

static void newGame(Game *g) {
    int streak=g->streak, points=g->points, saveFailed=g->saveFailed;
    int ladderMode=g->ladderMode;
    int previous=g->start;
    char old[6]; strcpy(old,g->target);
    memset(g,0,sizeof(*g));
    g->streak=streak;
    g->ky=1;
    g->points=points; g->saveFailed=saveFailed;
    g->ladderMode=ladderMode;
    g->edit=-1; g->tip=-1;
    if(ladderMode) {
        do { g->start=puzzles[randomIndex(COUNT(puzzles))]; } while(old[0] && g->start==previous);
        g->path[0]=g->start;
        strcpy(g->target,"POOP");
    } else {
        const char *word;
        do { word=answers[randomIndex(COUNT(answers))]; } while(!strcmp(word,old));
        strcpy(g->target,word);
    }
}

static void initApp(App *app,int points) {
    memset(app,0,sizeof *app);
    app->menu=1;
    app->games[POOPLE].ladderMode=1;
    for(int i=0;i<2;i++) {
        app->games[i].points=points;
        newGame(&app->games[i]);
    }
}

static int findFour(const char *word) {
    int lo=0, hi=COUNT(four);
    while(lo<hi) {
        int mid=(lo+hi)/2, cmp=strcmp(word,four[mid]);
        if(cmp==0) return mid;
        if(cmp<0) hi=mid; else lo=mid+1;
    }
    return -1;
}
static int lastWord(const Game *g) { return g->path[g->row%ROWS]; }
static int changed(const char *a,const char *b) {
    int count=0;
    for(int i=0;i<4;i++) count+=(a[i]!=b[i]);
    return count;
}

static int valid(const char *word) {
    int lo=0, hi=COUNT(guesses);
    while(lo<hi) {
        int mid=(lo+hi)/2, cmp=strcmp(word,guesses[mid]);
        if(cmp==0) return 1;
        if(cmp<0) hi=mid; else lo=mid+1;
    }
    return 0;
}

// Reserve exact matches before spending the remaining copies on misplaced letters.
static int score(const char *word,const char *target,int result[LEN]) {
    int left[26]={0},hits=0;
    for(int i=0;i<LEN;i++) {
        if(word[i]==target[i]) {result[i]=HIT; hits++;}
        else {result[i]=MISS; left[target[i]-'A']++;}
    }
    for(int i=0;i<LEN;i++) {
        int l=word[i]-'A';
        if(result[i]==MISS && left[l]) {left[l]--; result[i]=CLOSE;}
    }
    return hits;
}

static int errorMsg(Game *g,const char *s) {
    g->notice=s; g->flash=105;
    return ERROR_FX;
}

static int ladderAct(Game *g,unsigned buttons) {
    int id=lastWord(g);
    const char *from=four[id];
    if(buttons&HINT) {
        if(g->tip>=0) { g->flash=0; return SILENT; }
        if(g->points<=0) return errorMsg(g,"Solve a word to earn a point.");
        if(minimum[id]==255) return errorMsg(g,"No hint available.");
        g->tip=nextStep[id];
        g->points--; g->flash=0;
        return HINT_FX;
    }
    if(buttons&(PREV|NEXT)) {
        int dir=(buttons&NEXT)?1:-1;
        if(g->edit<0) {
            if(g->col)
                return errorMsg(g,"Clear your entry to use L or R.");
            g->edit=dir>0?0:3;
        } else g->edit=(g->edit+dir+4)%4;
        strcpy(g->input,from);
        g->col=4; g->flash=0;
        return TICK;
    }
    if(buttons&ERASE) {
        g->flash=0;
        if(g->edit>=0) {
            g->edit=-1; g->col=0; memset(g->input,0,sizeof g->input);
            return BACK;
        }
        if(g->col) {g->input[--g->col]=0;return BACK;}
        return SILENT;
    }
    if(buttons&ADD) {
        if(g->edit>=0) g->input[g->edit]=keys[g->ky][g->kx];
        else if(g->col<4) g->input[g->col++]=keys[g->ky][g->kx];
        else return errorMsg(g,"Press START to submit.");
        g->flash=0; return TYPE;
    }
    if(buttons&ENTER) {
        if(g->col!=4) return errorMsg(g,"Enter four letters.");
        if(changed(g->input,from)!=1) return errorMsg(g,"Change exactly one letter.");
        int to=findFour(g->input);
        if(to<0) return errorMsg(g,"Word not in dictionary.");
        g->row++;
        g->path[g->row%ROWS]=to;
        g->tip=-1; g->col=0; g->edit=-1; g->flash=0;
        memset(g->input,0,sizeof g->input);
        if(!strcmp(four[to],g->target)) {
            g->finished=1; g->points++; g->streak++;
            return WIN;
        }
        return SUBMIT;
    }
    return SILENT;
}

static int act(Game *g,unsigned buttons) {
    if((buttons&GIVE_UP) || (buttons&(PREV|NEXT))==(PREV|NEXT)) {
        if(g->finished || g->reveal) return SILENT;
        int cost=g->points>0;
        char previous[6]; strcpy(previous,g->target);
        g->points-=cost;
        g->streak=0;
        newGame(g);
        if(g->ladderMode) snprintf(g->skipped,sizeof g->skipped,
            "New puzzle  /  %s",cost?"-1 point":"Free skip");
        else snprintf(g->skipped,sizeof g->skipped,
            "It was %s  /  %s",previous,cost?"-1 point":"Free skip");
        g->notice=g->skipped;
        g->flash=145;
        return BACK;
    }
    if(g->help) {
        if(buttons & (HELP|ERASE|ADD|ENTER)) {g->help=0; return BACK;}
        return SILENT;
    }
    if(g->reveal) return SILENT;
    if(buttons&HELP) { g->help=1;return TYPE; }
    if(g->finished) {
        if(buttons&ENTER) { newGame(g); return TYPE; }
        return SILENT;
    }
    if(g->ladderMode && (buttons&(PREV|NEXT|ADD|ERASE|ENTER|HINT))) return ladderAct(g,buttons);
    if(buttons&ERASE) {
        g->flash=0;
        if(g->col) {g->input[--g->col]=0;return BACK;}
        return SILENT;
    }
    if(buttons&HINT) {
        if(g->points<=0) return errorMsg(g,"Solve a word to earn a point.");
        int options[LEN],n=0;
        for(int c=0;c<LEN;c++) {
            int found=(g->hints>>c)&1;
            for(int r=0;r<g->row;r++) if(g->results[r][c]==HIT) found=1;
            if(!found) options[n++]=c;
        }
        if(!n) return errorMsg(g,"All letters are already known.");
        int hint=options[randomIndex(n)];
        g->hints|=1u<<hint;
        g->points--;
        g->known[g->target[hint]-'A']=HIT;
        g->flash=0; return HINT_FX;
    }
    if(buttons&ENTER) {
        if(g->col!=LEN) return errorMsg(g,"Enter all five letters.");
        if(!valid(g->input)) return errorMsg(g,"Word not in dictionary.");
        for(int r=0;r<g->row;r++)
            if(!strcmp(g->input,g->history[r])) return errorMsg(g,"Already guessed.");
        strcpy(g->history[g->row],g->input);
        int hits=score(g->input,g->target,g->results[g->row]);
        g->row++;
        g->reveal=32; g->flash=0;
        g->col=0; memset(g->input,0,sizeof(g->input));
        if(hits==LEN) { g->finished=1; g->streak++; g->points++; }
        else if(g->row==TRIES) { g->finished=-1; g->streak=0; }
        return SUBMIT;
    }
    if(buttons&ADD) {
        if(g->col>=LEN) return errorMsg(g,"Press START to submit.");
        g->input[g->col++]=keys[g->ky][g->kx]; g->flash=0;
        return TYPE;
    }
    int dx=!!(buttons&RIGHT)-!!(buttons&LEFT);
    int dy=!!(buttons&DOWN)-!!(buttons&UP);
    if(dx||dy) {
        int old=indent[g->ky]+g->kx*29;
        g->ky=(g->ky+dy+3)%3;
        int n=(int)strlen(keys[g->ky]);
        int col=(old-indent[g->ky]+14)/29;
        if(col<0) col=0;
        if(col>=n) col=n-1;
        g->kx=(col+dx+n)%n;
        return TICK;
    }
    return SILENT;
}

static int tick(Game *g) {
    if(g->help) return SILENT;
    if(g->flash) g->flash--;
    if(g->reveal) {
        int t=32-(--g->reveal);
        if(t%6==3 && t/6<LEN) {
            int r=g->row-1,c=t/6,k=g->history[r][c]-'A';
            if(g->known[k]<g->results[r][c]) g->known[k]=g->results[r][c];
            return TICK;
        }
        if(!g->reveal && g->finished) return g->finished==1?WIN:LOSS;
    }
    return SILENT;
}

static int appAct(App *app,unsigned ev) {
    Game *g=current(app);
    if(app->menu) {
        if(ev&ADD) { app->menu=0; return TYPE; }
        if(ev&(UP|DOWN|LEFT|RIGHT)) {
            app->selection^=1;
            return TICK;
        }
        return SILENT;
    }
    if(ev&MENU) {
        g->help=0; app->menu=1;
        return BACK;
    }
    int sound=act(g,ev);
    app->games[app->selection^1].points=g->points;
    return sound;
}

typedef struct { unsigned previous; int held,latched; } Repeat;
static unsigned pressed(Repeat *r,unsigned now) {
    unsigned event=now & ~r->previous;
    // A squeeze may span several frames. Rearm only after both buttons lift.
    unsigned shoulders=now&(PREV|NEXT);
    if(!shoulders) r->latched=0;
    if(r->latched) event&=~(PREV|NEXT);
    else if(shoulders==(PREV|NEXT) && (event&shoulders)) {
        r->latched=1;
        event=GIVE_UP;
    }
    unsigned dir=now&15;
    if(!dir || dir!=(r->previous&15)) r->held=0;
    else if(++r->held>=17 && (r->held-17)%5==0) event|=dir;
    r->previous=now;
    return event;
}
#endif
