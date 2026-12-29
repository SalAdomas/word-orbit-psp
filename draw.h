#ifndef WORD_ORBIT_DRAW_H
#define WORD_ORBIT_DRAW_H
#include "game.h"
typedef unsigned int Color;
static Color screen[272][480] __attribute__((aligned(64)));
#define RGB(c) ((((c)&255)<<16)|((c)&65280)|((c)>>16))
#define WHITE RGB(0xffffff)
#define INK RGB(0x161b23)
#define MUTED RGB(0x525b67)
#define LINE RGB(0xd9dfe4)
#define PAPER RGB(0xf4f6f8)
#define FOCUS RGB(0x2053bc)
#define BROWN RGB(0x935e38)
#define SAND RGB(0xf7ece1)
#define GREEN RGB(0x499660)
#define GOLD RGB(0xc29a29)
#define GREY RGB(0x767d85)
#define DARKGREEN RGB(0x186c3b)
#define RED RGB(0xb22d31)
static const Color stateColor[]={RGB(0xe0e4e9),GREY,GOLD,GREEN};
static void rect(int x,int y,int w,int h,Color c) {
    for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) screen[j][i]=c;
}
static void box(int x,int y,int w,int h,Color c) {
    rect(x+2,y,w-4,h,c);
    rect(x+1,y+1,w-2,h-2,c);
    rect(x,y+2,w,h-4,c);
}
static Color mix(Color a,Color b,int t) {
    unsigned rb=0xff00ff, g=0xff00;
    return (((a&rb)*(256-t)+(b&rb)*t)>>8&rb) | (((a&g)*(256-t)+(b&g)*t)>>8&g);
}

static int nextChar(const char **s) {
    unsigned c=(unsigned char)*(*s)++;
    return (c>=32 && c<127)?(int)c-32:'?'-32;
}
static int width(int f,const char *s) {
    int w=0;
    while(*s) w+=fonts[f].info[nextChar(&s)].advance;
    return w;
}
static void text(int x,int y,int f,const char *s,Color color) {
    while(*s) {
        Glyph gl=fonts[f].info[nextChar(&s)];
        const unsigned char *p=fonts[f].pixels+gl.offset;
        for(int j=0;j<gl.h;j++) for(int i=0;i<gl.w;i++) {
            int dx=x+gl.x+i, dy=y+gl.y+j, a=*p++;
            if(a && (unsigned)dx<480 && (unsigned)dy<272)
                screen[dy][dx]=mix(screen[dy][dx],color,a+1);
        }
        x+=gl.advance;
    }
}
static void center(int x,int y,int f,const char *s,Color color) {
    text(x-width(f,s)/2,y,f,s,color);
}
static void letter(int x,int y,int f,char c,Color color) {
    char s[]={c,0};
    center(x,y,f,s,color);
}

