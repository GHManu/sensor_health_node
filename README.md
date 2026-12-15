# Sensor-Health-Node (EN)

A ROS 2 Humble C++ watchdog node (`Sensor_Health_Node`) that monitors sensor topics configured in YAML files. When messages stop arriving within a specified timeout, or start arriving again, it logs the event and publishes an alert.
Designed for a Formula Student autonomous electric vehicle team of UNIMORE university.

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
| `create_publisher<T>` / `publish` | Create the alert publisher and send a message. |
| `create_generic_subscription` | Subscribe using a type name given at runtime; the message stays serialized. |
| `create_wall_timer` | Call a function periodically, based on real time (not simulated time). |
| `timer->reset()` | Restart the countdown. |
| `RCLCPP_INFO` / `RCLCPP_WARN` | Write log messages. |

### QoS (Quality of Service)

QoS settings define how messages are delivered.

* **Reliability**: `reliable` retransmits lost messages; `best effort` does not.
* **Durability**: `volatile` gives late subscribers nothing from the past; `transient local` lets the publisher keep recent messages for them.
* **History / depth**: `keep last N` holds at most N messages in the queue and drops the oldest.

Publisher and subscriber QoS must be compatible, otherwise no data flows: a `reliable` subscriber cannot receive from a `best effort` publisher. `SensorDataQoS()` is `best effort`, `volatile`, `keep last 5`, so it works with both kinds of publisher and favours fresh data. The alert publisher uses depth `10` with the defaults (`reliable`, `volatile`).

## Dependencies & Header Assumptions

* `rclcpp` (ROS 2 C++ client library)
* `std_msgs` (alert messages), declared in `package.xml` and `CMakeLists.txt`
* `Sensor-Health-Node/Sensor_Health_Node.hpp`, which provides `CONFIG_DIR`, `Read_Config`, `ConfigFile` and `TopicStatus` (expected fields: `name`, `timeout_s`, `warned`, `timer`).

---

# ROS (ITA)
## Concetti di ROS 2 utilizzati

**ROS 2** (Robot Operating System) non è un sistema operativo, ma un insieme di librerie e strumenti per scrivere software per robot. Il sistema è diviso in **nodi**, unità indipendenti con un compito ciascuna. I nodi si scambiano **messaggi** tipizzati su **topic** con un nome, secondo il modello publish/subscribe: chi pubblica non sa chi ascolta, e più nodi possono pubblicare o sottoscriversi allo stesso topic. La comunicazione passa da un middleware chiamato DDS.

Un nodo reagisce agli eventi tramite **callback**, eseguite da un **executor**. `rclcpp::spin` usa un executor a thread singolo, quindi le callback di questo nodo non girano mai in parallelo e la mappa `topics` non richiede mutex.

| Metodo | A cosa serve |
| --- | --- |
| `rclcpp::init` / `rclcpp::shutdown` | Avviano e chiudono ROS 2. |
| `rclcpp::Node` | Classe base del nodo. |
| `rclcpp::spin` | Tiene vivo il nodo ed esegue le callback. |
| `create_publisher<T>` / `publish` | Creano il publisher degli avvisi e inviano un messaggio. |
| `create_generic_subscription` | Sottoscrive con un tipo indicato a runtime; il messaggio resta serializzato. |
| `create_wall_timer` | Chiama periodicamente una funzione in base al tempo reale (non simulato). |
| `timer->reset()` | Fa ripartire il conto alla rovescia. |
| `RCLCPP_INFO` / `RCLCPP_WARN` | Scrivono messaggi di log. |

### QoS (Quality of Service)

Il QoS definisce come vengono consegnati i messaggi.

* **Reliability**: `reliable` ritrasmette i messaggi persi; `best effort` no.
* **Durability**: con `volatile` chi si iscrive dopo non riceve i messaggi passati; con `transient local` il publisher conserva quelli recenti per lui.
* **History / depth**: `keep last N` tiene al massimo N messaggi in coda e scarta il più vecchio.

I QoS di publisher e subscriber devono essere compatibili, altrimenti non passa nulla: un subscriber `reliable` non riceve da un publisher `best effort`. `SensorDataQoS()` è `best effort`, `volatile`, `keep last 5`: funziona con entrambi i tipi di publisher e privilegia i dati freschi. Il publisher degli avvisi usa depth `10` con i valori di default (`reliable`, `volatile`).

## Dipendenze e assunzioni sugli header

* `rclcpp` (libreria client C++ di ROS 2)
* `std_msgs` (messaggi di avviso), dichiarato in `package.xml` e `CMakeLists.txt`
* `Sensor-Health-Node/Sensor_Health_Node.hpp`, che fornisce `CONFIG_DIR`, `Read_Config`, `ConfigFile` e `TopicStatus` (campi attesi: `name`, `timeout_s`, `warned`, `timer`).


---


## Overview

`Sensor_Health_Node` reads configuration files from `CONFIG_DIR` that define a `sensor_health.topics` section. At startup it creates one alert publisher, then for each configured topic it:

1. Creates a per-topic wall timer set to the topic's `timeout` duration.
2. Creates a generic subscription (`rclcpp::create_generic_subscription`) using `rclcpp::SensorDataQoS()`, so it can listen to any message type without compile-time type coupling, including sensor publishers and rosbag playback.
3. Resets the topic's timer whenever a serialized message arrives (`on_msg`). If the topic was in warning state, it publishes a recovery alert and clears `warned`.
4. Logs a warning and publishes a timeout alert (`watchdog_timer`) once per outage.

