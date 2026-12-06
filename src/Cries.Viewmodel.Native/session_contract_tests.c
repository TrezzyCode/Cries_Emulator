#include "session_contract.h"
#include <stdio.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"session contract failed at %d\n",__LINE__);return 1;}count++;}while(0)
int main(void){unsigned count=0;uint64_t now=10000;
 CHECK(CvSessionHeaderValid(0x43544635,3,0,now,1));
 CHECK(CvSessionHeaderValid(0x43544635,3,0,now+900001,1));
 CHECK(!CvSessionHeaderValid(0x43544635,2,0,now,1));
 CHECK(!CvSessionHeaderValid(0x43544635,3,now+900000,now,1));
 CHECK(!CvSessionHeaderValid(0x43544634,3,0,now,1));
 CHECK(CvSessionHeaderValid(0x43544635,2,now+900000,now,0));
 CHECK(!CvSessionHeaderValid(0x43544635,2,now+900001,now,0));
 CHECK(!CvSessionHeaderValid(0x43544635,2,now,now,0));
 CHECK(!CvSessionHeaderValid(0x43544635,3,0,now,0));
 CHECK(CvSessionLeaseValid(1,now+2000,1,now));
 CHECK(CvSessionLeaseValid(0,now+2000,1,now));
 CHECK(!CvSessionLeaseValid(2,now+2000,1,now));
 CHECK(!CvSessionLeaseValid(3,now+2000,1,now));
 CHECK(!CvSessionLeaseValid(5,now+2000,1,now));
 CHECK(!CvSessionLeaseValid(1,now,1,now));
 CHECK(!CvSessionLeaseValid(1,now+2501,1,now));
 CHECK(!CvSessionLeaseValid(1,now+2000,0,now));
 CHECK(!CvSessionLeaseValid(1,UINT64_MAX,1,now));
 printf("{\"passed\":%u,\"scope\":\"Release/preview protocol isolation, lifetime and renewable lease\"}\n",count);return 0;
}
