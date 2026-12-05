#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fat.h>
#include <filesystem.h>
#include "assets.h"
#include "sfx.h"
static void effectPlay(const signed char *data, unsigned int size){
    DC_FlushRange(data,size);
    soundPlaySample(data,SoundFormat_8Bit,size,16000,100,64,false,0);
}
#define EFFECT(name) effectPlay(sfx_##name,sizeof(sfx_##name))
#define C(r,g,b) (RGB15(r,g,b)|BIT(15))
static u16 buf[256*192],*v=buf,*screen,*subscreen, bottom[256*192];
static int cookies=0;
static int lives=10,level=0,unlocked=0,tokens=0,storage=0;
static const char *worlds[]={"New MooVille","Midnight City","Whispering Woods","Forgotten Sewers","Moonlight Mountains","Haunted MooManor","Industrial District","Streudel's Fortress"};
static int voiceReady=0, voiceChannel=-1, voiceIndex=0;
static const char *voiceScene=NULL;
static unsigned char voiceBuffer[187992] __attribute__((aligned(32)));
static void voiceStop(void){if(voiceChannel>=0){soundKill(voiceChannel);voiceChannel=-1;}}
static void voiceGroup(const char *name){voiceScene=name;voiceIndex=0;}
static void voicePlay(const char *name){voiceStop();if(!voiceReady)return;char path[96];snprintf(path,sizeof path,"nitro:/voice/%s.raw",name);FILE *f=fopen(path,"rb");if(!f)return;size_t n=fread(voiceBuffer,1,sizeof voiceBuffer,f);fclose(f);if(n){DC_FlushRange(voiceBuffer,n);voiceChannel=soundPlaySample(voiceBuffer,SoundFormat_8Bit,n,16000,127,64,false,0);}}
static void voiceNext(void){if(voiceScene){char name[64];snprintf(name,sizeof name,"%s.%03d",voiceScene,++voiceIndex);voicePlay(name);}}

