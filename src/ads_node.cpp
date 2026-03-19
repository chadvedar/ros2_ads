#include "ros2_ads_communication/ads_interface.h"
#include <iostream>
#include <unistd.h>

void ads_callback(char* name, const AmsAddr* pAddr, const AdsNotificationHeader* pNotification, uint32_t hUser){
    int data = convert_notif_data_to_intent_data<int>(pAddr, pNotification, hUser);
    std::cout << name << " : get value : " << data << "\n";
}
int main(){
    AmsNetId ams_id{5, 122, 0, 111, 1, 1};
    ADS_NODE ads( ams_id, "192.168.10.102");

    ads.init();
    ads.read_state();

    int data = ads.read_variables<int>("MAIN.nTestState");
    std::cout << data << "\n";

    NotifVariableImpl<int>  nTestStateVar = {
        "MAIN.nTestState", 
        [](const AmsAddr* pAddr, const AdsNotificationHeader* pNotification, uint32_t hUser){
            ads_callback("MAIN.nTestState", pAddr, pNotification, hUser);
        }
    };
    NotifVariableImpl<bool> bStartTestVar = {
        "MAIN.bStartTest", 
        [](const AmsAddr* pAddr, const AdsNotificationHeader* pNotification, uint32_t hUser){
            ads_callback("MAIN.bStartTest", pAddr, pNotification, hUser);
        }
    };
    NotifVariableImpl<bool> nTestCasesFailedVar = {
        "MAIN.nTestCasesFailed", 
        [](const AmsAddr* pAddr, const AdsNotificationHeader* pNotification, uint32_t hUser){
            ads_callback("MAIN.nTestCasesFailed", pAddr, pNotification, hUser);
        }
    };

    nTestStateVar.registerNotification(&ads);
    bStartTestVar.registerNotification(&ads);
    nTestCasesFailedVar.registerNotification(&ads);
    
    char key;
    int cnt = 0;
    while (key != 'q'){
        ads.write_variables<int>("MAIN.nTestState", cnt++);
        std::cin >> key;
    }

    ads.close();
}