static void button(int x,int y,char type,Color c) {
    for(int dy=-7;dy<=7;dy++) for(int dx=-7;dx<=7;dx++) {
        int a=abs(dx),b=abs(dy),d=a*a+b*b;
        if((type=='o' && d<=47 && d>=24) ||
           (type=='x' && a<=5 && b<=5 && abs(a-b)<2) ||
           (type=='s' && a<=6 && b<=6 && (a>4 || b>4)) ||
           (type=='t' && dy<=5 && 2*a<=dy+7 && (2*a>=dy+3 || dy>=4)))
            screen[y+dy][x+dx]=c;
    }
}
static void icon(int x,int y,int size,const Color *image) {
    for(int j=0;j<size;j++) memcpy(&screen[y+j][x],image+j*size,sizeof(Color)*size);
}
static void header(const Game *g,int menu) {
    icon(9,3,28,planet);
    if(menu) text(43,24,3,"WORD ORBIT",INK);
    else {
        text(43,24,3,g->ladderMode?"POOPLE":"WORDLE",INK);
        box(153,8,56,18,PAPER);
        center(181,21,0,"SELECT",MUTED);
        text(215,21,0,"Modes",MUTED);
    }
    char pts[32];
    snprintf(pts,sizeof pts,"%d pt%s",g->points,g->points==1?"":"s");
    int left=(menu?465:379)-width(1,pts);
    icon(left-23,8,18,badge);
    text(left,22,1,pts,INK);
    if(!menu) {
        rect(393,9,1,16,LINE);
        button(412,17,'s',MUTED);
        text(426,22,1,"Help",INK);
    }
    if(g->saveFailed) {
        rect(150,6,109,22,WHITE);
        text(162,21,0,"Unsaved",RED);
    }
    rect(12,33,456,1,LINE);
}
static void footer(int done) {
    rect(0,242,480,30,PAPER);
    rect(0,242,480,1,LINE);
    if(done) {
        box(160,249,51,17,INK); center(185,262,0,"START",WHITE);
        text(221,262,1,"New round",INK);
        return;
    }
    rect(16,250,5,15,MUTED); rect(11,255,15,5,MUTED); rect(17,256,3,3,PAPER);
    text(32,262,0,"Move",INK);
    button(94,257,'x',FOCUS); text(106,262,0,"Type",INK);
    button(167,257,'o',RGB(0xbd4353)); text(180,262,0,"Delete",INK);
    box(239,249,43,17,LINE); center(260,262,0,"L+R",INK);
    text(289,262,0,"Give up",INK);
    box(356,249,51,17,INK); center(381,262,0,"START",WHITE);
    text(414,262,0,"Submit",INK);
}
static void board(const Game *g,int frame) {
    for(int r=0;r<TRIES;r++) for(int c=0;c<LEN;c++) {
        int x=12+c*31,y=41+r*28;
        if(r<g->row) {
            int turn=(g->reveal && r==g->row-1)?32-g->reveal-c*6:7;
            int state=turn<3?0:g->results[r][c];
            int h=turn>0 && turn<6 ? (3-abs(turn-3))*4:0;
            rect(x,y+h,28,25-h*2,stateColor[state]);
            if(!h) letter(x+14,y+20,3,g->history[r][c],state?WHITE:INK);
            continue;
        }
        int active=r==g->row && !g->finished && !g->reveal;
        int cursor=active && c==g->col;
        int typed=active && c<g->col;
        int preview=active && !typed && (g->hints&(1u<<c));
        Color edge=cursor?FOCUS:typed?INK:active?RGB(0x9ca5af):RGB(0xcfd4d9);
        rect(x,y,28,25,edge);
        int b=cursor||typed?2:1;
        rect(x+b,y+b,28-2*b,25-2*b,preview?RGB(0xe3f4e9):WHITE);
        if(typed) letter(x+14,y+20,3,g->input[c],INK);
        else if(preview) letter(x+14,y+19,2,g->target[c],DARKGREEN);
        if(cursor && !preview) rect(x+8,y+18,12,2,(frame/30)%2?RGB(0x94ace1):FOCUS);
    }
}
static void keyboard(const Game *g) {
    for(int row=0;row<3;row++) for(int k=0;keys[row][k];k++) {
        char c=keys[row][k];
        int x=181+indent[row]+k*29, y=82+row*40;
        int state=g->known[c-'A'];
        int selected=g->kx==k && g->ky==row;
        Color bg=stateColor[state], fg=state?WHITE:INK;
        if(selected) {
            box(x-2,y-2,30,39,FOCUS);
            box(x,y,26,35,WHITE);
            box(x+1,y+1,24,33,state?bg:FOCUS);
            fg=WHITE;
        } else box(x,y,26,35,bg);
        letter(x+13,y+24,2,c,fg);
    }
}
static void info(const Game *g) {
    char label[32];
    if(g->ladderMode) snprintf(label,sizeof label,"%d move%s",g->row,g->row==1?"":"s");
    else snprintf(label,sizeof label,"Guess %d of 7",g->row+!g->reveal);
    text(181,64,2,label,INK);
    int paid=g->ladderMode && g->tip>=0;
    Color color=(g->points||paid)?(g->ladderMode?BROWN:DARKGREEN):MUTED;
    box(362,45,106,26,(g->points||paid)?(g->ladderMode?SAND:RGB(0xe3f4e9)):PAPER);
    button(376,58,'t',color);
    if(paid) text(388,63,1,"Hint used",color);
    else {
        text(388,63,1,"Hint",color);
        rect(424,52,1,12,LINE);
        text(433,63,0,"1 pt",color);
    }
    if(g->flash) {
        center(324,225,1,g->notice,g->notice==g->skipped?FOCUS:RED);
    } else if(g->ladderMode) {
        text(181,225,1,"Goal",MUTED);
        for(int i=0;i<4;i++) {
            box(221+23*i,210,21,21,BROWN);
            letter(232+23*i,226,1,g->target[i],WHITE);
        }
        if(g->tip>=0) {
            text(337,225,1,"Try",MUTED);
            text(376,226,2,four[g->tip],BROWN);
        } else {
            box(335,211,45,19,PAPER);
            center(357,225,0,"L / R",INK);
            text(387,225,0,g->edit>=0?"Pick slot":"Edit letter",MUTED);
        }
    } else if(g->hints) {
        text(239,225,1,"Hints",DARKGREEN);
        for(int i=0;i<LEN;i++) {
            if(g->hints&(1u<<i)) letter(298+24*i,226,2,g->target[i],DARKGREEN);
            else rect(291+24*i,226,14,2,RGB(0xafb6bf));
        }
    } else {
        const char *names[]={"Correct","Misplaced","Absent"};
        for(int i=0;i<3;i++) {
            int x=(int[]){189,282,392}[i];
            box(x,214,13,13,stateColor[HIT-i]);
            text(x+19,225,0,names[i],MUTED);
        }
    }
}
static void helpFooter(const Game *g) {
    rect(0,242,480,30,PAPER);
    button(22,257,'o',MUTED);
    text(37,262,1,"Back",INK);
    if(!g->finished) {
        box(127,249,45,17,INK);
        center(149,262,0,"L+R",WHITE);
        text(183,262,1,g->points?"Give up for 1 point and start over":"Give up for free when you have 0 pts",INK);
    }
}
static void rules(const Game *g) {
    text(17,60,2,"How to play",INK);
    text(17,83,1,"Find the five-letter word in seven guesses.",MUTED);
    const char *desc[]={"Right letter, right spot.","Right letter, wrong spot.",
                        "Not in the word, or an extra copy of a letter."};
    for(int i=0;i<3;i++) {
        int y=95+i*28;
        rect(17,y,23,23,stateColor[HIT-i]);
        letter(29,y+18,2,"AEN"[i],WHITE);
        text(52,y+17,1,desc[i],INK);
    }
    rect(17,184,446,1,LINE);
    icon(19,192,18,badge);
    text(52,206,1,"Earn one point for each word you solve.",INK);
    button(28,224,'t',DARKGREEN);
    text(52,229,1,"Spend one point to reveal a letter and its spot.",INK);
    helpFooter(g);
}
static void result(const Game *g) {
    int won=g->finished>0;
    center(324,86,4,won?"You got it!":"Out of guesses",INK);
    for(int i=0;i<LEN;i++) {
        int x=215+45*i;
        rect(x,105,39,39,won?GREEN:GREY);
        letter(x+20,133,4,g->target[i],WHITE);
    }
    if(won) {
        icon(279,162,18,badge);
        text(303,177,1,"+1 point",DARKGREEN);
        char s[48];
        snprintf(s,sizeof s,"Win streak  %d",g->streak);
        center(324,207,1,s,MUTED);
    } else center(324,178,1,"Try another word!",MUTED);
}
static void ladderBoard(const Game *g,int frame) {
    // The top line scrolls away when the next input would be off-screen.
    int first=g->row+(g->finished?1:2)-ROWS;
    if(first<0) first=0;
    for(int r=0;r<ROWS;r++) {
        int n=r+first, y=41+r*33;
        const char *entry=n<=g->row?four[g->path[n%ROWS]]:NULL;
        int active=n==g->row+1 && !g->finished;
        for(int i=0;i<4;i++) {
            int x=13+39*i;
            if(entry) {
                int match=entry[i]==g->target[i];
                rect(x,y,34,29,match?BROWN:RGB(0x939ba6));
                if(!match) rect(x+1,y+1,32,27,WHITE);
                letter(x+17,y+22,3,entry[i],match?WHITE:INK);
            } else {
                int typed=active && i<g->col;
                int cursor=active && i==(g->edit>=0?g->edit:g->col);
                Color edge=cursor?FOCUS:typed?INK:active?RGB(0x9ca5af):RGB(0xcfd4d9);
                rect(x,y,34,29,edge);
                int b=cursor||typed?2:1;
                rect(x+b,y+b,34-2*b,29-2*b,cursor&&typed?RGB(0xe4eeff):WHITE);
                if(typed) letter(x+17,y+22,3,g->input[i],cursor?FOCUS:INK);
                else if(cursor) rect(x+10,y+22,14,2,(frame/30)%2?RGB(0x94ace1):FOCUS);
            }
        }
    }
}

