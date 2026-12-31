#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../include/auth_logic.h"
int main(){
  assert(!authPasswordValid(7)); assert(authPasswordValid(8)); assert(authPasswordValid(128)); assert(!authPasswordValid(129));
  const uint8_t a[]={1,2,3},b[]={1,2,3},c[]={1,2,4};
  assert(authConstantEqual(a,b,3)); assert(!authConstantEqual(a,c,3));
  assert(authConstantEqualText("abc","abc")); assert(!authConstantEqualText("abc","abcd"));
  assert(authLockoutMs(4)==0); assert(authLockoutMs(5)==30000); assert(authLockoutMs(6)==60000);
  assert(authLockoutMs(20)==900000);
  assert(authLocked(1000,2000)); assert(!authLocked(2000,2000));
  assert(authSessionValid(1000,2000)); assert(!authSessionValid(2000,1000));
  auto d1=authBootDecision(0,false); assert(d1.nextCounter==1&&!d1.resetPassword);
  auto d2=authBootDecision(1,false); assert(d2.nextCounter==2&&!d2.resetPassword);
  auto d3=authBootDecision(2,false); assert(d3.nextCounter==3&&d3.resetPassword);
  auto di=authBootDecision(2,true); assert(di.nextCounter==0&&!di.resetPassword);
  assert(!authBootStable(19999)); assert(authBootStable(20000));
  puts("auth_logic_test OK");
  return 0;
}
