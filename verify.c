#include "voice.c"
#include <assert.h>
int main(){
 char buf[1024],again[1024];int16_t block[256];
 Voice*s=create(0,0);
 for(int i=0;i<806;i++){
  s->active=0;preset(s,i);
  int n=get(s,"state",buf,sizeof buf);assert(n>0&&n<512);
  preset(s,0);set(s,"state",buf);assert(s->preset==i);
  assert(get(s,"state",again,sizeof again)==n&&!strcmp(buf,again));
  midi(s,(uint8_t[]){144,60,100},3,0);
  int peak=0;
  for(int j=0;j<350;j++){
   render(s,block,128);
   for(int k=0;k<256;k++)if(abs(block[k])>peak)peak=abs(block[k]);
   assert(isfinite(s->low)&&peak<32767);
  }
  printf("%d,%d\n",i,peak);
 }
 s->active=0;preset(s,1);
 for(int i=0;i<8;i++){
  float p[COUNT],g[8],w[256];
  s->p[SLOT_A+i]=10;field(s,p,g,w);
  int id=s->slots[i];
  assert(s->pins[120]?p[SINE]==patches[id].v[2]:p[SINE]==s->p[SINE]);
  assert(p[TUNE1]==s->p[TUNE1]&&p[TUNE2]==s->p[TUNE2]&&p[TUNE3]==s->p[TUNE3]&&p[FM]==s->p[FM]);
  for(int j=0;j<256;j++){
   int col=j&15,row=j>>4;
   if(col>=8&&col<=10)assert(w[j]==(row==7?weight[s->pins[j]]:0));
   else if(row<2||row>5)assert(w[j]==weight[patches[id].pins[j]]);
  }
  s->p[SLOT_A+i]=0;
 }
 midi(s,(uint8_t[]){144,60,100},3,0);
 render(s,block,128);
 float old=s->smooth[CUTOFF];preset(s,2);render(s,block,128);
 assert(s->gate&&fabsf(s->smooth[CUTOFF]-old)<fabsf(s->p[CUTOFF]-old));
 FILE*f=fopen("field.pcm","wb");
 for(int j=0;j<2100;j++){
  if(j%260==0){for(int k=0;k<8;k++)s->p[SLOT_A+k]=0;s->p[SLOT_A+(j/260)%8]=10;}
  render(s,block,128);assert(isfinite(s->low));fwrite(block,2,256,f);
 }
 fclose(f);free(s);
}