static void ladderRules(const Game *g) {
    text(17,61,2,"Reach POOP in as few moves as possible.",INK);
    text(17,84,1,"Change one letter at a time. Each step must be a word.",MUTED);
    const char *demo[]={"COOL","COOP","POOP"};
    for(int r=0;r<3;r++) {
        int x=18+153*r;
        for(int i=0;i<4;i++) {
            int hit=demo[r][i]=="POOP"[i];
            rect(x+i*29,98,26,27,hit?BROWN:LINE);
            letter(x+13+i*29,118,2,demo[r][i],hit?WHITE:INK);
        }
        if(r<2) {
            rect(x+123,111,17,2,MUTED);
            for(int j=0;j<6;j++) {
                rect(x+138-j,111-j,2,2,MUTED);
                rect(x+138-j,111+j,2,2,MUTED);
            }
        }
    }
    text(17,146,1,"Brown letters match the goal. You can still change them.",BROWN);
    text(17,170,1,"Type a new word or use L / R to choose a letter to edit.",INK);
    text(17,191,1,"Press X to type, O to erase or cancel, START to submit.",INK);
    button(24,219,'t',BROWN);
    text(41,224,1,"One point buys the next word. Finish for +1 point.",INK);
    helpFooter(g);
}
static void ladderResult(const Game *g) {
    int optimal=minimum[g->start];
    char s[60];
    center(324,78,4,g->row==optimal?"Perfect route!":"You made it!",INK);
    snprintf(s,sizeof s,"%s to POOP",four[g->start]);
    center(324,110,2,s,BROWN);
    snprintf(s,sizeof s,"Your moves   %d",g->row);
    center(324,141,1,s,INK);
    snprintf(s,sizeof s,"Fewest possible   %d",optimal);
    center(324,164,1,s,MUTED);
    icon(280,192,18,badge);
    text(304,207,1,"+1 point",DARKGREEN);
}
static void render(const Game *g,int frame) {
    memset(screen,255,sizeof screen);
    header(g,0);
    if(g->help) { if(g->ladderMode) ladderRules(g); else rules(g); return; }
    if(g->ladderMode) ladderBoard(g,frame); else board(g,frame);
    int end=g->finished && !g->reveal;
    if(end) { if(g->ladderMode) ladderResult(g); else result(g); }
    else { info(g); keyboard(g); }
    footer(end);
}
static void menuCard(int x,int mode,int selected) {
    int mid=x+108;
    box(x,79,216,145,selected?FOCUS:LINE);
    int b=selected?3:1;
    box(x+b,79+b,216-2*b,145-2*b,selected?RGB(0xf2f6ff):WHITE);
    if(selected) {
        box(x+188,90,17,17,FOCUS);
        for(int i=0;i<4;i++) rect(x+191+i,97+i,2,2,WHITE);
        for(int i=0;i<7;i++) rect(x+194+i,100-i,2,2,WHITE);
    }
    int poople=mode==POOPLE;
    const char *demo=poople?"POOP":"ANGEL";
    int n=poople?4:5;
    for(int i=0;i<n;i++) {
        int tx=mid-n*16+2+32*i;
        Color bg=poople?BROWN:(Color[]){GREEN,GREY,GREY,GOLD,GOLD}[i];
        box(tx,107,28,29,bg);
        letter(tx+14,129,3,demo[i],WHITE);
    }
    center(mid,166,4,poople?"Poople":"Wordle",INK);
    center(mid,190,1,poople?"Reach POOP by changing":"Guess a five-letter word",MUTED);
    center(mid,208,1,poople?"one letter at a time.":"in seven tries.",MUTED);
}
static void renderApp(App *app,int frame) {
    if(!app->menu) { render(current(app),frame); return; }
    memset(screen,255,sizeof screen);
    header(current(app),1);
    center(240,63,3,"Choose a mode",INK);
    menuCard(16,POOPLE,app->selection==POOPLE);
    menuCard(248,WORDLE,app->selection==WORDLE);
    rect(0,242,480,30,PAPER); rect(0,242,480,1,LINE);
    rect(122,250,5,15,MUTED); rect(117,255,15,5,MUTED); rect(123,256,3,3,PAPER);
    text(140,262,1,"Change mode",INK);
    button(287,257,'x',FOCUS);
    text(302,262,1,"Play",INK);
}
#endif
