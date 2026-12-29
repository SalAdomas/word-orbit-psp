#include "draw.h"
#include <assert.h>
#include "points.h"
#include <unistd.h>

static void saveScreen(const char *name) {
    FILE *f=fopen(name,"wb");
    assert(f);
    fprintf(f,"P6\n480 272\n255\n");
    for(int y=0;y<272;y++) for(int x=0;x<480;x++) fwrite(&screen[y][x],1,3,f);
    fclose(f);
}
static void snapshot(Game *g,const char *name) {
    render(g,0);
    saveScreen(name);
}
static void guess(Game *g,const char *word) {
    assert(!g->col);
    for(int i=0;i<5;i++) {
        for(int j=0;j<3 && !strchr(keys[g->ky],word[i]);j++) act(g,DOWN);
        for(int j=0;j<10 && keys[g->ky][g->kx]!=word[i];j++) act(g,RIGHT);
        assert(act(g,ADD)==TYPE);
    }
    assert(!strcmp(g->input,word));
    assert(act(g,ENTER)==SUBMIT);
    for(int i=0;i<32;i++) {tick(g);render(g,i);}
}
static void snapApp(App *a,const char *name) {
    renderApp(a,0);
    saveScreen(name);
}
static void typeFour(App *a,const char *word) {
    Game *g=current(a);
    for(int i=0;i<4;i++) {
        for(int j=0;j<3 && !strchr(keys[g->ky],word[i]);j++) appAct(a,DOWN);
        for(int j=0;j<10 && keys[g->ky][g->kx]!=word[i];j++) appAct(a,RIGHT);
        assert(appAct(a,ADD)==TYPE);
    }
    assert(!strcmp(g->input,word));
}
static void duoTests(void) {
    App app; initApp(&app,0);
    assert(app.menu && app.selection==POOPLE);
    snapApp(&app,"menu.ppm");
    appAct(&app,RIGHT); snapApp(&app,"menu2.ppm");
    assert(app.selection==WORDLE);
    appAct(&app,ADD); assert(!app.menu && !current(&app)->ladderMode);
    appAct(&app,ADD); assert(!strcmp(current(&app)->input,"A"));
    appAct(&app,MENU); appAct(&app,LEFT); appAct(&app,ADD);
    Game *g=current(&app);
    assert(g->ladderMode && !app.menu && !g->col);
    assert(appAct(&app,HINT)==ERROR_FX && g->points==0);
    int oldStart=g->start;
    appAct(&app,HELP); appAct(&app,ENTER);
    assert(g->start==oldStart && !g->help);
    appAct(&app,GIVE_UP);
    assert(g->start!=oldStart && !g->help && g->points==0);
    g->start=g->path[0]=findFour("GERM");
    appAct(&app,HELP); snapApp(&app,"rules4.ppm"); appAct(&app,ERASE);
    typeFour(&app,"POOP");
    assert(appAct(&app,ENTER)==ERROR_FX && !g->row);
    for(int i=0;i<4;i++) appAct(&app,ERASE);
    typeFour(&app,"GERM"); assert(appAct(&app,ENTER)==ERROR_FX && !g->row);
    for(int i=0;i<4;i++)appAct(&app,ERASE);
    typeFour(&app,"GERZ");assert(appAct(&app,ENTER)==ERROR_FX && !g->row);
    for(int i=0;i<4;i++)appAct(&app,ERASE);
    assert(appAct(&app,PREV)==TICK && g->edit==3);
    appAct(&app,NEXT); assert(g->edit==0);
    while(!strchr(keys[g->ky],'P')) appAct(&app,UP);
    while(keys[g->ky][g->kx]!='P') appAct(&app,RIGHT);
    appAct(&app,ADD);
    assert(!strcmp(g->input,"PERM")); snapApp(&app,"quick.ppm");
    assert(appAct(&app,ENTER)==SUBMIT);
    const char *path[]={"PERK","PEEK","PEEP","PREP","PROP","POOP"};
    for(int i=0;i<6;i++) {
        typeFour(&app,path[i]);
        assert(appAct(&app,ENTER)==(i==5?WIN:SUBMIT));
        if(i==2) snapApp(&app,"poople.ppm");
    }
    assert(g->finished && g->points==1 && g->row==7);
    snapApp(&app,"complete.ppm");
    appAct(&app,MENU);appAct(&app,UP);appAct(&app,ADD);
    assert(current(&app)->points==1 && !strcmp(current(&app)->input,"A"));
    appAct(&app,MENU);appAct(&app,DOWN);appAct(&app,ADD);appAct(&app,ENTER);
    assert(g->row==0 && !g->finished && g->start!=findFour("GERM"));
    assert(appAct(&app,HINT)==HINT_FX && g->points==0 && g->tip==nextStep[g->start]);
    assert(appAct(&app,HINT)==SILENT && !g->points && !app.games[WORDLE].points);
    snapApp(&app,"laddertip.ppm");
    for(int i=0;i<COUNT(four);i++) {
        assert(findFour(four[i])==i);
        if(minimum[i]==255) continue;
        if(!minimum[i]) {assert(!strcmp(four[i],"POOP"));continue;}
        assert(minimum[i]==minimum[nextStep[i]]+1);
        assert(changed(four[i],four[nextStep[i]])==1);
        for(int j=0;j<i;j++) if(changed(four[i],four[j])==1)
            assert(abs(minimum[i]-minimum[j])<=1);
    }
    for(int i=0;i<COUNT(puzzles);i++) {
        newGame(g);
        g->start=g->path[0]=puzzles[i];
        g->points=minimum[g->start];
        while(!g->finished) {
            assert(appAct(&app,HINT)==HINT_FX);
            typeFour(&app,four[g->tip]);
            appAct(&app,ENTER);
            renderApp(&app,0);
        }
        assert(g->row==minimum[g->start] && g->points==1);
    }
    printf("Poople OK: %d solvable starts, %d words. Mode switching, menu, hints, edits and scoring passed.\n",COUNT(puzzles),COUNT(four));
}

