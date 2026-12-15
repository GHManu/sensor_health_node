# Sensor-Health-Node (EN)

A ROS 2 Humble C++ watchdog node (`Sensor_Health_Node`) that monitors sensor topics configured in YAML files and logs warnings when messages stop arriving within a specified timeout.
Designed for a Formula Student autonomous electric vehicle team of UNIMORE university.
---> **Documentation**: [Doc](https://docs.ros.org/en/humble/Tutorials.html)
## Overview

`Sensor_Health_Node` reads configuration files from `CONFIG_DIR` that define a `sensor_health.topics` section. For each configured topic, the node:

1. Creates a per-topic wall timer set to the topic's `timeout` duration.
2. Creates a generic subscription (`rclcpp::create_generic_subscription`) using `rclcpp::SensorDataQoS()` so it can listen to any message type without compile-time type coupling, including sensor publishers and rosbag playback.
3. Resets the topic's timer whenever a serialized message arrives (`on_msg`) and clears any active warning state (`warned = false`).
4. Triggers a warning (`watchdog_timer`) once per outage when no message arrives before the timer expires.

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
| `timeout` | `double` | Maximum allowed silence interval in seconds before triggering a warning. |

## Behavior & State Tracking

Each monitored topic is tracked in `topics` (`std::unordered_map<std::string, TopicStatus>`) keyed by topic name:

* **Message received (`on_msg`)**: Logs receipt, calls `s.timer->reset()`, and if `s.warned` was `true`, logs recovery and resets `s.warned` to `false`.
* **Timeout expired (`watchdog_timer`)**: If `s.warned` is already `true`, returns early to avoid repeated warnings on subsequent timer ticks. Otherwise, logs `RCLCPP_WARN` with the topic name and timeout duration and sets `s.warned = true`.
* **Subscription lifetime**: Generic subscriptions are stored in `subscribers` (`std::list<rclcpp::SubscriptionBase::SharedPtr>`) so they remain active while the node spins.

## Dependencies & Header Assumptions

This implementation relies on:

* `rclcpp` (ROS 2 C++ client library)
* `Sensor-Health-Node/Sensor_Health_Node.hpp`, which provides `CONFIG_DIR`, `Read_Config`, `ConfigFile`, and `TopicStatus` (expected fields: `name`, `timeout_s`, `warned`, `timer`).

---

# Sensor-Health-Node (ITA)

Un nodo watchdog in C++ per ROS 2 Humble (`Sensor_Health_Node`) che monitora i topic dei sensori configurati in file YAML e registra avvisi quando i messaggi smettono di arrivare entro un timeout specificato.
Progettato per il team Formula Student di guida autonoma elettrica dell'Università di Modena e Reggio Emilia (UNIMORE).
---> **Documentazione**: [Doc](https://docs.ros.org/en/humble/Tutorials.html)

## Panoramica

`Sensor_Health_Node` legge i file di configurazione da `CONFIG_DIR` che definiscono una sezione `sensor_health.topics`. Per ciascun topic configurato, il nodo:

1. Crea un wall timer dedicato a quel topic, impostato sulla durata del `timeout` del topic.
2. Crea una sottoscrizione generica (`rclcpp::create_generic_subscription`) usando `rclcpp::SensorDataQoS()`, così da poter ascoltare qualsiasi tipo di messaggio senza accoppiamento ai tipi a tempo di compilazione, inclusi publisher di sensori e riproduzione di rosbag.
3. Reimposta il timer del topic ogni volta che arriva un messaggio serializzato (`on_msg`) e azzera l'eventuale stato di avviso attivo (`warned = false`).
4. Attiva un avviso (`watchdog_timer`) una sola volta per ciascuna interruzione quando non arriva alcun messaggio prima della scadenza del timer.

## Formato della configurazione YAML

I file all'interno di `CONFIG_DIR` vengono analizzati tramite `Read_Config::read_all_yaml_files(CONFIG_DIR)`. I file privi di una sezione `sensor_health.topics` vengono ignorati.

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
| `type` | `string` | Nome completo del tipo di messaggio ROS 2 (es. `sensor_msgs/msg/Imu`). |
| `timeout` | `double` | Intervallo massimo di silenzio consentito in secondi prima di attivare un avviso. |

## Comportamento e tracciamento dello stato

Ogni topic monitorato viene tracciato in `topics` (`std::unordered_map<std::string, TopicStatus>`), indicizzato per nome del topic:

* **Messaggio ricevuto (`on_msg`)**: Registra la ricezione, chiama `s.timer->reset()` e, se `s.warned` era `true`, registra il ripristino e reimposta `s.warned` a `false`.
* **Timeout scaduto (`watchdog_timer`)**: Se `s.warned` è già `true`, esce subito per evitare avvisi ripetuti ai tick successivi del timer. Altrimenti, registra un `RCLCPP_WARN` con il nome del topic e la durata del timeout e imposta `s.warned = true`.
* **Ciclo di vita delle sottoscrizioni**: Le sottoscrizioni generiche sono memorizzate in `subscribers` (`std::list<rclcpp::SubscriptionBase::SharedPtr>`) così da restare attive mentre il nodo esegue lo spin.

## Dipendenze e assunzioni sugli header

Questa implementazione si basa su:

* `rclcpp` (libreria client C++ di ROS 2)
* `Sensor-Health-Node/Sensor_Health_Node.hpp`, che fornisce `CONFIG_DIR`, `Read_Config`, `ConfigFile` e `TopicStatus` (campi attesi: `name`, `timeout_s`, `warned`, `timer`).

