#include "../include/wifi_logic.h"
#include <cassert>
#include <iostream>
int main(){
 auto out=dedupeSortWifi({{"Casa",-80,1,true},{"Casa",-50,6,true},{"Altra <&\"",-60,11,false},{"",-40,1,true}});
 assert(out.size()==2); assert(out[0].ssid=="Casa"&&out[0].rssi==-50&&out[0].channel==6);
 assert(htmlEscapeWifi("A<&\"'")=="A&lt;&amp;&quot;&#39;");
 assert(jsonEscapeWifi("A\"\\\n")=="A\\\"\\\\\\n");
 std::vector<KnownNetworkLogic> nets={{"Vecchia","x"}};
 addOrUpdateKnownLogic(nets,"Nuova","y"); assert(nets[0].ssid=="Nuova"&&nets.size()==2);
 addOrUpdateKnownLogic(nets,"Vecchia","z"); assert(nets[0].ssid=="Vecchia"&&nets[0].password=="z"&&nets.size()==2);
 for(int i=0;i<6;i++) addOrUpdateKnownLogic(nets,"Rete"+std::to_string(i),"p");
 assert(nets.size()==5);
 WifiScanStateLogic scan{WIFI_SCAN_RUNNING_PHASE,1000,0};
 assert(wifiScanDecision(scan,-2,5000)==WIFI_SCAN_WAIT);
 assert(wifiScanDecision(scan,3,5000)==WIFI_SCAN_COMPLETE);
 assert(wifiScanDecision(scan,-1,5000)==WIFI_SCAN_RETRY);
 assert(wifiScanDecision(scan,-2,13001)==WIFI_SCAN_RETRY);
 scan.retries=1;
 assert(wifiScanDecision(scan,-1,5000)==WIFI_SCAN_FAIL);
 assert(wifiScanDecision(scan,-2,13001)==WIFI_SCAN_FAIL);
 assert(wifiScanCacheFresh(1000,181000));
 assert(!wifiScanCacheFresh(1000,181001));
 assert(!wifiScanCacheFresh(0,1000));
 std::cout<<"ALL WIFI LOGIC TESTS PASSED\n";
}
