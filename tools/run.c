// run ROM: run rom.sfc script.txt outprefix
// script lines: "F frames buttons" hold buttons for N frames; "S name" screenshot
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include "libretro.h"
static int W,H,P;static const void*FB;static unsigned fmt=RETRO_PIXEL_FORMAT_0RGB1555;static unsigned btn;static char sp[4096];
static bool env(unsigned c,void*d){if(c==RETRO_ENVIRONMENT_SET_PIXEL_FORMAT){fmt=*(unsigned*)d;return true;}if(c==RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY||c==RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY){*(const char**)d=".";return true;}if(c==RETRO_ENVIRONMENT_GET_CAN_DUPE){*(bool*)d=true;return true;}return false;}
static void vid(const void*d,unsigned w,unsigned h,size_t p){if(d){FB=d;W=w;H=h;P=p;}}
static void aud(int16_t l,int16_t r){}static size_t audb(const int16_t*d,size_t f){return f;}static void poll(void){}
static int16_t inp(unsigned port,unsigned dev,unsigned idx,unsigned id){if(port)return 0;if(id==RETRO_DEVICE_ID_JOYPAD_MASK)return btn;return (btn>>id)&1;}
static void shot(const char*n){FILE*f=fopen(n,"wb");fprintf(f,"P6 %d %d 255\n",W,H);for(int y=0;y<H;y++)for(int x=0;x<W;x++){unsigned r,g,b;if(fmt==RETRO_PIXEL_FORMAT_XRGB8888){unsigned v=((unsigned*)((char*)FB+y*P))[x];r=v>>16&255;g=v>>8&255;b=v&255;}else if(fmt==RETRO_PIXEL_FORMAT_RGB565){unsigned v=((unsigned short*)((char*)FB+y*P))[x];r=(v>>11)<<3;g=(v>>5&63)<<2;b=(v&31)<<3;}else{unsigned v=((unsigned short*)((char*)FB+y*P))[x];r=(v>>10&31)<<3;g=(v>>5&31)<<3;b=(v&31)<<3;}fputc(r,f);fputc(g,f);fputc(b,f);}fclose(f);}
int main(int c,char**v){void*h=dlopen("./snes9x_libretro.so",RTLD_NOW);
#define L(n) typeof(&n) p_##n=dlsym(h,#n)
 L(retro_set_environment);L(retro_set_video_refresh);L(retro_set_audio_sample);L(retro_set_audio_sample_batch);L(retro_set_input_poll);L(retro_set_input_state);L(retro_init);L(retro_load_game);L(retro_run);L(retro_get_memory_data);
 p_retro_set_environment(env);p_retro_init();p_retro_set_video_refresh(vid);p_retro_set_audio_sample(aud);p_retro_set_audio_sample_batch(audb);p_retro_set_input_poll(poll);p_retro_set_input_state(inp);
 FILE*f=fopen(v[1],"rb");fseek(f,0,2);long n=ftell(f);rewind(f);void*b=malloc(n);fread(b,1,n,f);fclose(f);struct retro_game_info gi={v[1],b,n,0};if(!p_retro_load_game(&gi)){puts("load fail");return 1;}
 FILE*s=fopen(v[2],"r");char ln[256];while(fgets(ln,256,s)){char k[64];int a=0;char nm[200];if(ln[0]=='F'){unsigned m=0;char*q=ln+1;a=strtol(q,&q,10);while(*q){switch(*q){case 'A':m|=1<<8;break;case 'B':m|=1<<0;break;case 'X':m|=1<<9;break;case 'Y':m|=1<<1;break;case 'U':m|=1<<4;break;case 'D':m|=1<<5;break;case 'L':m|=1<<6;break;case 'R':m|=1<<7;break;case 's':m|=1<<3;break;case 'e':m|=1<<2;break;}q++;}btn=m;for(int i=0;i<a;i++)p_retro_run();}
  else if(ln[0]=='P'){int n,k,c;sscanf(ln+1,"%d %d",&n,&k);unsigned char*m=p_retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);FILE*vf=fopen("vars.txt","r");char nm2[64];unsigned ad[64];int nv=0;while(nv<64&&fscanf(vf,"%x %s",&ad[nv],nm2)==2)nv++;fclose(vf);
   for(c=0;c<n;c++){p_retro_run();if(c%k==0){printf("%d",c);for(int q=0;q<nv;q++){unsigned a=ad[q]&0xffff;printf(" %d",(short)(m[a]|m[a+1]<<8));}printf("\n");}}}
  else if(ln[0]=='S'){sscanf(ln+1,"%s",nm);char o[300];snprintf(o,300,"%s%s.ppm",v[3],nm);shot(o);}}
 return 0;}
