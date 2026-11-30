#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fat.h>
#include "assets.h"
#define C(r,g,b) (RGB15(r,g,b)|BIT(15))
static u16 buf[256*192],*v=buf,*screen;
static int lives=10,level=0,unlocked=0,tokens=0,storage=0;
static const char *worlds[]={"New MooVille","Midnight City","Whispering Woods","Forgotten Sewers","Moonlight Mountains","Haunted MooManor","Industrial District","Streudel's Fortress"};
void rect(int x,int y,int w,int h,u16 c){int a=x<0?0:x,b=x+w>256?256:x+w;for(int j=y<0?0:y;j<y+h&&j<192;j++)for(int i=a;i<b;i++)v[j*256+i]=c;}
void pic(int n,int x,int y,int s){for(int j=0;j<96;j+=s)for(int i=0;i<64;i+=s){u16 c=pics[n][j*64+i];if(c)rect(x+i/s,y+j/s,1,1,c);}}
void bg(int w,int scroll){for(int y=0;y<192;y++){int off=(scroll/4)&255;for(int x=0;x<256;x++)buf[y*256+x]=scenes[w][y*256+((x+off)&255)];}}
void frame(void){swiWaitForVBlank();dmaCopy(buf,screen,sizeof buf);scanKeys();}
void waitA(void){do{frame();}while(!(keysDown()&KEY_A));}
void talk(int who,const char *name,const char *line,int scene){bg(scene,0);rect(79,31,98,125,C(9,8,14));rect(82,34,92,119,C(25,23,27));if(who>=0)pic(who,96,48,1);iprintf("\x1b[2J\x1b[2;2H%s\n\n %s\n\n\n\n\n A: Continue",name,line);waitA();}
void save(void){if(!storage)return;FILE *f=fopen("fat:/BatESSA.sav","wb");if(f){int a[]={110,unlocked,lives,tokens};fwrite(a,sizeof(int),4,f);fclose(f);}}
void load(void){storage=fatInitDefault();if(!storage)return;FILE *f=fopen("fat:/BatESSA.sav","rb");int a[4];if(f){if(fread(a,sizeof(int),4,f)==4&&a[0]==110&&a[1]>=0&&a[1]<80){unlocked=level=a[1];lives=a[2]>0?a[2]:10;tokens=a[3]>=0?a[3]:0;}fclose(f);}}
void intro(void){talk(-1,"Narrator","It was a calm, peaceful day\nin New MooVille...",0);talk(1,"DaisyBelle","I'm bored.",0);talk(2,"Cookie","Moo Moo Moo Moo\n(let's play a game).",0);talk(1,"DaisyBelle","Nah, I would rather watch\npaint dry.",0);talk(0,"MooCow","I mean, DaisyBelle, you\ncould be a princess.",0);talk(1,"DaisyBelle","Absolutely.",0);for(int t=0;t<75;t++){bg(0,0);pic(4,96,48,1);for(int i=0;i<30;i++)rect((i*71+t*3)%256,(i*43+t*5)%192,3,3,C(31,25,31));frame();}talk(5,"Evil Doctor Streudel","MWAHAHA! I have captured\nyour sister!",7);talk(3,"MooCow","I'll rescue you little sister!",0);}
#include "levels.h"
#include "dialogue.h"
void skit(int l){talk(4,"DaisyBelle",jokes[l][0],7);talk(5,"Doctor Streudel",jokes[l][1],7);talk(4,"DaisyBelle",jokes[l][2],7);}
int play(int l){const Stage *s=&stages[l];int x=20,y=112,vy=0,grounded=1,face=1,shot=0,px=0,py=0,pdir=1,dead[12]={0},got[12]={0},hp=s->boss?3+l/20:0,clock=0;while(1){int k=keysHeld(),d=keysDown();if(d&KEY_START)return -1;if(k&KEY_RIGHT){x+=2;face=1;}if(k&KEY_LEFT){x-=2;face=-1;}if(x<0)x=0;if(x>s->end)x=s->end;if((d&KEY_A)&&grounded){vy=-12;grounded=0;}if((d&KEY_B)&&!shot){shot=35;px=x+16;py=y+24;pdir=face;}if(shot){px+=pdir*5;shot--;}
 int old=y+48;vy++;if(vy>9)vy=9;y+=vy;grounded=0;for(int i=0;i<s->n;i++){Platform p=s->p[i];if(vy>=0&&old<=p.y&&y+48>=p.y&&x+25>p.x&&x+7<p.x+p.w){y=p.y-48;vy=0;grounded=1;}}if(y>192)return 0;
 int cam=x-80;if(cam<0)cam=0;int cy=y<8?y-8:0;bg(l/10,cam);for(int i=0;i<s->n;i++){Platform p=s->p[i];rect(p.x-cam,p.y-cy,p.w,p.y==160?192:10,C(13,9,7));if(p.y<150)rect(p.x-cam,p.y-cy,p.w,9,C(15,10,8));rect(p.x-cam,p.y-cy,p.w,5,C(10,24,12));for(int j=0;j<p.w;j+=16)rect(p.x-cam+j,p.y-cy+8,2,5,C(22,16,11));}
 for(int i=0;i<12;i++){int ex=s->e[i],ey=132;if(ex<0)continue;if(!got[i]){rect(ex-cam,91-cy,7,9,C(31,25,2));if(abs(x+16-ex)<16&&abs(y+24-95)<30){got[i]=1;if(++tokens%100==0)lives++;}}if(dead[i])continue;rect(ex-cam,ey-cy,14,15,C(24,7,8));rect(ex-cam+3,ey-cy+3,3,3,C(31,31,31));if(shot&&abs(px-ex)<12&&abs(py-ey)<18){dead[i]=1;shot=0;}else if(abs(x+16-ex)<15&&y+48>ey&&y<ey+15){if(vy>0&&old<=ey+8){dead[i]=1;vy=-8;}else return 0;}}
 if(hp){int bx=s->end-100,by=104;pic(5,bx-cam,by-cy,2);rect(bx-cam,by-cy-7,hp*8,4,C(31,4,4));if(shot&&abs(px-bx-16)<24&&abs(py-by-24)<30){hp--;shot=0;}if(abs(x-bx)<24&&y+48>by&&y<by+48)return 0;}
 pic(3,x-cam,y-cy,2);if(shot)rect(px-cam,py-cy,9,4,C(31,25,3));rect(s->end-cam,80-cy,3,80,C(31,31,31));rect(s->end-cam+3,80-cy,20,14,C(25,8,24));if(x>=s->end&&!hp)return 1;if(clock++%15==0)iprintf("\x1b[2JWorld %d-%d\n%s\n\nLives: %d  Tokens: %d\nProgress: %d%%\n\nA Jump  B Attack\nSTART Map",l/10+1,l%10+1,worlds[l/10],lives,tokens,x*100/s->end);frame();}}
