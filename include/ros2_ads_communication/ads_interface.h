#ifndef _ADS_NODE
#define _ADS_NODE

#include <cstring>
#include "../lib/ADS/AdsLib/standalone/AdsDef.h"
#include "../lib/ADS/AdsLib/AdsLib.h"
#include "../lib/ADS/AdsLib/AdsVariable.h"
#include "ads_callback.h"
#include <iostream>

class ADS_NODE{
    public:
        ADS_NODE(AmsNetId _ams_id, char* _remote_ip, uint16_t _ams_port = AMSPORT_R0_PLC_TC3)
                :ams_id(_ams_id),
                 remote_ip(_remote_ip),
                 ams_port(_ams_port)
        {};

        AmsNetId  ams_id;
        int       ams_port;
        char*     remote_ip;

        bool init();
        bool is_init();
        void close();
        
        template <typename T>
        bool write_variables(char* var, T val);

        template <typename T>
        T read_variables(char* var);

        void start_auto_reconnect_handler();
        void stop_auto_reconnect_handler();


        template <typename T>
        void add_variables_notification(
            char* var,
            callback cb
        );
    
    private:
        AdsDevice*    route  = nullptr;

};

template <typename T>
T ADS_NODE::read_variables(char* var){
    // if (!this->is_init()){
    //     return;
    // }
    AdsVariable<T> ads_var{ *this->route, var };
    return (T)ads_var;
}

#endif