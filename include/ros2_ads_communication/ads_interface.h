#ifndef _ADS_NODE
#define _ADS_NODE

#include <cstring>
#include "../lib/ADS/AdsLib/standalone/AdsDef.h"
#include "../lib/ADS/AdsLib/AdsLib.h"
#include "../lib/ADS/AdsLib/AdsVariable.h"
#include "../lib/ADS/AdsLib/AdsNotificationOOI.h"
#include <iostream>
#include <chrono>
#include <pthread.h>
#include <vector>
#include <mutex>

inline uint64_t get_current_time_nanoseconds() {
    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    auto nanoseconds = std::chrono::duration_cast<std::chrono::nanoseconds>(duration);
    return static_cast<uint64_t>(nanoseconds.count());
}

template <typename T>
inline T convert_notif_data_to_intent_data(const AmsAddr* pAddr, const AdsNotificationHeader* pNotification, uint32_t hUser){
    T data{};
    std::memcpy(&data, pNotification + 1, std::min<size_t>(sizeof(data), pNotification->cbSampleSize));
    return data;  
}


struct NotifVariableBase;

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

        bool  init();
        bool  is_init();
        void  close();
        bool  read_state();
        void  regis_all_notification();
        void  start_auto_regis();
        static void* loop_check_presence(void* context);

        template <typename T>
        bool write_variables(char* var, T val);

        template <typename T>
        T read_variables(char* var);

        template <typename T>
        void add_variables_notification(char* var, PAdsNotificationFuncExConst _cb);
        std::vector<NotifVariableBase*> notif_vars;
    
    private:
        AdsDevice* route                           = nullptr;
        pthread_t  auto_regis_notification_thread;
        std::mutex auto_regis_mtx;

        std::vector<AdsNotification> notif_handlers;
        bool is_thread_started = false;
        bool is_thread_stop    = true;
};

struct NotifVariableBase {
    char* name;
    PAdsNotificationFuncExConst cb;
    virtual void registerNotification(ADS_NODE* node) = 0;
    bool is_init = false;
};

template <typename T>
struct NotifVariableImpl : public NotifVariableBase {
    NotifVariableImpl(char* _name, PAdsNotificationFuncExConst _cb){
        this->name = _name;
        this->cb   = _cb;
    }

    void registerNotification(ADS_NODE* node) override {
        node->add_variables_notification<T>(name, cb);
        if(!(this->is_init)){
            node->notif_vars.push_back(this);
            this->is_init = true;
        }
    }
};

bool ADS_NODE::init(){
    try{
        this->notif_handlers.clear();
        this->route = new AdsDevice{this->remote_ip, this->ams_id, this->ams_port};
    }
    catch (const AdsException& e){
        std::cerr << e.what() << "\n";
    }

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

    std::cout << "close request\n";

    this->is_thread_stop = true;
    std::cout << "thread start : " << is_thread_started << '\n';
    if(this->is_thread_started){
        pthread_join(this->auto_regis_notification_thread, NULL);
        this->is_thread_started = false;
        std::cout << "stop thread\n";
    }

    this->notif_handlers.clear();
    delete this->route;
}

bool ADS_NODE::read_state(){
    try{
        auto state = this->route->GetState();
        if((uint16_t)state.ads == 5) return true;
    }
    catch (const AdsException& e){
        std::cerr << e.what() << "\n";
        return false;
    }
    return false;
}

void ADS_NODE::regis_all_notification(){
    for (auto& v : notif_vars) {
        std::cout << "register variable : " << v->name << "\n";
        v->registerNotification(this);
    } 
}

void ADS_NODE::start_auto_regis(){
    this->notif_handlers.clear();

    this->is_thread_stop = false;
    int ret = pthread_create(&this->auto_regis_notification_thread, NULL, &ADS_NODE::loop_check_presence, this);

    if(ret != 0){
        this->is_thread_started = false;
        this->is_thread_stop = true;
    }
    else{
        this->is_thread_started = true;
    }
}

void* ADS_NODE::loop_check_presence(void* context){
    if( ((ADS_NODE*)context)->auto_regis_mtx.try_lock() ){

        std::cout << "check presence start\n";
        while(!(((ADS_NODE*)context)->is_thread_stop)){
            if(((ADS_NODE*)context)->read_state()){
                ((ADS_NODE*)context)->regis_all_notification();
                break;
            }
            usleep(100000);
        }
        std::cout << "check presence end\n";

        ((ADS_NODE*)context)->auto_regis_mtx.unlock();
        ((ADS_NODE*)context)->is_thread_started = false;
    }
    return nullptr;
}

template <typename T>
T ADS_NODE::read_variables(char* var){
    if (!this->is_init()){
        return (T)NULL;
    }

    try{
        AdsVariable<T> ads_var{ *this->route, var };
        return (T)ads_var;
    }
    catch(const AdsException& e){
        std::cerr << e.what() << "\n";
        this->start_auto_regis();
    }
    
    return (T)NULL;
}

template <typename T>
bool ADS_NODE::write_variables(char* var, T val){
    if (!this->is_init()){
        return false;
    }

    try{
        AdsVariable<T> ads_var{ *this->route, var };
        ads_var = val;
    }
    catch(const AdsException& e){
        std::cerr << e.what() << "\n";
        this->start_auto_regis();
    }    

    return true;
}

template <typename T>
void ADS_NODE::add_variables_notification(char* var, PAdsNotificationFuncExConst _cb){
    std::cout << "add variable notification : " << var << "\n";
    try{
        const AdsNotificationAttrib attrib = {sizeof(T), ADSTRANS_SERVERONCHA, 0, { 100 }};
        this->notif_handlers.push_back( AdsNotification{*this->route, var, attrib, _cb, 0x00 } );
    }
    catch(const AdsException& e){
        std::cerr << e.what() << "\n";
    }
}

#endif