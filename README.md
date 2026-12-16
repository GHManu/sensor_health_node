# Sensor-Health-Node (EN)

A ROS 2 Humble C++ watchdog node (`Sensor_Health_Node`) that monitors sensor topics configured in YAML files. When messages stop arriving within a specified timeout, or start arriving again, it logs the event and publishes an alert on a per-topic alert topic.
Designed for a Formula Student autonomous electric vehicle (EV Driverless Car) team of UNIMORE university, MoRe Modena Racing(MMR) E-Driverless [@MMR-Electric-Driverless](https://github.com/MMR-Electric-Driverless).
Division Leaders involved: [@diego-graziati](https://github.com/diego-graziati)

---> **Documentation**: [Doc](https://docs.ros.org/en/humble/Tutorials.html)

# ROS (EN)

## ROS 2 Concepts Used

**ROS 2** (Robot Operating System) is not an operating system but a set of libraries and tools for building robot software. A system is split into **nodes**, independent units that each do one job. Nodes exchange typed **messages** over named **topics** using publish/subscribe: a publisher does not know who is listening, and several nodes can publish or subscribe to the same topic. Communication runs on a middleware called DDS.

A node only reacts to events through **callbacks**, which are run by an **executor**. `rclcpp::spin` uses a single-threaded executor, so this node's callbacks never run concurrently and the `topics` map needs no mutex.

| Method | Purpose |
| --- | --- |
| `rclcpp::init` / `rclcpp::shutdown` | Start and stop ROS 2. |
| `rclcpp::Node` | Base class of the node. |
| `rclcpp::spin` | Keeps the node alive and runs its callbacks. |
| `create_publisher<T>` / `publish` | Create per-topic alert publishers and send alert messages. |
| `create_generic_subscription` | Subscribe using a type name given at runtime; the message stays serialized. |
| `create_wall_timer` | Call a function periodically, based on real time (not simulated time). |
| `timer->reset()` | Restart the countdown. |
| `RCLCPP_INFO` / `RCLCPP_WARN` | Write log messages. |

### QoS (Quality of Service)

QoS settings define how messages are delivered.

* **Reliability**: `reliable` retransmits lost messages; `best effort` does not.
* **Durability**: `volatile` gives late subscribers nothing from the past; `transient local` lets the publisher keep recent messages for them.
* **History / depth**: `keep last N` holds at most N messages in the queue and drops the oldest.

Publisher and subscriber QoS must be compatible, otherwise no data flows: a `reliable` subscriber cannot receive from a `best effort` publisher. `SensorDataQoS()` is `best effort`, `volatile`, `keep last 5`, so it works with both kinds of publisher and favours fresh data. Each alert publisher uses depth `10` with the defaults (`reliable`, `volatile`).

## Dependencies & Header Assumptions

* `rclcpp` (ROS 2 C++ client library)
* `std_msgs` (alert messages), declared in `package.xml` and `CMakeLists.txt`
* `yaml-cpp` (YAML parsing) and `sensor_msgs` headers as needed by the node/config setup
* `Sensor-Health-Node/Sensor_Health_Node.hpp` / `sensor_health_node/Read_Config.hpp`, providing `Read_Config`, `TopicStatus` (fields: `name`, `type`, `timeout_s`, `warned`, `timer`, `topic_publisher`), and related configuration types.



---

## Overview

`Sensor_Health_Node` reads configuration files that define a `sensor_health.topics` section. For each configured topic it:

1. Populates a `TopicStatus` entry (`name`, `type`, `timeout_s`, `warned`, `timer`, `topic_publisher`) and stores it in `topics`.


2. Creates a per-topic wall timer set to the topic's `timeout` duration.


3. Creates a dedicated alert publisher (`std_msgs::msg::String`, queue depth `10`) on `s.topic_publisher` and stores it in `alert_pub[s.name]`.


4. Creates a generic subscription (`rclcpp::create_generic_subscription`) using `rclcpp::SensorDataQoS()`, so it can listen to any message type without compile-time type coupling, including sensor publishers and rosbag playback.


5. Resets the topic's timer whenever a serialized message arrives (`on_msg`). If the topic was in warning state, it publishes a recovery alert and clears `warned`.
6. Logs a warning and publishes a timeout alert (`watchdog_timer`) once per outage.

## YAML Configuration Format

Configuration files define a `sensor_health.topics` list. Files without a `sensor_health.topics` section are skipped.

```yaml
sensor_health:
  topics:
    - name: /lidar_imu        # IMU
      type: sensor_msgs/msg/Imu
      timeout: 3
      topic_publisher: sensor_health/alerts/lidar_imu

    - name: /lidar_points     # LiDAR
      type: sensor_msgs/msg/PointCloud2
      timeout: 3
      topic_publisher: sensor_health/alerts/lidar_points

```



### Topic Fields

| Field | Type | Description |
| --- | --- | --- |
| `name` | `string` | ROS 2 topic name to monitor (required).
| `type` | `string` | Full ROS 2 message type name (e.g., `sensor_msgs/msg/Imu`) (required).
| `timeout` | `double` | Maximum allowed silence, in seconds, before triggering an alert.
| `topic_publisher` | `string` | Alert topic on which `Sensor_Health_Node` publishes status alerts for this monitored topic.
| `frequency` | `double` | Optional / planned expected frequency in Hz (frequency monitoring is planned/not yet active in the shown snippet).

## Published Alerts

| Topic | Type | QoS |
| --- | --- | --- |
| `<topic_publisher>` (e.g., `sensor_health/alerts/lidar_imu`) | `std_msgs/msg/String` | Reliable, volatile, keep last 10 |
| `<name>` (e.g., `/lidar_imu `) | `sensor_msgs/msg/Imu`,... | Reliable, volatile, keep last 10 |

Messages sent only when the state changes.

```bash
ros2 topic echo /sensor_health/alerts/lidar_imu

```



## Behavior & State Tracking

* **Topic state (`topics`)**: each monitored topic is tracked in `topics` (`std::unordered_map<std::string, TopicStatus>`), keyed by topic name, storing metadata, watchdog state, timer, and `topic_publisher`.


* **Alert publishers (`alert_pub`)**: per-topic alert publishers are stored keyed by monitored topic name (`alert_pub[s.name]`) so each sensor topic publishes to its configured `topic_publisher`.


* **Message received (`on_msg`)**: logs receipt and calls `s.timer->reset()`. If `s.warned` was `true`, logs the recovery, publishes `RECOVERED` on the topic's alert publisher, and sets `s.warned` to `false`.
* **Timeout expired (`watchdog_timer`)**: if `s.warned` is already `true`, returns early. Otherwise logs `RCLCPP_WARN`, publishes `TIMEOUT` on the topic's alert publisher, and sets `s.warned = true`.
* **Subscription lifetime**: subscriptions are stored in `subscribers` (`std::list<rclcpp::SubscriptionBase::SharedPtr>`) so they stay active while the node spins.

---

# Sensor-Health-Node (ITA)

Un nodo watchdog in C++ per ROS 2 Humble (`Sensor_Health_Node`) che monitora i topic dei sensori configurati in file YAML. Quando i messaggi smettono di arrivare entro un timeout, o riprendono, registra l'evento e pubblica un avviso sul topic di alert dedicato.
Progettato per il team Formula Student di guida autonoma elettrica (EV Driverless Car) dell'Università di Modena e Reggio Emilia (UNIMORE), MoRe Modena Racing(MMR) E-Driverless [@MMR-Electric-Driverless](https://github.com/MMR-Electric-Driverless).
Division Leaders coinvolti: [@diego-graziati](https://github.com/diego-graziati).

---> **Documentazione**: [Doc](https://docs.ros.org/en/humble/Tutorials.html)

# ROS (ITA)

## Concetti di ROS 2 utilizzati

**ROS 2** (Robot Operating System) non è un sistema operativo, ma un insieme di librerie e strumenti per scrivere software per robot. Il sistema è diviso in **nodi**, unità indipendenti con un compito ciascuna. I nodi si scambiano **messaggi** tipizzati su **topic** con un nome, secondo il modello publish/subscribe: chi pubblica non sa chi ascolta, e più nodi possono pubblicare o sottoscriversi allo stesso topic. La comunicazione passa da un middleware chiamato DDS.

Un nodo reagisce agli eventi tramite **callback**, eseguite da un **executor**. `rclcpp::spin` usa un executor a thread singolo, quindi le callback di questo nodo non girano mai in parallelo e la mappa `topics` non richiede mutex.

| Metodo | A cosa serve |
| --- | --- |
| `rclcpp::init` / `rclcpp::shutdown` | Avviano e chiudono ROS 2. |
| `rclcpp::Node` | Classe base del nodo. |
| `rclcpp::spin` | Tiene vivo il nodo ed esegue le callback. |
| `create_publisher<T>` / `publish` | Creano i publisher degli avvisi per ciascun topic e inviano i messaggi. |
| `create_generic_subscription` | Sottoscrive con un tipo indicato a runtime; il messaggio resta serializzato. |
| `create_wall_timer` | Chiama periodicamente una funzione in base al tempo reale (non simulato). |
| `timer->reset()` | Fa ripartire il conto alla rovescia. |
| `RCLCPP_INFO` / `RCLCPP_WARN` | Scrivono messaggi di log. |

### QoS (Quality of Service)

Il QoS definisce come vengono consegnati i messaggi.

* **Reliability**: `reliable` ritrasmette i messaggi persi; `best effort` no.
* **Durability**: con `volatile` chi si iscrive dopo non riceve i messaggi passati; con `transient local` il publisher conserva quelli recenti per lui.
* **History / depth**: `keep last N` tiene al massimo N messaggi in coda e scarta il più vecchio.

I QoS di publisher e subscriber devono essere compatibili, altrimenti non passa nulla: un subscriber `reliable` non riceve da un publisher `best effort`. `SensorDataQoS()` è `best effort`, `volatile`, `keep last 5`: funziona con entrambi i tipi di publisher e privilegia i dati freschi. Ogni publisher di avvisi usa depth `10` con i valori di default (`reliable`, `volatile`).

## Dipendenze e assunzioni sugli header

* `rclcpp` (libreria client C++ di ROS 2)
* `std_msgs` (messaggi di avviso), dichiarato in `package.xml` e `CMakeLists.txt`
* `yaml-cpp` e header di `sensor_msgs` usati dal progetto/configurazione


* Header del nodo e della configurazione (`Read_Config`, struct `TopicStatus` con campi `name`, `type`, `timeout_s`, `warned`, `timer`, `topic_publisher`).



---

## Panoramica

`Sensor_Health_Node` legge i file di configurazione che definiscono una sezione `sensor_health.topics`. Per ciascun topic configurato:

1. Inizializza una `TopicStatus` (`name`, `type`, `timeout_s`, `warned`, `timer`, `topic_publisher`) e la salva in `topics`.


2. Crea un wall timer dedicato, impostato sul `timeout` del topic.


3. Crea un publisher dedicato (`std_msgs::msg::String`, depth `10`) su `s.topic_publisher` e lo salva in `alert_pub[s.name]`.


4. Crea una sottoscrizione generica (`rclcpp::create_generic_subscription`) con `rclcpp::SensorDataQoS()`, così da ascoltare qualsiasi tipo di messaggio senza accoppiamento ai tipi a tempo di compilazione, inclusi publisher di sensori e riproduzione di rosbag.


5. Reimposta il timer a ogni messaggio serializzato ricevuto (`on_msg`). Se il topic era in stato di avviso, pubblica il ripristino e azzera `warned`.
6. Registra un warning e pubblica un avviso di timeout (`watchdog_timer`) una sola volta per interruzione.

## Formato della configurazione YAML

I file configurazione definiscono una lista `sensor_health.topics`. Quelli senza una sezione `sensor_health.topics` vengono ignorati.

```yaml
sensor_health:
  topics:
    - name: /lidar_imu        # IMU
      type: sensor_msgs/msg/Imu
      timeout: 3
      topic_publisher: sensor_health/alerts/lidar_imu

    - name: /lidar_points     # LiDAR
      type: sensor_msgs/msg/PointCloud2
      timeout: 3
      topic_publisher: sensor_health/alerts/lidar_points

```



### Campi dei topic

| Campo | Tipo | Descrizione |
| --- | --- | --- |
| `name` | `string` | Nome del topic ROS 2 da monitorare (obbligatorio).
| `type` | `string` | Nome completo del tipo di messaggio (es. `sensor_msgs/msg/Imu`) (obbligatorio).
| `timeout` | `double` | Silenzio massimo consentito, in secondi, prima dell'avviso.
| `topic_publisher` | `string` | Topic su cui pubblicare gli avvisi relativi a quel topic monitorato.
| `frequency` | `double` | Frequenza attesa in Hz prevista/opzionale (controllo frequenza non ancora attivo nello snippet mostrato).

## Avvisi pubblicati

| Topic | Tipo | QoS |
| --- | --- | --- |
| `<topic_publisher>` (es. `sensor_health/alerts/lidar_imu`) | `std_msgs/msg/String` | Reliable, volatile, keep last 10 |
| `<name>` (e.g., `/lidar_imu `) | `sensor_msgs/msg/Imu`,... | Reliable, volatile, keep last 10 |

I messaggi sono inviati solo quando lo stato cambia.

```bash
ros2 topic echo /sensor_health/alerts/lidar_imu

```



## Comportamento e tracciamento dello stato

* **Stato dei topic (`topics`)**: ogni topic è tracciato in `topics` (`std::unordered_map<std::string, TopicStatus>`), indicizzato per nome, con metadati, stato di allarme, timer e `topic_publisher`.


* **Publisher degli avvisi (`alert_pub`)**: i publisher per gli alert sono salvati in `alert_pub[s.name]` indicizzati per nome del topic monitorato, così ciascun sensore pubblica sul proprio `topic_publisher`.


* **Messaggio ricevuto (`on_msg`)**: registra la ricezione e chiama `s.timer->reset()`. Se `s.warned` era `true`, registra il ripristino, pubblica `RECOVERED` sul publisher del topic e rimette `s.warned` a `false`.
* **Timeout scaduto (`watchdog_timer`)**: se `s.warned` è già `true`, esce subito. Altrimenti registra un `RCLCPP_WARN`, pubblica `TIMEOUT` sul publisher del topic e imposta `s.warned = true`.
* **Ciclo di vita delle sottoscrizioni**: sono memorizzate in `subscribers` (`std::list<rclcpp::SubscriptionBase::SharedPtr>`) così da restare attive durante lo spin.