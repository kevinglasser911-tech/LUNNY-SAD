#include "../Lunny_Sad_v15_Green/heap_monitor.h"
#include <cassert>
int main(){
 LunnyHeapMonitor m;
 m.sample(0,10864,8000);assert(m.level==0);
 m.sample(8000,16000,8000);assert(m.level==0);
 m.sample(9000,10864,8000);m.sample(38000,10864,8000);assert(m.level==0);
 m.sample(39000,10864,8000);assert(m.level==1);
 m.sample(40000,13500,6000);assert(m.level==1);
 m.sample(50000,15000,6000);m.sample(65000,15000,6000);assert(m.level==0);
 m.sample(66000,5900,5000);assert(m.level==2);
 m.sample(67000,15000,6000);m.sample(82000,15000,6000);assert(m.level==0);
 m.sample(83000,20000,2000);assert(m.level==2);
 LunnyHeapMonitor wrap;wrap.sample(0xfffffff0U,11000,5000);wrap.sample(29984U,11000,5000);assert(wrap.level==1);
}