void rect(int x,int y,int w,int h,u16 c){int a=x<0?0:x,b=x+w>256?256:x+w;for(int j=y<0?0:y;j<y+h&&j<192;j++)for(int i=a;i<b;i++)v[j*256+i]=c;}
void pic(int n,int x,int y,int s){for(int j=0;j<96;j+=s)for(int i=0;i<64;i+=s){u16 c=pics[n][j*64+i];if(c)rect(x+i/s,y+j/s,1,1,c);}}
void bg(int w,int scroll){if(w>=8){memcpy(buf,cuts[w-8],sizeof buf);return;}for(int y=0;y<192;y++){int off=(scroll/4)&255;for(int x=0;x<256;x++)buf[y*256+x]=scenes[w][y*256+((x+off)&255)];}}
void text(int x,int y,const char *s,u16 c){int start=x;for(;*s;s++){if(*s=='\n'||x>248){x=start;y+=13;if(*s=='\n')continue;}unsigned ch=(unsigned char)*s;if(ch<32||ch>126)ch=63;for(int j=0;j<12;j++)for(int i=0;i<8;i++)if(glyphs[(ch-32)*12+j]&(1<<i))rect(x+i,y+j,1,1,c);x+=7;}}
void center(int y,const char *s,u16 c){text((256-7*strlen(s))/2,y,s,c);}
void lower(void){v=bottom;rect(0,0,256,192,C(5,10,17));}
void upper(void){v=buf;}
void item(int kind,int x,int y){u16 gold=C(29,19,5),dark=C(16,8,2);if(kind==0){rect(x,y,12,12,gold);for(int i=2;i<12;i+=4){rect(x+i,y,1,12,dark);rect(x,y+i,12,1,dark);}}else if(kind==1){rect(x+2,y,8,12,gold);rect(x,y+2,12,8,gold);rect(x+3,y+3,2,2,dark);rect(x+8,y+6,2,2,dark);rect(x+4,y+9,2,2,dark);}else if(kind==2){rect(x,y+2,5,5,C(31,3,5));rect(x+6,y+2,5,5,C(31,3,5));rect(x+2,y+5,7,4,C(31,3,5));rect(x+4,y+9,3,2,C(31,3,5));}else if(kind==3){rect(x,y,14,14,C(3,24,7));rect(x+3,y+7,3,3,C(31,31,31));rect(x+6,y+9,3,3,C(31,31,31));rect(x+8,y+4,3,6,C(31,31,31));}else{rect(x,y,2,32,C(31,31,31));for(int a=0;a<4;a++)for(int b=0;b<3;b++)rect(x+2+a*4,y+b*4,4,4,(a+b)%2?C(0,0,0):C(31,31,31));}}
void hud(int l,int x,int end){char t[64];lower();rect(8,8,240,35,C(9,17,24));center(10,worlds[l/10],C(31,31,31));sprintf(t,"WORLD %d-%d",l/10+1,l%10+1);center(25,t,C(31,31,31));sprintf(t,"Lives %d    Waffles %d",lives,tokens);center(58,t,C(31,29,18));rect(10,84,236,60,C(3,5,10));rect(25,112,206,8,C(14,17,21));rect(25,112,206*x/end,8,C(10,27,12));for(int i=0;i<5;i++)rect(25+i*51,112,3,8,C(31,31,31));pic(0,17+206*x/end,88,4);text(17,128,"START",C(31,31,31));text(196,128,"FINISH",C(31,31,31));for(int i=0;i<3;i++){if(cookies&(1<<i))item(1,98+i*24,151);else rect(98+i*24,151,12,12,C(12,15,18));}center(177,"A Jump   B Attack",C(24,26,29));upper();}
void frame(void){swiWaitForVBlank();dmaCopy(buf,screen,sizeof buf);dmaCopy(bottom,subscreen,sizeof bottom);scanKeys();}
void waitA(void){do{frame();}while(!(keysDown()&KEY_A));}
void talkpage(int who,const char *name,const char *line,int scene){bg(scene,0);lower();rect(0,0,256,192,C(0,0,0));upper();if(who>=0)pic(who,96,94,1);rect(5,5,246,85,C(0,0,0));rect(7,7,242,81,C(31,31,31));text(13,10,name,C(3,3,3));text(13,28,line,C(3,3,3));text(214,73,"A >",C(3,3,3));waitA();}
void talk(int who,const char *name,const char *line,int scene){voiceNext();char page[145];while(*line){int n=0,cols=0,rows=1;while(*line&&rows<=3&&n<140){int len=0;while(line[len]&&line[len]!=' '&&line[len]!='\n')len++;if(*line=='\n'||(cols&&cols+len>32)){if(rows==3)break;page[n++]='\n';rows++;cols=0;if(*line=='\n')line++;continue;}if(*line==' '){if(cols)page[n++]=' ',cols++;line++;}else{page[n++]=*line++;cols++;}}page[n]=0;talkpage(who,name,page,scene);while(*line==' '||*line=='\n')line++;}voiceStop();}
void fade(int from,int to){for(int i=0;i<=16;i++){int n=from+(to-from)*i/16;*(volatile u16*)0x0400006c=0x8000|n;*(volatile u16*)0x0400106c=0x8000|n;frame();frame();}}
void complete(void){fade(0,16);rect(0,0,256,192,C(0,0,0));lower();rect(0,0,256,192,C(0,0,0));upper();center(90,"Level Complete",C(31,31,31));fade(16,0);for(int i=0;i<100;i++)frame();fade(0,16);rect(0,0,256,192,C(0,0,0));frame();*(volatile u16*)0x0400006c=0;*(volatile u16*)0x0400106c=0;}
static const char *savePaths[]={"sd:/BatESSA.sav","fat:/BatESSA.sav","/BatESSA.sav"};
static int savePath=-1, hasSave=0, saveStatus=0, finished=0;
static int cookieHistory[80];
static int readSave(const char *path){
    FILE *f=fopen(path,"rb"); if(!f)return 0;
    int a[5]={0}; size_t n=fread(a,sizeof(int),5,f);
    int history[80]={0};
    int ok=n>=4 && (a[0]==110 || (a[0]==120 && n==5)) && a[1]>=0 && a[1]<80 && a[2]>=0 && a[3]>=0;
    if(ok && a[0]==120)ok=fread(history,sizeof(int),80,f)==80;
    fclose(f); if(!ok)return 0;
    unlocked=level=a[1]; lives=a[2]>0?a[2]:10; tokens=a[3]; finished=a[0]==120 && a[4]==1;
    memcpy(cookieHistory,history,sizeof history); return 1;
}
void save(void){
    saveStatus=-1;
    if(!storage)return;
    int a[]={120,unlocked,lives,tokens,finished};
    for(int j=0;j<3;j++){
        int i=savePath>=0?(savePath+j)%3:j;
        FILE *f=fopen(savePaths[i],"wb"); if(!f)continue;
        int ok=fwrite(a,sizeof(int),5,f)==5 && fwrite(cookieHistory,sizeof(int),80,f)==80;
        if(fflush(f)!=0)ok=0;
        if(fclose(f)!=0)ok=0;
        if(ok){savePath=i;hasSave=1;saveStatus=1;return;}
    }
}
void load(void){
    storage=fatInitDefault();
    if(!storage){saveStatus=-1;return;}
    for(int i=0;i<3;i++)if(readSave(savePaths[i])){savePath=i;hasSave=1;saveStatus=1;return;}
}
static void newGame(void){
    unlocked=level=tokens=finished=0;lives=10;memset(cookieHistory,0,sizeof cookieHistory);save();
}
void intro(void){voiceGroup("intro");talk(-1,"Narrator","It was a calm, peaceful day\nin New MooVille...",0);talk(1,"DaisyBelle","I'm bored.",0);talk(2,"Cookie","Moo Moo Moo Moo\n(let's play a game).",0);talk(1,"DaisyBelle","Nah, I would rather watch\npaint dry.",0);talk(0,"MooCow","I mean, DaisyBelle, you\ncould be a princess.",0);talk(1,"DaisyBelle","Absolutely.",0);EFFECT(spark);for(int t=0;t<75;t++){bg(0,0);pic(4,96,48,1);for(int i=0;i<30;i++)rect((i*71+t*3)%256,(i*43+t*5)%192,3,3,C(31,25,31));frame();}talk(5,"Evil Doctor Streudel","MWAHAHA! I have captured\nyour sister!",7);talk(3,"MooCow","I'll rescue you little sister!",0);voiceGroup(NULL);}
#include "levels.h"

