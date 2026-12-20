# Free Roam camera tests

Tested 20 December 2026 on the installed Windows client with the original ACEvoPerf installation present. The same FreeFlight binary ran the three timed tests below. Each time, a separate read after restoration showed the limit on and the measured distance back at 50.0 m.

| Test | Stock | Peak separation during flight | Visual evidence |
| --- | ---: | ---: | --- |
| Single player, Adenau | [50.0 m](evidence/stock-50m.jpg) | 8,574.0 m before fast travel | [Forest road near 4.1 km](evidence/forest-4km.jpg), [houses near 6.3 km](evidence/village-6km.jpg), [valley near 7.5 km](evidence/valley-7km.jpg) |
| Private multiplayer, first pass | [50.0 m](evidence/multiplayer-stock.jpg) | 5,679.5 m | [Below ground at the peak](evidence/multiplayer-below-ground.jpg), [restored view](evidence/multiplayer-restored.jpg) |
| Private multiplayer, slower pass | 50.0 m | 5,022.1 m | [Village at 4,783.9 m](evidence/multiplayer-4784m.jpg), [fields at 4,910.1 m after backing up](evidence/multiplayer-4910m.jpg) |

![Multiplayer Free Roam at 4,783.9 metres](evidence/multiplayer-4784m.jpg)

The single-player reading jumped from 8,561.4 m to 15,502.8 m after the game logged a car teleport at 04:36:34.956. That final reading is excluded from the flight record. The screenshots are game-window captures. Distance comes from the adjacent status samples. The HUD minimap tracks the car.

## What limits flight

The 0.10.2 client checks whether its current mode is a `FreeRoamClient` and passes that result to the free camera constructor. The camera computes the length of the 3D offset from its reference, compares it with 50 metres, and projects the position back onto the sphere if the limit is enabled. The distance warning uses the same path. Disabling the switch skips that correction and leaves the other camera calculations intact. No artificial replacement radius is used.

For this build the constructor stores the flag at module-relative address `0x72241FB`. The update at `0x1DB6035` stores the measured distance at `0x72241FC` and reads the radius at `0x6750E74`. Both a disabled flag and an in-range distance branch to `0x1DB613B`. Only the one-byte flag is written. The helper does not change code, the radius, networking or the car transform. These addresses are build-specific. The executable SHA-256 and live checks prevent applying them blindly after updates.

## Scenery, ground and traffic

**Rendering** continued several kilometres away in both modes. Buildings, roads, trees and terrain remained visible. The [official rendering notes](https://steamcommunity.com/app/3058630/allnews/) describe independent view-distance culling, terrain visibility and resource streaming. FreeFlight leaves those settings alone. High or fast passes also produced [visual artifacts](evidence/rendering-artifacts.jpg).

**Terrain collision** has a separate constraint. The Eifel physics log in both sessions reports that ground collision streams around cars in 230 quadrants. The camera went beneath the surface on downhill passes. Reversing the motion restored the view. This is consistent with incomplete distant ground checks. It does not establish the developer's reason for choosing 50 m. Keeping altitude over rising terrain is the practical workaround.

## Can I see other cars?

**Remote drivers.** The private server spawned a Dallara Stradale using EVO's built-in virtual driver. The server assigned a competitor slot and the game reported `SpawnVehicle(NetCar)` for that same vehicle. The client received moving 3D coordinates out to 4,545.75 m from the Mazda. The yellow car was visible on the Nordschleife at [about 3.9 km](evidence/dallara-3900m.jpg) and [about 4.1 km](evidence/dallara-4080m.jpg). These are separations between the two cars. The camera was over the Dallara. See the [client telemetry](evidence/remote-car.csv).

![Networked virtual driver about 4.1 km from the parked car](evidence/dallara-4080m.jpg)

This is good evidence for player-like cars on a small server. The bot used EVO's network vehicle path. No second human or crowded server was tested. The [0.10.2 announcement](https://steamcommunity.com/app/3058630/allnews/) describes a separate world-map feed for megaservers. A marker alone would be insufficient evidence of a rendered vehicle.

**Ordinary traffic.** In another run with just the Mazda and standard, medium-density traffic, the camera stayed 3,006 m from the car for a 30-second measurement. All 153 server position samples across 21 traffic vehicles were within 794 m horizontally of the Mazda. The nearest was over 2.35 km horizontally from the camera. The server logged eight removals at 800 m from the nearest viewer during that interval. Moving the camera did not move the server's traffic area. See the [server samples](evidence/traffic.csv). With the camera back at 672 m, a moving traffic car is visible in [frame one](evidence/traffic-1.jpg) and [frame two](evidence/traffic-2.jpg).

The observed 800 m is a despawn distance on this server. It is not a guaranteed visibility radius. Traffic may exist near another driver. Whether a distant client sees those cars still depends on what that server sends. Moving the vehicle closer, including by fast travel to a discovered location, is the reliable way to bring the traffic area with you.

**How the extra tests worked.** The virtual driver test used the official dedicated server's `-virtual_ai_cars=1` option and allowed the Dallara. The server's own installation lacked the AI driving lines, so its working directory was set to the installed game directory. The traffic-only run enabled `-traffic_debug_log=true`, `-traffic_debug_log_interval=3` and `-log_trace=traffic`. Both ran with lobby registration off. The game's graphics telemetry provided the car coordinates. A temporary test tool placed F7 above the moving bot and the logged traffic location for the close views. The distributed FreeFlight executable only toggles the distance check. It includes no car tracking or automatic positioning.

## Multiplayer scope

Steam updated the dedicated server tool to build 27449200. Tests used the official Eifel Freeroam event on an unranked, password-protected server with lobby registration disabled, connected by direct IP on 127.0.0.1. The client logged completion of the network load and the server accepted the connection. The car stayed parked. The camera travelled past 50 m without a disconnect or a server modification. The test server was stopped afterwards. No port forwarding or firewall changes were made.

The [official Free Roam overview](https://assettocorsa.gg/assetto-corsa-evo-early-access-010-out-now/) describes both single-player and community-hosted multiplayer.

## Repeat the check

Park in a Free Roam session, switch to F7 Free mode, and move until the warning appears. Run `FreeFlight.exe --status` and confirm 50 m. Run `FreeFlight.exe --seconds 60`, gain altitude and fly toward a visible landmark. Stop moving before the timer expires. Confirm scenery at the new location and then check the status again after automatic restoration. Avoid fast travel while measuring. The raw samples are in [single-player](evidence/single-player.csv), [multiplayer pass one](evidence/multiplayer-1.csv) and [multiplayer pass two](evidence/multiplayer-2.csv).