static int savePoints(Store *s,int points) {
    // Fixture for the version 2/3 format.
    Balance b={1,s->serial+1,(uint32_t)points,0};
    b.check=~(b.serial^b.balance);
    if(!writeRecord(s->paths[b.serial%2],&b,sizeof b)) return 0;
    s->serial=b.serial;
    return 1;
}
static void inputEvent(Journal *j,App *app,unsigned ev) {
    if(ev) appAct(app,ev);
    autoSave(j,app,ev);
}
static void saveTests(void) {
    char folder[]="/tmp/wordorbit4.XXXXXX";
    assert(mkdtemp(folder));
    Store legacy;
    assert(!loadPoints(&legacy,folder));
    assert(savePoints(&legacy,4));
    Journal j; App app;
    loadApp(&j,&app,folder);
    assert(app.menu && current(&app)->points==4);
    inputEvent(&j,&app,ADD);
    Game *g=current(&app);
    int id=g->start;
    inputEvent(&j,&app,HINT);
    int tip=g->tip;
    assert(tip>=0 && g->points==3);
    inputEvent(&j,&app,ADD);
    for(int i=0;i<32;i++) inputEvent(&j,&app,0);
    loadApp(&j,&app,folder);
    assert(app.menu && g->points==3 && g->tip==tip && g->start==id && !strcmp(g->input,"A"));
    inputEvent(&j,&app,ADD);
    inputEvent(&j,&app,HELP); inputEvent(&j,&app,ENTER);
    assert(g->points==3 && g->tip==tip && g->start==id);
    inputEvent(&j,&app,MENU);inputEvent(&j,&app,RIGHT);inputEvent(&j,&app,ADD);
    g=current(&app);
    strcpy(g->target,"APPLE");
    strcpy(g->input,"ANGEL"); g->col=5;
    inputEvent(&j,&app,ENTER);
    assert(g->reveal && g->row==1);
    loadApp(&j,&app,folder);
    assert(app.selection==WORDLE && g->known[0]==HIT && g->known[4]==CLOSE && !g->reveal);
    inputEvent(&j,&app,ADD); inputEvent(&j,&app,HINT);
    unsigned hints=g->hints;
    assert(hints && g->points==2);
    inputEvent(&j,&app,ADD);
    inputEvent(&j,&app,MENU);
    loadApp(&j,&app,folder);
    assert(app.menu && g->hints==hints && !strcmp(g->input,"A") && g->points==2);
    assert(app.games[0].tip==tip && app.games[0].points==2);
    inputEvent(&j,&app,ADD);
    snapApp(&app,"resumed.ppm");
    Repeat r={0};
    inputEvent(&j,&app,pressed(&r,PREV));
    inputEvent(&j,&app,pressed(&r,PREV|NEXT));
    for(int i=0;i<90;i++) inputEvent(&j,&app,pressed(&r,PREV|NEXT));
    inputEvent(&j,&app,pressed(&r,NEXT));inputEvent(&j,&app,pressed(&r,PREV|NEXT));
    assert(g->points==1 && !g->row && !g->col && !g->hints && strcmp(g->target,"APPLE"));
    assert(app.games[0].points==1 && app.games[0].tip==tip);
    snapApp(&app,"paid_skip.ppm");
    char newWord[6]; strcpy(newWord,g->target);
    loadApp(&j,&app,folder);
    assert(!strcmp(g->target,newWord) && g->points==1);
    inputEvent(&j,&app,LEFT); inputEvent(&j,&app,ADD);
    g=current(&app);
    pressed(&r,0);
    inputEvent(&j,&app,pressed(&r,PREV|NEXT));
    assert(g->start!=id && !g->col && !g->row && g->tip==-1 && !g->points);
    int paidStart=g->start;
    loadApp(&j,&app,folder);
    assert(g->start==paidStart && !g->points && !g->col && g->tip==-1);
    inputEvent(&j,&app,ADD);
    pressed(&r,0);
    inputEvent(&j,&app,pressed(&r,NEXT));assert(g->edit==0);
    inputEvent(&j,&app,pressed(&r,PREV|NEXT));
    assert(g->start!=paidStart && !g->points && g->edit==-1);
    snapApp(&app,"free_skip.ppm");
    int freeStart=g->start;
    loadApp(&j,&app,folder);
    assert(g->start==freeStart && !g->points);
    // A truncated newest file must leave the preceding full snapshot usable.
    assert(writeRecord(j.files.paths[j.files.serial%2],"bad",3));
    loadApp(&j,&app,folder);
    assert(g->start==paidStart && g->points==0);
    inputEvent(&j,&app,ADD);
    for(int i=0;i<8;i++) {
        const char *to=four[nextStep[lastWord(g)]];
        if(!strcmp(to,"POOP")) break;
        typeFour(&app,to);inputEvent(&j,&app,ENTER);
    }
    typeFour(&app,"POOP"); inputEvent(&j,&app,ENTER);
    assert(g->finished && g->points==1);
    loadApp(&j,&app,folder);
    assert(g->finished && g->points==1);
    inputEvent(&j,&app,ADD); inputEvent(&j,&app,GIVE_UP);
    assert(g->finished && g->points==1);
    inputEvent(&j,&app,ENTER);
    inputEvent(&j,&app,MENU);inputEvent(&j,&app,RIGHT);inputEvent(&j,&app,ADD);
    g=current(&app);
    strcpy(g->input,g->target);g->col=5;
    inputEvent(&j,&app,ENTER);
    loadApp(&j,&app,folder);
    assert(g->finished && g->streak==1 && g->points==2);
    inputEvent(&j,&app,ADD);inputEvent(&j,&app,ENTER);
    assert(!g->finished && g->points==2 && g->streak==1);
    inputEvent(&j,&app,GIVE_UP);
    assert(!g->streak && g->points==1);
    inputEvent(&j,&app,GIVE_UP);
    inputEvent(&j,&app,GIVE_UP);
    assert(!g->points);
    loadApp(&j,&app,folder);
    assert(!g->points && !g->row);
    assert(loadPoints(&legacy,folder)==4);
    for(int i=0;i<2;i++) {unlink(j.files.paths[i]);unlink(legacy.paths[i]);}
    rmdir(folder);
    printf("Save migration, both modes, rewards, hints, partial inputs, paid/free skips, hold lock and fallback OK.\n");
}

