# Home Assistant integration (optional, offline model)

The initial contract uses MQTT sensor discovery as documented at
https://www.home-assistant.io/integrations/sensor.mqtt/ and
https://www.home-assistant.io/integrations/mqtt/. Reviewed 2026-12-01.
Three voltage sensors use V, voltage device class and measurement
state class. Discovery metadata is intended to be retained; numeric
states are not retained. Unknown values emit the numeric sensor's
documented None payload, never an inferred zero. The initial
expire_after value is 10 seconds; publishing cadence, actual broker
behavior and Home Assistant restart handling must be qualified.

A locally provisioned opaque 16-character lowercase hex ID identifies
the device, independent of IP address or actual hardware identifiers.
The offline generator accepts only the exact fixed topic structure
and phase range. DeviceStatus is assumed to have been freshly projected
by its trusted owner; state emission rejects snapshots over 1 second
old, offline network, future timestamp or out-of-range phase values.
The HA expiry adds to the underlying source age and capture age;
it is not an end-to-end source freshness guarantee. No MQTT transport,
broker configuration, actual credential handling, LWT/availability,
retained-state migration, subscriptions or commands are implemented.
No control entities are intended. Default-off activation and real HA
compatibility must be qualified before publishing any messages.
