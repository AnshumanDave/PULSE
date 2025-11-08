/**********************************************************************
It tests the basic functionality of  threads priority scheme.
***********************************************************************/
#include <stdio.h>
#include "../ThreadLibrary/threads.h"
void funcC(void *i)
{
     printf("fie ");
}


void funcB(void *i)
{
int tid;
printf("foo ");
tid = t_fork(funcC,NULL,"C",20);
printf("far ");
t_join(tid);
printf("fum ");

}

void funcA(void *i)
{
int tid;
printf("fee ");
tid = t_fork(funcB,NULL,"B", 10); // The new thread A is being
                                 //created at a priority level 10
                                 //and it would run funcA. FuncA
                                 //takes no arguments

printf("foe ");
t_join(tid);
printf("fun\n");
}


int main()
{

t_start(funcA,NULL,"A",0);

}