int main(void){consoleDemoInit();videoSetMode(MODE_5_2D);vramSetBankA(VRAM_A_MAIN_BG);int b=bgInit(2,BgType_Bmp16,BgSize_B16_256x256,0,0);screen=bgGetGfxPtr(b);load();bg(1,0);pic(3,96,48,1);iprintf("\x1b[2J\n BATESSA v1.1\n A: Continue\n Save: %s",storage?"SD available":"Unavailable");waitA();if(!unlocked)intro();while(1){bg(level/10,0);for(int i=0;i<10;i++){int xx=22+(i%5)*49,yy=65+(i/5)*75;rect(xx,yy,35,5,C(28,22,10));rect(xx,yy-5,12,12,i+level/10*10<=unlocked?C(31,25,4):C(12,12,12));if(i==level%10)pic(3,xx-8,yy-48,2);}iprintf("\x1b[2J%s\nWorld %d-%d\nLives %d Tokens %d\n\nLEFT/RIGHT Select\nA Enter",worlds[level/10],level/10+1,level%10+1,lives,tokens);frame();int d=keysDown();if((d&KEY_RIGHT)&&level<unlocked)level++;if((d&KEY_LEFT)&&level>0)level--;if(!(d&KEY_A))continue;int r=play(level);if(r==0){if(--lives<=0){talk(3,"Game Over","Let's try again!",0);lives=10;}save();}else if(r==1){if(level<79){skit(level);if(level==unlocked)unlocked++;level++;save();}else{talk(3,"MooCow","DaisyBelle! I'm here!",7);talk(5,"Streudel","PLEASE TAKE HER!",7);talk(4,"DaisyBelle","I haven't finished painting\nhis laboratory pink!",7);talk(5,"Streudel","PLEASE. TAKE. HER.",7);talk(6,"Handler","Welcome home, you two!",0);save();}}}}
