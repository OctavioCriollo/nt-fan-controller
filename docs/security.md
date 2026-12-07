# Security

What protects the NT FAN Controller, what does not, and how to operate it
safely. The device is designed for **site LANs** (telecom cabinets), not for
direct exposure to the internet.

## Credentials model

The device has two independent access credentials:

| Credential | Protects | Factory value |
| --- | --- | --- |
| **Portal password** (user `admin`) | The web dashboard and every API endpoint | `ntfan-admin` |
| **Rescue-AP password** | Joining the device's own WiFi `NT-FAN-XXXX` when it cannot reach the site network | `ntfan-setup` |

- Like the defaults of networking equipment, the factory values are **public**
  (they will appear in the installer manual). The rescue-AP name is unique per
  board (`NT-FAN-` + last 4 hex digits of the MAC) so nearby boards can be told
  apart.
- Both are changed in **Device → Security**: 8–63 printable characters, and the
  two must be **different** — knowing the AP password must not open the portal.
- While the portal password is still a factory value, every page shows a
  reminder banner and the Security card shows *Factory* / *Portal default*.
  The AP password alone shows *AP default*.
- **Current policy (test campaign):** changing the factory passwords is
  *optional*. Before field deployment the firmware will force the change of the
  portal password at first login (a shared default is only acceptable in the
  factory-default state — ETSI EN 303 645 / UK PSTI).
- Devices updated from v6.0 that still use the old portal default are flagged
  as factory as well.

## Factory reset

Holding the module's **BOOT** button for 10 s while the firmware runs erases all
saved settings (network, thresholds, curve, relays, identity, credentials, CA)
and reboots with factory values. Physical access is the security boundary: this
is the only way back in when the portal password is lost.

## Web portal protections

- **Authentication on everything** — the page and all `/api/*` endpoints,
  including the live status (which reveals the door state and the site
  identity).
- **Cross-site request protection** — a page on another origin could otherwise
  reuse the browser's cached login to change settings or upload firmware. Every
  `POST` whose `Origin` is not the device itself is rejected with 403, and OTA
  upload chunks are checked before anything is written to flash.
- **Input validation** — numeric ranges, finite numbers, password rules and
  certificate format are checked server-side; out-of-range or malformed values
  are rejected or replaced by safe defaults.
- **Output escaping** — user-entered text (SSID, broker, site, city…) is
  HTML-escaped when rendered.

### Limits to be aware of

- The portal uses **HTTP**, not HTTPS: on the site LAN the Basic-auth password
  travels unencrypted. Keep the device on a trusted network (or the WPA2 rescue
  AP); never port-forward it to the internet.
- **OTA images are not signed.** The bootloader validates the image format, but
  any authenticated user can flash any firmware. Protect the portal password.

## MQTT

- TLS with certificate **validation** against the configured CA (no
  "insecure" mode in production builds; `setInsecure()` exists only behind a
  diagnostics compile flag).
- The broker authenticates the device with username/password; topic ACLs on
  the broker should allow only publish on `…/telemetry` and subscribe on
  `…/control`.
- `/control` messages are currently only logged — no remote command can change
  the device.

## Secrets in the source code

- Real WiFi/MQTT credentials live only in `include/secrets.h`, which is
  git-ignored. The repository ships `secrets.h.example` with placeholders.
- CI and release builds use the example file, so published binaries contain no
  site credentials (only the public factory defaults).
- A pre-commit secret scanner blocks commits that contain credential-looking
  values other than the approved public defaults.

## Reporting

Please report security issues privately to the maintainer (via the GitHub
profile) rather than in a public issue.
