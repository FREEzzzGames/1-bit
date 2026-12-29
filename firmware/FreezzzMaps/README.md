# FREEzzz Maps BW — Cardputer ADV
Offline driving **route planner**, no network and no GPS required. Search geographic place names, choose a point at the crosshair, or pick a search result. All roads and paths are calculated from the regional data pack, not a few hardcoded routes.

## Install
1. Download the Baden-Württemberg map pack from the repository's map release and unzip the **FREEzzzMaps** folder into the microSD root. About 150 MB compressed, 330 MB unpacked. Do not copy the OSM PBF; it is a source extract, not the device data format.
2. Install **FREEzzzMaps-BW-ADV.bin** with M5Launcher.
3. On startup, card file sizes, schema and graph boundaries are checked. Display hardware rotation is always 0 with software portrait mapping to keyboard-left grip.

## Controls
A/D/E/Z pan; Q/W zoom out/in; F place search (German spelling, ae/oe/ue supported), Enter search/select; 1 start, 2 finish (auto calculate once both set); R recalculate; V fit route; C clear; H help; L Russian/German; O software flip; B brightness; Del/G0 back/cancel. Search results can be designated directly with 1 or 2.

This version is an offline car route planner, not live navigation and not full address search. It has no GPS tracking, traffic, closure data, or turn-by-turn guidance. Directions are approximate; obey signs. Access filters, one-way roads and decoded via-node turn restrictions are included; not all conditional or via-way restrictions are supported. Routes must remain in the regional road graph. A point snaps to a nearby mapped road vertex, up to 5 km. OSM place labels include cities, towns, villages, hamlets and suburbs.

## Reproducible maps
OSM © OpenStreetMap contributors, ODbL 1.0, snapshot from Geofabrik 2026-12-27. The separate data workflow converts the exact source .pbf to tiled vector roads and disk-backed contraction hierarchy. RoutingKit BSD license is reproduced in SD archive. The device uses sparse bounded search state and reconstructs source road geometry, not online services. Host tests compare 90 real regional routes against the reference solver and exercise the UI against the actual regional pack. Device physical launch remains to be verified.