## YAML Configuration Format

Files inside `CONFIG_DIR` are parsed via `Read_Config::read_all_yaml_files(CONFIG_DIR)`. Files without a `sensor_health.topics` section are skipped.

```yaml
sensor_health:
  topics:
    - name: /imu/data
      type: sensor_msgs/msg/Imu
      timeout: 0.5
    - name: /scan
      type: sensor_msgs/msg/LaserScan
      timeout: 1.0
```

### Topic Fields

| Field | Type | Description |
| --- | --- | --- |
| `name` | `string` | ROS 2 topic name to monitor. |
| `type` | `string` | Full ROS 2 message type name (e.g., `sensor_msgs/msg/Imu`). |
| `timeout` | `double` | Maximum allowed silence, in seconds, before triggering a warning. |

## Published Alerts

| Topic | Type | QoS |
| --- | --- | --- |
| `sensor_health/alerts` | `std_msgs/msg/String` | Reliable, volatile, keep last 10 |

Messages are `TIMEOUT: <topic>` or `RECOVERED: <topic>`, sent only when the state changes.

```bash
ros2 topic echo /sensor_health/alerts
```

## Behavior & State Tracking

Each monitored topic is tracked in `topics` (`std::unordered_map<std::string, TopicStatus>`), keyed by topic name:

* **Message received (`on_msg`)**: logs receipt and calls `s.timer->reset()`. If `s.warned` was `true`, logs the recovery, publishes `RECOVERED` and sets `s.warned` to `false`.
* **Timeout expired (`watchdog_timer`)**: if `s.warned` is already `true`, returns early. Otherwise logs `RCLCPP_WARN`, publishes `TIMEOUT` and sets `s.warned = true`.
* **Subscription lifetime**: subscriptions are stored in `subscribers` (`std::list<rclcpp::SubscriptionBase::SharedPtr>`) so they stay active while the node spins.


---

# Sensor-Health-Node (ITA)

Un nodo watchdog in C++ per ROS 2 Humble (`Sensor_Health_Node`) che monitora i topic dei sensori configurati in file YAML. Quando i messaggi smettono di arrivare entro un timeout, o riprendono, registra l'evento e pubblica un avviso.
Progettato per il team Formula Student di guida autonoma elettrica dell'Università di Modena e Reggio Emilia (UNIMORE).
---> **Documentazione**: [Doc](https://docs.ros.org/en/humble/Tutorials.html)

## Panoramica

`Sensor_Health_Node` legge da `CONFIG_DIR` i file di configurazione che definiscono una sezione `sensor_health.topics`. All'avvio crea un publisher per gli avvisi, poi per ciascun topic configurato:

1. Crea un wall timer dedicato, impostato sul `timeout` del topic.
2. Crea una sottoscrizione generica (`rclcpp::create_generic_subscription`) con `rclcpp::SensorDataQoS()`, così da ascoltare qualsiasi tipo di messaggio senza accoppiamento ai tipi a tempo di compilazione, inclusi publisher di sensori e riproduzione di rosbag.
3. Reimposta il timer a ogni messaggio serializzato ricevuto (`on_msg`). Se il topic era in stato di avviso, pubblica il ripristino e azzera `warned`.
4. Registra un warning e pubblica un avviso di timeout (`watchdog_timer`) una sola volta per interruzione.

## Formato della configurazione YAML

I file in `CONFIG_DIR` vengono letti con `Read_Config::read_all_yaml_files(CONFIG_DIR)`. Quelli senza una sezione `sensor_health.topics` vengono ignorati.

```yaml
sensor_health:
  topics:
    - name: /imu/data
      type: sensor_msgs/msg/Imu
      timeout: 0.5
    - name: /scan
      type: sensor_msgs/msg/LaserScan
      timeout: 1.0
```

### Campi dei topic

| Campo | Tipo | Descrizione |
| --- | --- | --- |
| `name` | `string` | Nome del topic ROS 2 da monitorare. |
| `type` | `string` | Nome completo del tipo di messaggio (es. `sensor_msgs/msg/Imu`). |
| `timeout` | `double` | Silenzio massimo consentito, in secondi, prima dell'avviso. |

## Avvisi pubblicati

| Topic | Tipo | QoS |
| --- | --- | --- |
| `sensor_health/alerts` | `std_msgs/msg/String` | Reliable, volatile, keep last 10 |

I messaggi sono `TIMEOUT: <topic>` o `RECOVERED: <topic>`, inviati solo quando lo stato cambia.

```bash
ros2 topic echo /sensor_health/alerts
```

## Comportamento e tracciamento dello stato

Ogni topic è tracciato in `topics` (`std::unordered_map<std::string, TopicStatus>`), indicizzato per nome:

* **Messaggio ricevuto (`on_msg`)**: registra la ricezione e chiama `s.timer->reset()`. Se `s.warned` era `true`, registra il ripristino, pubblica `RECOVERED` e rimette `s.warned` a `false`.
* **Timeout scaduto (`watchdog_timer`)**: se `s.warned` è già `true`, esce subito. Altrimenti registra un `RCLCPP_WARN`, pubblica `TIMEOUT` e imposta `s.warned = true`.
* **Ciclo di vita delle sottoscrizioni**: sono memorizzate in `subscribers` (`std::list<rclcpp::SubscriptionBase::SharedPtr>`) così da restare attive durante lo spin.


