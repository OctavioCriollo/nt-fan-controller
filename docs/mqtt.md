# MQTT telemetry

The controller publishes its full state as one JSON document over MQTT/TLS and
listens on a control topic. It has been verified against **EMQX**; any MQTT
3.1.1 broker works.

## Connection

| Item | Value |
| --- | --- |
| Transport | TLS (port **8883** by default), certificate **validated** |
| Trust anchor | Built-in **ISRG Root X1** (Let's Encrypt). For another chain, upload the broker's root CA in Network → MQTT Setup → CA Certificate (no reflash). |
| Clock | SNTP is synced before the first TLS handshake (certificate dates need a real clock) |
| Authentication | Username / password (MQTT Setup) |
| Client ID | `<site>-<MAC>`, e.g. `RBS-073-A0B1C2D3E4F5` — unique per board with no per-device configuration |
| Keepalive | 15 s (pinged on every pass of the network loop) |
| Reconnect | Back-off 15 s between attempts; attempts happen at the publish tick (see *Reconnection*) |
| QoS / retain | QoS 0, not retained |

## Topics

Built at boot from the device identity (Device tab) and the MAC, lower-cased:

```
<operator>/<city>/<site>-<mac>/<subsystem>/telemetry   device → broker   (publish)
<operator>/<city>/<site>-<mac>/<subsystem>/control     broker → device   (subscribe)

e.g. claro/guayaquil/rbs-073-a0b1c2d3e4f5/power/telemetry
```

The hierarchy is designed for wildcards in dashboards and broker ACLs:
`claro/+/+/power/telemetry` = every power subsystem of the operator;
`claro/guayaquil/#` = everything in one city.

> **Breaking change in v6.1:** the telemetry suffix is `/telemetry` (it was
> `/telemetria`). Update broker ACLs and subscribers.

## Publish cadence

One document every **Publish interval** (Network → MQTT Setup: 1 s … 5 min).
The interval only controls how often the broker hears about the device; the
controller itself samples and reacts every second regardless (see
[architecture.md](architecture.md#sampling-model)).

Right after connecting at boot the device also publishes a plain-text greeting
`Hello I am <client-id>` on the telemetry topic — subscribers that parse JSON
should ignore non-JSON payloads.

## Payload

The document mirrors the firmware's object model: one **device** with a map of
**sensors** and a map of **actuators**, each keyed by its id. Every component
carries a `status` object `{ "code": "...", "alm": true|false }` — a single
alarm channel per component.

Representative document (MAC and IP anonymised):

```json
{
  "device": {
    "sensors": {
      "temp1": {
        "id": "temp1", "model": "DS18B20", "temperature": 36.52,
        "upper": 43, "lower": 24,
        "status": { "code": "OK", "alm": false },
        "workingMode": "Slave", "communication": "1-Wire",
        "address": [40, 126, 160, 87, 4, 225, 60, 202], "addrStr": "287EA05704E13CCA",
        "topic": "/ds18b20/temp1", "timestamp": "2026-12-07T04:18:39"
      },
      "fan1": {
        "id": "fan1", "model": "TACHOMETER", "pulses": 0, "rpm": 2340,
        "status": { "code": "Fan Working", "alm": false },
        "topic": "/tachometer/fan1", "timestamp": "2026-12-07T04:18:39"
      },
      "fan2":        { "...": "same shape as fan1" },
      "doorOpenMon": {
        "id": "doorOpenMon", "model": "BIT_STATE", "state": false,
        "topic": "/pinState/doorOpenMon", "timestamp": "2026-12-07T04:18:39"
      }
    },
    "actuators": {
      "speedFan1": {
        "id": "speedFan1", "value": 65.97,
        "status": { "code": "FAN1 ON", "alm": false },
        "topic": "/pwm/speedFan1", "timestamp": "2026-12-07T04:18:39"
      },
      "speedFan2":     { "...": "same shape as speedFan1" },
      "tempAlarm": {
        "id": "tempAlarm", "model": "ON_OFF", "state": false,
        "status": { "code": "Temp OK", "alm": false },
        "topic": "/pinControl/tempAlarm", "timestamp": "2026-12-07T04:18:39"
      },
      "fanAlarm":      { "...": "same shape; state is the relay level (inverted)" },
      "doorOpenAlarm": { "...": "same shape" }
    },
    "id": "Controller", "platform": "ESP-32",
    "MAC": "A0:B1:C2:D3:E4:F5", "IP": "192.168.1.147",
    "status": { "code": "OK", "alm": false },
    "topic": "/devices/Controller", "timestamp": "2026-12-07T04:18:39"
  }
}
```

### Field reference

| Path | Meaning |
| --- | --- |
| `device.id`, `platform`, `MAC`, `IP` | Controller identity and current address |
| `device.timestamp` / `*.timestamp` | Local time of serialisation (SNTP, time zone from the portal), ISO 8601 |
| `sensors.temp1.temperature` | Cabinet temperature, °C; `null` when the sensor fails |
| `sensors.temp1.upper` / `lower` | Active High / Low thresholds |
| `sensors.temp1.status.code` | `OK`, `Low Temperature`, `High Temperature`, `Temperature decreasing` (inside the hysteresis band), `Disconnected` / `Sensor Failure` |
| `sensors.fan1/fan2.rpm` | Measured speed; `status.code` = `Fan Working`, `Fan Stopped` (commanded but 0 RPM → alarm) or `Fan Off` (intentionally off) |
| `sensors.doorOpenMon.state` | `true` = door open |
| `actuators.speedFan1/2.value` | Commanded duty, % (0–100) |
| `actuators.tempAlarm / doorOpenAlarm / fanAlarm` | Alarm outputs: `status.alm` is the logical alarm; `state` is the level written to the mapped relay (the fan relay is inverted: `false` = alarm) |
| `*.topic` | Legacy per-component path, kept for backward compatibility |

### Size limit

A full document is ~1.8 KB; the MQTT buffer is 2 KB. If a future version adds
components, raise the buffer in `mqtt-NT.h`: the firmware refuses to publish a
document that does not fit (it logs `MQTT publish skipped`) rather than sending
truncated JSON.

## Control topic

The device subscribes to `…/control` and logs every message it receives
(serial). No remote commands are acted upon yet; the topic is reserved for
future features. Delivery is immediate (the network loop services MQTT on every
pass).

## Reconnection

If the session drops (broker restart, network glitch, client kicked from the
broker dashboard) the portal's MQTT pill shows *Offline* at once and the device
reconnects at the next publish tick: within ~1 s at "every 1 s", up to 60 s at
"every 1 min", up to 5 min at "every 5 min". A version that reconnects within
15 s regardless of the interval is planned.

## Broker setup (example: EMQX behind Traefik)

Tested topology: device → **Traefik** (TLS termination on 8883 with a Let's
Encrypt certificate) → **EMQX** on its internal plain-MQTT port.

1. Traefik TCP router on `:8883` with TLS from the Let's Encrypt resolver,
   forwarding to EMQX `:1883`.
2. EMQX **Authentication**: create the device user.
3. EMQX **Authorization**: allow that user to *publish* on
   `<operator>/<city>/+/<subsystem>/telemetry` and *subscribe* on
   `…/control`. Anything else denied.
4. Portal → Network → MQTT Setup: server = the public host name routed by
   Traefik, port 8883, user/password. Save and Restart; the MQTT pill turns
   *Online* and EMQX lists the client `<site>-<MAC>`.

Because Traefik presents a Let's Encrypt certificate, the built-in CA validates
it as-is. A broker with a private or different CA needs its root uploaded in
MQTT Setup → CA Certificate.

## Troubleshooting

| Symptom | Likely cause |
| --- | --- |
| Pill *Offline*, serial `NO CONNECTED!, Error: 5` | Not authorised: user/password or ACL |
| Serial `Error: -2` repeatedly | Broker unreachable (host, port, firewall) |
| TLS errors in serial | Wrong CA for the broker's chain, or clock not synced yet |
| Messages arrive in bursts / gaps | Publish interval longer than expected; check MQTT Setup |
| Subscriber JSON parser errors once per boot | The plain-text `Hello I am …` greeting |
