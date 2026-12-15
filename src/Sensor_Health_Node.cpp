#include "Sensor-Health-Node/Sensor_Health_Node.hpp"

using std::placeholders::_1;
using namespace std::chrono_literals;

/*Logica generale: il nodo watchdog si iscriva ai topic presenti nei file che hanno la sezione sensor_health, nell'iscrizione viene specificato che se viene ricevuto un messaggio, questo causa il reset del timer relativo a quel topic => chiamato da ros on_msg => nessun errore generato. Altrimenti se nessun messaggio arriva nel lasso di tempo definito dal timeout nel file yaml allora ros chiama watchdog*/

class Sensor_Health_Node : public rclcpp::Node{
public:
  Sensor_Health_Node() : Node("Sensor_Health_Node") {
    RCLCPP_INFO(this->get_logger(), "WatchDog avviato pronto a controllare");

    //Lettura di tutti i file yaml
    configs = read_config.read_all_yaml_files(CONFIG_DIR);
   
    //Per ogni topic definito nello YAML vengono creati subscription e timer di watchdog (=> ogni topic ha il proprio timer).
    set_topics();
  }

private:

  // Restituisce il tipo di messaggio ROS 2 associato al modello di LiDAR (0: OUSTER, 1: VELODYNE, 2: HESAI, 3: LIVOX)
  //IL TIPO DI MESSAGGIO VIENE GIÀ SCRITTO NELLO YAML, QUINDI NON E' NECESSARIO
  /*std::string lidar_msg_type_from_sensor_type(int sensor_type) {
    switch (sensor_type) {
      case 0: // OUSTER
      case 1: // VELODYNE
      case 2: // HESAI
      case 3: // LIVOX
        return "sensor_msgs/msg/PointCloud2";
      default:
        return "";
    }
  }*/

  //Callback della subscription, arriva un messaggio => il topic pubblica ed è ok, viene passato come param da quale toFpic arriva
  void on_msg(const std::string name) {
    auto & s = topics.at(name);		//Riferimento al topic nella mappa che ha ricevuto il messaggio, non è una copia
    RCLCPP_INFO(this->get_logger(), "Ricevuto messaggio da %s", s.name.c_str());
    
    //Il timer del topic viene resettato e il conto alla rovescia riparte da zero
    s.timer->reset();
	
    //Gestito il caso in cui il topic torni a ricevere messaggi dopo un errore 
    if (s.warned) {
      RCLCPP_INFO(this->get_logger(), "Topic %s di nuovo attivo", s.name.c_str());
      s.warned = false;
    }
  }


  // Legge i topic dalla sezione "sensor_health" dei file YAML e, per ognuno,
  // crea il timer di watchdog e la subscription.
  void set_topics() {
    
    //Scorro tutti i file yaml
    for (const auto & cfg : configs) {
      const auto & root = cfg.node;
      
      //Considero solo i yaml che hanno le sezioni sensor_health e topics
      if (!root["sensor_health"] || !root["sensor_health"]["topics"]) {
        continue;
      }

      //Scorro tutti i topics, t è il generico topic
      for (const auto & t : root["sensor_health"]["topics"]) {
      
      	//Estraggo i campi dai topics
        const std::string name = t["name"].as<std::string>();
        const std::string type = t["type"].as<std::string>();
        const double timeout = t["timeout"].as<double>();
	
	//Creazione + inizializzazione di un topic status
        TopicStatus s;
        s.name = name;
        s.timeout_s = timeout;
        s.warned = false;

        //Creato period ovvero timeout convertito nel formato accettato da ros
        const auto period = std::chrono::duration_cast<std::chrono::nanoseconds>(
          std::chrono::duration<double>(timeout));
          
        //Creato timer, se nessun messaggio lo resetta entro period, allora scatta => chiamata alla callback con il nome del topic e le sue info
        s.timer = this->create_wall_timer(
          period,
          [this, name]() { this->watchdog_timer(name); });
	
	// Salvo il topicstatus nella mappa e ha come chiave il nome del topic, così on_msg e watchdog_timer possono recuperarlo con topics.at(name)
        topics[name] = s;

        //Creata subscription che riceve qualunque tipo, di cui vengono indicati topic da ascoltare (name), tipo che serve a ros per collegarsi a publisher e QoS best effort, compatibile con i publisher dei sensori e delle bag. Poi messa la callback ad ogni recezione di messaggio, così ros chiama on_msg che lo resetta
        auto sub = this->create_generic_subscription(
          name, type, rclcpp::SensorDataQoS(),
          [this, name](std::shared_ptr<rclcpp::SerializedMessage>) {
            this->on_msg(name);
          });
          
        //Sub salvata nella lista subscribers
        subscribers.push_back(sub);
	
	
	//Stampa del topic aggiunto
        RCLCPP_INFO(this->get_logger(), "Monitoro %s [%s], timeout %.3f s",
                    name.c_str(), type.c_str(), timeout);
      }
    }
  }
  
  
  
  //Callback del timer di watchdog di un topic, viene chiamata da ROS quando il timer del topic scade => quando per timeout secondi nessun messaggio è arrivato a resettarlo => il topic si è fermato.
  //Il param name viene definito nella chiamata che avviene in load_topcs, così si sa quale topic controllare
 
  void watchdog_timer(const std::string name) {
  
    //Riferimento al topic nella mappa il cui timer è scaduto
    auto & s = topics.at(name); 
    
    
    //Se watchdog scatta ma l'avviso è già stato dato
    if (s.warned) {
      return;
    }
    
    //Stampa dell'avviso la prima volta che il topic si ferma
    RCLCPP_WARN(this->get_logger(), "Nessun messaggio ricevuto su %s da più di %.3f s",
                s.name.c_str(), s.timeout_s);
                
    //Registro che l'avviso è stato dato cosi non ripetuto
    s.warned = true;
  }

  //oggetti per la lettura dei file YAML
  Read_Config read_config;
  std::list<ConfigFile> configs;

  //lista di subscribers per i topic monitorati
  std::list<rclcpp::SubscriptionBase::SharedPtr> subscribers;
  
  //stato di ciascun topic, chiave = nome del topic
  std::unordered_map<std::string, TopicStatus> topics; 

};

int main(int argc, char * argv[]) {
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<Sensor_Health_Node>());
  rclcpp::shutdown();
  return 0;
}