#include "story.h"
static void fallSequence(void){lives--;save();black();center(90,"You Fell.",C(31,0,0));lower();rect(0,0,256,192,C(0,0,0));char msg[40];snprintf(msg,sizeof msg,"%d Lives Remaining",lives);center(90,msg,C(31,31,31));upper();voicePlay("fall");for(int i=0;i<180;i++)frame();voiceStop();}
int play(int l){const Stage *s=&stages[l];cookies=0;int checkpoint=0;int x=20,y=112,vy=0,grounded=1,face=1,shot=0,px=0,py=0,pdir=1,dead[12]={0},got[12]={0},hp=0,clock=0;while(1){int k=keysHeld(),d=keysDown();if(d&KEY_START)return -1;if(k&KEY_RIGHT){x+=3;face=1;}if(k&KEY_LEFT){x-=3;face=-1;}if(x<0)x=0;if(x>s->end)x=s->end;if((d&KEY_A)&&grounded){vy=-12;grounded=0;EFFECT(jump);}if((d&KEY_B)&&!shot){shot=35;px=x+16;py=y+24;pdir=face;}if(shot){px+=pdir*5;shot--;}
 int old=y+48;vy++;if(vy>9)vy=9;y+=vy;grounded=0;for(int i=0;i<s->n;i++){Platform p=s->p[i];if(vy>=0&&old<=p.y&&y+48>=p.y&&x+25>p.x&&x+7<p.x+p.w){y=p.y-48;vy=0;grounded=1;}}if(y>192){fallSequence();if(lives<=0)return 3;if(checkpoint){x=checkpoint;y=0;vy=0;continue;}return 2;}
 int cam=x-80;if(cam<0)cam=0;int cy=y<8?y-8:0;bg(l/10,cam);for(int i=0;i<s->n;i++){Platform p=s->p[i];rect(p.x-cam,p.y-cy,p.w,p.y==160?192:10,C(13,9,7));if(p.y<150)rect(p.x-cam,p.y-cy,p.w,9,C(15,10,8));u16 tops[]={C(10,24,12),C(15,16,18),C(26,15,4),C(9,17,16),C(28,30,31),C(12,13,8),C(20,20,22),C(20,7,10)};rect(p.x-cam,p.y-cy,p.w,5,tops[l/10]);for(int j=0;j<p.w;j+=16)rect(p.x-cam+j,p.y-cy+8,2,5,C(22,16,11));}
 for(int i=0;i<12;i++){int base=s->e[i],ex=base,ey=136;if(base<0)continue;int left=base-22,right=base+22;for(int j=0;j<s->n;j++){Platform p=s->p[j];if(base>=p.x+12&&base<=p.x+p.w-12){left=p.x+12;right=p.x+p.w-12;ey=p.y-24;break;}}if(right>left){int span=right-left;int phase=(clock*(1+l/30)+i*31)%(2*span);ex=left+(phase<span?phase:2*span-phase);}if(!got[i]){item(0,base-cam,ey-15-cy);if(abs(x+16-base)<16&&abs(y+24-(ey-9))<30){got[i]=1;EFFECT(waffle);if(++tokens%100==0)lives++;}}if(dead[i])continue;for(int j=0;j<24;j++)for(int q=0;q<24;q++){u16 c=enemies[(i+l)%4][j*24+q];if(c)rect(ex-cam-12+q,ey-cy+j,1,1,c);}if(shot&&abs(px-ex)<12&&abs(py-ey)<18){dead[i]=1;shot=0;}else if(abs(x+16-ex)<15&&y+48>ey&&y<ey+24){if(vy>0&&old<=ey+8){dead[i]=1;vy=-8;}else {if(checkpoint&&lives>1){lives--;save();x=checkpoint;y=0;vy=0;continue;}return 0;}}}
 for(int i=0;i<3;i++){Platform p=s->p[(i+1)*s->n/4];int cx=p.x+p.w/2, yy=p.y-55;if(!(cookies&(1<<i))){item(1,cx-cam,yy-cy);if(abs(x+16-cx)<18&&abs(y+24-yy)<25){cookies|=1<<i;EFFECT(cookie);}}}for(int i=0;i<s->n;i++){Platform p=s->p[i];if(i==s->n/2){item(3,p.x+18-cam,p.y-20-cy);if(x>=p.x+18&&x<p.x+65&&grounded)checkpoint=p.x+18;}}pic(3,x-cam,y-cy,2);if(shot)rect(px-cam,py-cy,9,4,C(31,25,3));item(4,s->end-cam,128-cy);if(x>=s->end)return 1;if(0)iprintf("\x1b[2JWorld %d-%d\n%s\n\nLives: %d  Tokens: %d\nProgress: %d%%\n\nA Jump  B Attack\nSTART Map",l/10+1,l%10+1,worlds[l/10],lives,tokens,x*100/s->end);clock++;hud(l,x,s->end);frame();}}
