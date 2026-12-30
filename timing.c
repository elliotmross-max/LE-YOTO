#include "voice.c"
#include <time.h>
static long long ns(clockid_t id){
 struct timespec t;clock_gettime(id,&t);return t.tv_sec*1000000000LL+t.tv_nsec;
}
static int cmp(const void*a,const void*b){long long x=*(const long long*)a,y=*(const long long*)b;return (x>y)-(x<y);}
static double ticks;
static double beat_now(void){return ticks;}
#include <sys/resource.h>
int main(){setpriority(PRIO_PROCESS,0,10);
 host_api_v1_t h={.get_beat_position=beat_now};move_plugin_init_v2(&h);
 enum {N=1024};long long cpu[N],wall[N];
 puts("case,mean_cpu_us,p99_cpu_us,max_cpu_us,max_wall_us,wall_over_2370,peak");
 for(int test=0;test<6;test++){
  Engine*e=create(NULL,NULL);Voice*s=&e->main;int16_t buf[256];int peak=0,miss=0;double total=0;
  if(test)set(e,"voices",test==1?"PARA":"POLY");
  if(test>=3){
   for(int i=0;i<8;i++)s->p[SLOT_A+i]=4;
   s->p[TANK]=8;s->p[TAPE]=6;s->p[SCANNER]=3;s->p[ROTARY]=7;
   s->p[TRIODE]=6;s->p[POWER]=6;s->p[CABINET]=2;s->p[IRON]=4;
   s->p[POLES]=5;s->p[CELL]=6;s->p[OTA]=5;s->p[HEAT]=3;
  }
  if(test==4){set(e,"arp","On");set(e,"clock","Weave");set(e,"meter","3/8");set(e,"pulse_a","16");set(e,"pulse_b","15");}
  for(int j=0;j<8;j++)midi(e,(uint8_t[]){144,48+3*j,100},3,0);
  for(int i=0;i<N;i++){
   ticks=i*128/22050.;
   long long a=ns(CLOCK_MONOTONIC),b=ns(CLOCK_THREAD_CPUTIME_ID);
   if(test==5)s->p[SLOT_A+(i%8)]=(i%100)*.1f;
   render(e,buf,128);cpu[i]=ns(CLOCK_THREAD_CPUTIME_ID)-b;wall[i]=ns(CLOCK_MONOTONIC)-a;
   total+=cpu[i];miss+=wall[i]>2370000;
   for(int j=0;j<256;j++)if(abs(buf[j])>peak)peak=abs(buf[j]);
  }
  qsort(cpu,N,sizeof *cpu,cmp);qsort(wall,N,sizeof *wall,cmp);
  printf("%s,%.2f,%.2f,%.2f,%.2f,%d,%d\n",(const char*[]){"Mono","Para8","Poly8","Full8","Weave","Sweep8"}[test],total/N/1000,cpu[1013]/1000.,cpu[N-1]/1000.,wall[N-1]/1000.,miss,peak);fflush(stdout);free(e);
 }
}
