#include "ros2_ads_communication/ads_interface.h"
#include <iostream>

int main(){
    std::cout << "hello\n";

    AmsNetId ams_id{5, 122, 0, 111, 1, 1};

    ADS_NODE ads(
        ams_id,
        "192.168.10.102"
    );

    ads.init();
    int data = ads.read_variables<int>("MAIN.nTestState");
    std::cout << data << "\n";

    return 0;
}