int main(void){videoSetModeSub(MODE_5_2D);vramSetBankC(VRAM_C_SUB_BG);subscreen=bgGetGfxPtr(bgInitSub(2,BgType_Bmp16,BgSize_B16_256x256,0,0));videoSetMode(MODE_5_2D);vramSetBankA(VRAM_A_MAIN_BG);int b=bgInit(2,BgType_Bmp16,BgSize_B16_256x256,0,0);screen=bgGetGfxPtr(b);load();soundEnable();voiceReady=nitroFSInit(NULL);bg(1,0);pic(3,96,48,1);lower();center(45,"BATESSA v7",C(31,31,31));center(80,hasSave?"A: Continue":"A: Start Game",C(31,31,31));if(hasSave)center(105,"X: New Game",C(31,31,31));if(!storage)center(145,"SD save unavailable",C(31,8,8));upper();int fresh=!hasSave;while(1){frame();int d=keysDown();if(d&KEY_A)break;if(hasSave&&(d&KEY_X)){lower();center(65,"Erase saved progress?",C(31,31,31));center(100,"A: Yes   B: Cancel",C(31,31,31));upper();while(1){frame();int k=keysDown();if(k&KEY_A){fresh=1;break;}if(k&KEY_B)break;}if(fresh)break;lower();center(45,"BATESSA v7",C(31,31,31));center(80,"A: Continue",C(31,31,31));center(105,"X: New Game",C(31,31,31));upper();}}if(fresh){newGame();intro();}while(1){int w=level/10;u16 colors[]={C(15,25,10),C(12,13,15),C(24,15,6),C(11,16,15),C(26,29,31),C(9,13,9),C(17,17,18),C(12,8,13)};memcpy(buf,maps[w],sizeof buf);int mx[10]={25,75,125,175,225,225,175,125,75,25};int my[10]={55,55,55,55,55,137,137,137,137,137};for(int i=0;i<9;i++){int x=mx[i]<mx[i+1]?mx[i]:mx[i+1];int y=my[i]<my[i+1]?my[i]:my[i+1];rect(x-4,y-4,abs(mx[i+1]-mx[i])+9,abs(my[i+1]-my[i])+9,C(25,21,13));}for(int i=0;i<10;i++){char n[4];rect(mx[i]-10,my[i]-10,21,21,C(31,31,31));rect(mx[i]-8,my[i]-8,17,17,w*10+i<=unlocked?C(8,21,27):C(13,13,13));sprintf(n,"%d",i+1);text(mx[i]-(i==9?7:3),my[i]-6,n,C(31,31,31));}pic(3,mx[level%10]-16,my[level%10]-48,2);lower();center(20,worlds[w],C(31,31,31));char t[64];sprintf(t,"World %d-%d",w+1,level%10+1);center(65,t,C(31,31,31));sprintf(t,"Lives %d  Waffles %d",lives,tokens);center(100,t,C(31,31,31));center(125,saveStatus==1?"Game Saved!":saveStatus<0?"Save failed - check SD":"Not saved yet",saveStatus<0?C(31,8,8):C(12,31,12));center(145,"LEFT / RIGHT Select",C(31,31,31));center(165,"A Enter",C(31,31,31));upper();frame();int d=keysDown();if((d&KEY_RIGHT)&&level<unlocked)level++;if((d&KEY_LEFT)&&level>0)level--;if(!(d&KEY_A))continue;int r=level==79?1:play(level);while(r==2){save();r=play(level);}if(r==0||r==3){if(r==0)lives--;if(lives<=0){talk(3,"Game Over","Let's try again!",0);lives=10;}save();}else if(r==-1){save();}else if(r==1){if(level!=79)complete();if(level<79){cookieHistory[level]|=cookies;int completed=level;if(level==unlocked)unlocked++;level++;save();skit(completed);}else{finalbattle();complete();ending();finished=1;save();level=0;}}}}
