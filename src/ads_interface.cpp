#include "ros2_ads_communication/ads_interface.h"

bool ADS_NODE::init(){
    this->route = new AdsDevice{this->remote_ip, this->ams_id, this->ams_port};
    return true;
}

bool ADS_NODE::is_init(){
    if(this->route == nullptr){
        return false;
    }
    return true;
}


void ADS_NODE::close(){
    if(!this->is_init()){
        return;
    }

    delete this->route;

}

template <typename T>
bool ADS_NODE::write_variables(char* var, T val){
    if (!this->is_init()){
        return false;
    }

    AdsVariable<T> ads_var{ this->route, var };
    ads_var = val;
    return true;
}
