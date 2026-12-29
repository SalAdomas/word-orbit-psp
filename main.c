#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspaudio.h>
#include <pspge.h>
#include <psprtc.h>
#include "draw.h"
#include "points.h"

PSP_MODULE_INFO("Word Orbit",0,4,0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);

static volatile int running=1;
static int quit(int a,int b,void *arg) {
    (void)a; (void)b; (void)arg;
    running=0;
    return 0;
}
static int callbacks(SceSize size,void *data) {
    (void)size; (void)data;
    int cb=sceKernelCreateCallback("HOME",quit,NULL);
    sceKernelRegisterExitCallback(cb);
    sceKernelSleepThreadCB();
    return 0;
}

static unsigned controls(void) {
    SceCtrlData pad={0};
    sceCtrlPeekBufferPositive(&pad,1);
    unsigned b=pad.Buttons;
    return (b&PSP_CTRL_UP?UP:0) | (b&PSP_CTRL_DOWN?DOWN:0)
        | (b&PSP_CTRL_LEFT?LEFT:0) | (b&PSP_CTRL_RIGHT?RIGHT:0)
        | (b&PSP_CTRL_CROSS?ADD:0) | (b&PSP_CTRL_CIRCLE?ERASE:0)
        | (b&PSP_CTRL_START?ENTER:0) | (b&PSP_CTRL_TRIANGLE?HINT:0)
        | (b&PSP_CTRL_SQUARE?HELP:0) | (b&PSP_CTRL_SELECT?MENU:0)
        | (b&PSP_CTRL_LTRIGGER?PREV:0) | (b&PSP_CTRL_RTRIGGER?NEXT:0);
}

// Small, non-blocking synthesized UI clicks and sweeps.
#define SAMPLES 2048
static short fx[9][SAMPLES] __attribute__((aligned(64)));
static int channel;
static void initSound(void) {
    channel=sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL,SAMPLES,PSP_AUDIO_FORMAT_MONO);
    const int freq[]={0,900,520,490,620,190,420,710,310};
    const int sweep[]={0,-45,330,-290,510,-95,1350,970,-205};
    for(int k=1;k<=LOSS;k++) {
        unsigned phase=0;
        int n=(k==TICK?680:SAMPLES);
        for(int i=0;i<n;i++) {
            phase+=(freq[k]+sweep[k]*i/n)*65536/44100;
            int value=abs((int)(phase&65535)-32768)-16384;
            fx[k][i]=value*(n-i)/n*(i<40?i:40)/40/(k==TICK?6:3);
        }
    }
}
static void play(int sound) {
    if(channel>=0 && sound) sceAudioOutput(channel,PSP_AUDIO_VOLUME_MAX,fx[sound]);
}
int main(int argc,char **argv) {
    int thread=sceKernelCreateThread("ExitThread",callbacks,0x11,0x1000,0,NULL);
    if(thread>=0) sceKernelStartThread(thread,0,NULL);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
    sceDisplaySetMode(0,480,272);
    Color *vram=(Color *)((uintptr_t)sceGeEdramGetAddr()|0x40000000u);
    uint64_t time=0;
    sceRtcGetCurrentTick(&time);
    seed=(uint32_t)time^sceKernelGetSystemTimeLow();
    initSound();
    App app; Repeat repeat={0};
    const char *root=(argc>0 && argv && argv[0] && !strncmp(argv[0],"ef0:",4))
        ? "ef0:/PSP/WORDORBIT" : "ms0:/PSP/WORDORBIT";
    Journal journal;
    loadApp(&journal,&app,root);
    int frame=0,buf=0;
    repeat.previous=controls();
    while(running) {
        if(!app.menu) play(tick(current(&app)));
        unsigned now=controls();
        unsigned ev=app.menu?(now & ~repeat.previous):pressed(&repeat,now);
        if(app.menu) { repeat.previous=now; repeat.held=0; }
        if(ev) play(appAct(&app,ev));
        autoSave(&journal,&app,ev);
        renderApp(&app,frame);
        Color *back=vram+buf*272*512;
        for(int i=0;i<272;i++) memcpy(back+i*512,screen[i],480*sizeof(Color));
        sceDisplaySetFrameBuf(back,512,PSP_DISPLAY_PIXEL_FORMAT_8888,PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
        buf^=1;
        frame=(frame+1)%7920;
    }
    if(journal.dirty) flushApp(&journal,&app);
    if(channel>=0) sceAudioChRelease(channel);
    sceKernelExitGame();
    return 0;
}