int main(void) {
    saveTests();
    duoTests();
    Game g={0};
    newGame(&g);
    char folder[]="/tmp/wordorbit.XXXXXX";
    assert(mkdtemp(folder));
    Store store;
    assert(loadPoints(&store,folder)==0);
    snapshot(&g,"start.ppm");
    assert(act(&g,HINT)==ERROR_FX && !g.points && !g.hints);
    snapshot(&g,"empty.ppm");
    for(int i=0;i<3;i++) {
        char word[6];
        strcpy(word,g.target);
        guess(&g,word);
        assert(g.finished==1 && g.points==i+1);
        assert(act(&g,HINT)==SILENT && g.points==i+1);
        assert(savePoints(&store,g.points));
        assert(loadPoints(&store,folder)==i+1);
        act(&g,ENTER);
    }
    strcpy(g.target,"APPLE");
    Repeat repeat={0};
    assert(pressed(&repeat,ADD)==ADD);
    assert(!pressed(&repeat,ADD));
    assert(!pressed(&repeat,0));
    assert(act(&g,ERASE)==SILENT);
    assert(act(&g,ADD)==TYPE && !strcmp(g.input,"A"));
    assert(act(&g,ENTER)==ERROR_FX && g.row==0);
    assert(act(&g,ERASE)==BACK && !g.col);
    for(int i=0;i<5;i++)act(&g,ADD);
    assert(act(&g,ENTER)==ERROR_FX && g.row==0);
    for(int i=0;i<5;i++)act(&g,ERASE);
    guess(&g,"ANGEL");
    assert(g.results[0][0]==HIT && g.results[0][1]==MISS && g.results[0][3]==CLOSE);
    guess(&g,"PLANE");
    snapshot(&g,"example.ppm");
    act(&g,HELP); snapshot(&g,"help.ppm"); act(&g,ERASE);
    assert(g.points==3);
    for(int i=0;i<3;i++) {
        unsigned old=g.hints;
        assert(act(&g,HINT)==HINT_FX);
        assert(g.points==2-i && (g.hints&17)==0 && g.hints!=old);
        assert(savePoints(&store,g.points));
        assert(loadPoints(&store,folder)==g.points);
        if(!i) snapshot(&g,"hint.ppm");
    }
    assert(g.hints==14 && !g.points && act(&g,HINT)==ERROR_FX);
    g.points=1;
    assert(act(&g,HINT)==ERROR_FX && g.points==1);
    g.points=0;
    guess(&g,"APPLE");
    assert(g.finished==1 && g.streak==4 && g.points==1);
    snapshot(&g,"win.ppm");
    act(&g,ENTER); assert(!g.row && strcmp(g.target,"APPLE"));
    assert(g.points==1 && !g.hints && !g.flash);
    assert(savePoints(&store,g.points));
    assert(loadPoints(&store,folder)==1);
    FILE *f=fopen(store.paths[store.serial%2],"wb");
    assert(f); fputs("bad",f); fclose(f);
    assert(loadPoints(&store,folder)==0);
    for(int i=0;i<2;i++) unlink(store.paths[i]);
    rmdir(folder);
    strcpy(g.target,"ANGEL");
    for(int i=0;i<7;i++)guess(&g,answers[i]);
    assert(g.finished==-1 && !g.streak && g.points==1);
    snapshot(&g,"loss.ppm");
    for(int i=0;i<COUNT(answers);i++) {
        const char *target=answers[i];
        assert(valid(target));
        for(int j=0;j<COUNT(guesses);j++) {
            const char *word=guesses[j]; int res[5];
            int hits=score(word,target,res);
            assert((hits==5)==!strcmp(word,target));
            for(int k=0;k<5;k++) {
                assert((word[k]==target[k])==(res[k]==HIT));
                int total=0,used=0,allowed=0;
                for(int l=0;l<5;l++) {
                    total+=target[l]==word[k]; allowed+=word[l]==word[k];
                    used+=(word[l]==word[k] && res[l]!=MISS);
                }
                assert(used==(total<allowed?total:allowed));
            }
        }
    }
    printf("OK: %d possible answer/guess combinations, controls, points, persistence, hints and end states.\n", COUNT(answers)*COUNT(guesses));
}
